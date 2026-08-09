#include "Pch.h"
#include "Context.h"
#include "Device.h"
#include "Buffer.h"

CommandContext::CommandContext(Device* inDevice, ComPtr<ID3D12CommandList> inList, D3D12_COMMAND_LIST_TYPE inType, TempBufferManager* inTempBufferManager)
	: GraphicsObject(inDevice), mContextType(inType)
{
	mTempBufferAllocator.Initialize(inTempBufferManager);

	VERIFY(SUCCEEDED(inList->QueryInterface(IID_PPV_ARGS(mCommandList.ReleaseAndGetAddressOf()))));
}

void CommandContext::Reset()
{
	ASSERT(mCommandList);
	ASSERT(mAllocator == nullptr);

	// Get free allocator from device and reset the command list
	mAllocator = GetDevice()->AllocateCommandAllocator(mContextType);
	FatalErrorIfFailed(mCommandList->Reset(mAllocator.Get(), nullptr));

	// Calling SetDescriptorHeaps() for D3D12_COMMAND_LIST_TYPE_COPY command list is not valid
	if (mContextType != D3D12_COMMAND_LIST_TYPE_COPY)
	{
		ID3D12DescriptorHeap* heaps[] = {
			GetDevice()->GetCbvSrvUavHeap()->GetHeap()
		};
		mCommandList->SetDescriptorHeaps(1, heaps);
	}
}

void CommandContext::Free(const SyncPoint& inSyncPoint)
{
	mTempBufferAllocator.Free(inSyncPoint);
	GetDevice()->FreeCommandAllocator(mAllocator, mContextType, inSyncPoint);
	mAllocator = nullptr;
	GetDevice()->FreeCommandContext(this);
}

void CommandContext::AddBarrier(ID3D12Resource* inResource, D3D12_RESOURCE_STATES inCurrentState, D3D12_RESOURCE_STATES inNewState)
{
	if (mNumQueuedBarriers >= cMaxQueuedBarriers)
	{
		FlushBarriers();
	}

	D3D12_RESOURCE_BARRIER& barrier = mResourceBarriers[mNumQueuedBarriers];
	mNumQueuedBarriers++;

	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = inResource;
	barrier.Transition.StateBefore = inCurrentState;
	barrier.Transition.StateAfter = inNewState;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
}

void CommandContext::FlushBarriers()
{
	if (mNumQueuedBarriers > 0)
	{
		mCommandList->ResourceBarrier(mNumQueuedBarriers, mResourceBarriers.data());
		mNumQueuedBarriers = 0;
	}
}

void CommandContext::SetRenderTargets(D3D12_CPU_DESCRIPTOR_HANDLE inRTV, D3D12_CPU_DESCRIPTOR_HANDLE inDSV)
{
	// TODO: We only support one render target, which is ok, but in the future I'd like more
	mCommandList->OMSetRenderTargets(1, &inRTV, false, &inDSV);
}

void CommandContext::SetDefaultViewportAndScissor(uint32_t inWidth, uint32_t inHeight)
{
	D3D12_VIEWPORT viewport;
	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;
	viewport.Width = static_cast<float>(inWidth);
	viewport.Height = static_cast<float>(inHeight);
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;

	D3D12_RECT scissor;
	scissor.left = 0;
	scissor.top = 0;
	scissor.right = inWidth;
	scissor.bottom = inHeight;

	SetViewport(viewport);
	SetScissorRect(scissor);
}

void CommandContext::SetViewport(const D3D12_VIEWPORT& inViewport)
{
	mCommandList->RSSetViewports(1, &inViewport);
}

void CommandContext::SetScissorRect(const D3D12_RECT& inRect)
{
	mCommandList->RSSetScissorRects(1, &inRect);
}

void CommandContext::SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY inTopology)
{
	mCommandList->IASetPrimitiveTopology(inTopology);
}

void CommandContext::SetPipelineState(ID3D12PipelineState* inPipelineState)
{
	mCommandList->SetPipelineState(inPipelineState);
}

void CommandContext::SetVertexBuffers(const D3D12_VERTEX_BUFFER_VIEW& inView)
{
	mCommandList->IASetVertexBuffers(0, 1, &inView);
}

void CommandContext::SetIndexBuffer(const D3D12_INDEX_BUFFER_VIEW& inView)
{
	mCommandList->IASetIndexBuffer(&inView);
}

void CommandContext::SetRootSignature(ID3D12RootSignature* inRootSignature)
{
	// TODO: Here, and in other functions related to root signatures, 
	// we need to distinguish between graphics and compute
	mCommandList->SetGraphicsRootSignature(inRootSignature);
}

void CommandContext::SetRootCBV(uint32_t inRootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS inAddress)
{
	mCommandList->SetGraphicsRootConstantBufferView(inRootParameterIndex, inAddress);
}

void CommandContext::SetRootCBV(uint32_t inRootParameterIndex, const void* inData, size_t inSize)
{
	TempBuffer buffer =  mTempBufferAllocator.Allocate(inSize, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
	memcpy(buffer.CPUAddress, inData, inSize);

	// TODO: Distinguish between a graphics and a compute conntext
	mCommandList->SetGraphicsRootConstantBufferView(inRootParameterIndex, buffer.GPUAddress);
}

void CommandContext::DrawIndexedInstanced(uint32_t inNumIndicesPerInstance, uint32_t inNumInstances, 
	uint32_t inStartIndexLocation, uint32_t inBaseVertexLocation, uint32_t inStartInstanceLocation)
{
	mCommandList->DrawIndexedInstanced(inNumIndicesPerInstance, inNumInstances, inStartIndexLocation, inBaseVertexLocation, inStartInstanceLocation);
}

void CommandContext::ClearRenderTarget(D3D12_CPU_DESCRIPTOR_HANDLE inRTV, Color inColor)
{
	mCommandList->ClearRenderTargetView(inRTV, inColor, 0, nullptr);
}

void CommandContext::ClearDepthStencil(D3D12_CPU_DESCRIPTOR_HANDLE inDSV, float inDepth, uint8_t inStencil)
{
	// TODO: Once we get to stencil, extend this
	mCommandList->ClearDepthStencilView(inDSV, D3D12_CLEAR_FLAG_DEPTH, inDepth, inStencil, 0, nullptr);
}

void CommandContext::CopyBuffer(const Buffer* inDestination, uint64_t inDestinationOffset, const Buffer* inSource, uint64_t inSourceOffset, uint64_t inSize)
{
	ASSERT(inDestination && inDestination->GetResource());
	ASSERT(inSource && inSource->GetResource());

	mCommandList->CopyBufferRegion(inDestination->GetResource(), inDestinationOffset, inSource->GetResource(), inSourceOffset, inSize);
}
