#include "Pch.h"
#include "Context.h"
#include "Device.h"
#include "Buffer.h"
#include "Texture.h"
#include "RootSignature.h"

CommandContext::CommandContext(Device* inDevice, ComPtr<ID3D12CommandList> inList, D3D12_COMMAND_LIST_TYPE inType, TempBufferManager* inTempBufferManager)
	: GraphicsObject(inDevice), mContextType(inType)
{
	mTempBufferAllocator.Initialize(inTempBufferManager);

	NCR_DX12(inList->QueryInterface(IID_PPV_ARGS(mCommandList.ReleaseAndGetAddressOf())));
}

void CommandContext::Reset()
{
	NCR_ASSERT(mCommandList);
	NCR_ASSERT(mAllocator == nullptr);

	// Get free allocator from device and reset the command list
	mAllocator = GetDevice()->AllocateCommandAllocator(mContextType);
	NCR_DX12(mCommandList->Reset(mAllocator.Get(), nullptr));

	// Calling SetDescriptorHeaps() for D3D12_COMMAND_LIST_TYPE_COPY command list is not valid
	if (mContextType != D3D12_COMMAND_LIST_TYPE_COPY)
	{
		ID3D12DescriptorHeap* heaps[] = {
			GetDevice()->GetCbvSrvUavHeap()->GetHeap()
		};
		mCommandList->SetDescriptorHeaps(1, heaps);
	}

	mCurrentContextState = CommandContextState::None;
}

void CommandContext::Free(const SyncPoint& inSyncPoint)
{
	mTempBufferAllocator.Free(inSyncPoint);
	GetDevice()->FreeCommandAllocator(mAllocator, mContextType, inSyncPoint);
	mAllocator = nullptr;
	GetDevice()->FreeCommandContext(this);
}

void CommandContext::BeginRenderPass(const RenderPassSettings& inRenderPass)
{
	NCR_ASSERT(mIsInRenderPass == false);

	FlushBarriers();

	std::array<D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT> rtvs;
	for (uint32_t i = 0; i < inRenderPass.NumRenderTargets; i++)
	{
		Texture* render_target = inRenderPass.RenderTargets[i].Target;
		if (EnumHasAllFlags(inRenderPass.RenderTargets[i].Flags, ERenderPassColorFlags::Clear))
		{
			NCR_ASSERT(render_target->GetClearValue().Type == TextureClearValue::EClearValueType::Color);
			mCommandList->ClearRenderTargetView(render_target->GetRTV(), render_target->GetClearValue().Color, 0, nullptr);
		}

		rtvs[i] = render_target->GetRTV();
	}

	D3D12_CPU_DESCRIPTOR_HANDLE dsv = {};
	if (inRenderPass.DepthStencilTarget.Target)
	{
		Texture* depth_buffer = inRenderPass.DepthStencilTarget.Target;
		dsv = depth_buffer->GetDSV();

		D3D12_CLEAR_FLAGS clear_flags = (D3D12_CLEAR_FLAGS)0;
		if (EnumHasAllFlags(inRenderPass.DepthStencilTarget.Flags, ERenderPassDepthFlags::ClearDepth))
			clear_flags |= D3D12_CLEAR_FLAG_DEPTH;
		if (EnumHasAllFlags(inRenderPass.DepthStencilTarget.Flags, ERenderPassDepthFlags::ClearStencil))
			clear_flags |= D3D12_CLEAR_FLAG_STENCIL;

		if (clear_flags != (D3D12_CLEAR_FLAGS)0)
		{
			const TextureClearValue clear = depth_buffer->GetClearValue();
			NCR_ASSERT(clear.Type == TextureClearValue::EClearValueType::DepthStencil);
			mCommandList->ClearDepthStencilView(dsv, clear_flags, clear.DepthStencil.Depth, clear.DepthStencil.Stencil, 0, nullptr);
		}
	}

	mCommandList->OMSetRenderTargets(inRenderPass.NumRenderTargets, rtvs.data(), false, dsv.ptr != 0 ? &dsv : nullptr);

	mIsInRenderPass = true;
	mCurrentRenderPassSettings = inRenderPass;

	Texture* target = inRenderPass.DepthStencilTarget.Target ? inRenderPass.DepthStencilTarget.Target : inRenderPass.RenderTargets[0].Target;
	if (target)
		SetDefaultViewportAndScissor(target->GetWidth(), target->GetHeight());
}

void CommandContext::EndRenderPass()
{
	NCR_ASSERT(mIsInRenderPass);

	// TODO: Resolve render targets in the future

	mIsInRenderPass = false;
}

void CommandContext::DrawIndexedInstanced(uint32_t inNumIndicesPerInstance, uint32_t inNumInstances,
	uint32_t inStartIndexLocation, uint32_t inBaseVertexLocation, uint32_t inStartInstanceLocation)
{
	NCR_ASSERT(mCurrentContextState == CommandContextState::Graphics);
	mCommandList->DrawIndexedInstanced(inNumIndicesPerInstance, inNumInstances, inStartIndexLocation, inBaseVertexLocation, inStartInstanceLocation);
}

void CommandContext::Dispatch(uint32_t inThreadGroupsX, uint32_t inThreadGroupsY, uint32_t inThreadGroupsZ)
{
	NCR_ASSERT(mCurrentContextState == CommandContextState::Compute);

	FlushBarriers();
	mCommandList->Dispatch(inThreadGroupsX, inThreadGroupsY, inThreadGroupsZ);
}

void CommandContext::CopyResource(const GraphicsResource* inDestination, const GraphicsResource* inSource)
{
	NCR_ASSERT(inDestination && inDestination->GetResource(), "Destination resource is invalid.");
	NCR_ASSERT(inSource && inSource->GetResource(), "Source resource is invalid.");

	FlushBarriers();

	mCommandList->CopyResource(inDestination->GetResource(), inSource->GetResource());
}

void CommandContext::CopyBuffer(const Buffer* inDestination, uint64_t inDestinationOffset, const Buffer* inSource, uint64_t inSourceOffset, uint64_t inSize)
{
	NCR_ASSERT(inDestination && inDestination->GetResource());
	NCR_ASSERT(inSource && inSource->GetResource());

	mCommandList->CopyBufferRegion(inDestination->GetResource(), inDestinationOffset, inSource->GetResource(), inSourceOffset, inSize);
}

void CommandContext::AddBarrier(GraphicsResource* inResource, D3D12_RESOURCE_STATES inNewState)
{
	if (inResource->GetResourceState() == inNewState)
		return;

	if (mNumQueuedBarriers >= cMaxQueuedBarriers)
	{
		FlushBarriers();
	}

	D3D12_RESOURCE_BARRIER& barrier = mResourceBarriers[mNumQueuedBarriers];
	mNumQueuedBarriers++;

	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = inResource->GetResource();
	barrier.Transition.StateBefore = inResource->GetResourceState();
	barrier.Transition.StateAfter = inNewState;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;

	inResource->SetResourceState(inNewState);
}

void CommandContext::FlushBarriers()
{
	if (mNumQueuedBarriers > 0)
	{
		mCommandList->ResourceBarrier(mNumQueuedBarriers, mResourceBarriers.data());
		mNumQueuedBarriers = 0;
	}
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

void CommandContext::SetGraphicsRootSignature(const RootSignature* inRootSignature)
{
	mCurrentContextState = CommandContextState::Graphics;
	mCommandList->SetGraphicsRootSignature(inRootSignature->GetRootSignature());
}

void CommandContext::SetComputeRootSignature(const RootSignature* inRootSignature)
{
	mCurrentContextState = CommandContextState::Compute;
	mCommandList->SetComputeRootSignature(inRootSignature->GetRootSignature());
}

void CommandContext::SetRootCBV(uint32_t inRootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS inAddress)
{
	NCR_ASSERT(mCurrentContextState != CommandContextState::None);
	
	if (mCurrentContextState == CommandContextState::Graphics)
		mCommandList->SetGraphicsRootConstantBufferView(inRootParameterIndex, inAddress);
	else if (mCurrentContextState == CommandContextState::Compute)
		mCommandList->SetComputeRootConstantBufferView(inRootParameterIndex, inAddress);
}

void CommandContext::SetRootCBV(uint32_t inRootParameterIndex, const void* inData, size_t inSize)
{
	NCR_ASSERT(mCurrentContextState != CommandContextState::None);

	TempBuffer buffer =  mTempBufferAllocator.Allocate(inSize, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
	memcpy(buffer.CPUAddress, inData, inSize);

	if (mCurrentContextState == CommandContextState::Graphics)
		mCommandList->SetGraphicsRootConstantBufferView(inRootParameterIndex, buffer.GPUAddress);
	else if (mCurrentContextState == CommandContextState::Compute)
		mCommandList->SetComputeRootConstantBufferView(inRootParameterIndex, buffer.GPUAddress);
}
