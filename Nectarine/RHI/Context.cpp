#include "Pch.h"
#include "Context.h"
#include "Device.h"
#include "Buffer.h"
#include "Texture.h"
#include "RootSignature.h"

#include "DX12Helper.h"

CommandContext::CommandContext(Device* inDevice, ComPtr<ID3D12CommandList> inList, D3D12_COMMAND_LIST_TYPE inType, TempBufferManager* inTempBufferManager)
	: GraphicsObject(inDevice), mContextType(inType)
{
	mTempBufferAllocator.Initialize(inTempBufferManager);

	NCR_VERIFY_HR(inList->QueryInterface(IID_PPV_ARGS(mCommandList.ReleaseAndGetAddressOf())));

	// We do not have a single global RTV or DSV heap like we have CBV/SRV/UAV heap inside of Device.
	// Instead we create one RTV heap and one DSV heap command list. See the below paragraph from DirectX-Specs:
	// https://microsoft.github.io/DirectX-Specs/d3d/ResourceBinding.html#non-shader-visible-descriptor-heaps
	// "RTVs and DSVs get bound to the pipeline by having their contents recorded into / interpreted by the command list directly, 
	//  rather than being pointed to via descriptor tables which reference the descriptor heap at command list execution on the GPU. 
	//  As soon as a bind call, like SetRenderTargets() on the command list, returns back to the app, 
	//  the source (non shader visible) descriptor heap location is free to be immediately changed by the application 
	//  in preparation for the next call. In other words the driver doesn’t hold a reference to application provided memory."
	// 
	// The RTV heap has D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT (8) descriptors and the DSV heap has only 1 descriptor as this 
	// is the maximum count for a single render pass.

	{
		D3D12_DESCRIPTOR_HEAP_DESC heap_desc = {};
		heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		heap_desc.NumDescriptors = D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT;
		heap_desc.NodeMask = 0;
		heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

		NCR_VERIFY_HR(inDevice->GetDevice()->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&mRtvHeap)));
		NCR_VERIFY_HR(mRtvHeap->SetName(L"RTV Heap"));

		mRtvDescriptorSize = inDevice->GetDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	}

	{
		D3D12_DESCRIPTOR_HEAP_DESC heap_desc = {};
		heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		heap_desc.NumDescriptors = 1;
		heap_desc.NodeMask = 0;
		heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

		NCR_VERIFY_HR(inDevice->GetDevice()->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&mDsvHeap)));
		NCR_VERIFY_HR(mDsvHeap->SetName(L"DSV Heap"));
	}
}

void CommandContext::Reset()
{
	NCR_ASSERT(mCommandList);
	NCR_ASSERT(mAllocator == nullptr);

	// Get free allocator from device and reset the command list
	mAllocator = GetDevice()->AllocateCommandAllocator(mContextType);
	NCR_VERIFY_HR(mCommandList->Reset(mAllocator.Get(), nullptr));

	// Calling SetDescriptorHeaps() for D3D12_COMMAND_LIST_TYPE_COPY command list is not valid
	if (mContextType != D3D12_COMMAND_LIST_TYPE_COPY)
	{
		ID3D12DescriptorHeap* heaps[] = {
			GetDevice()->GetResourceHeap()->GetHeap()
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
		D3D12_CPU_DESCRIPTOR_HANDLE rtv = CreateRTV(i, render_target);
		if (EnumHasAllFlags(inRenderPass.RenderTargets[i].Flags, ERenderPassColorFlags::Clear))
		{
			NCR_ASSERT(render_target->GetClearValue().Type == TextureClearValue::EClearValueType::Color);
			mCommandList->ClearRenderTargetView(rtv, render_target->GetClearValue().Color, 0, nullptr);
		}

		rtvs[i] = rtv;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE dsv = {};
	if (inRenderPass.DepthStencilTarget.Target)
	{
		Texture* depth_buffer = inRenderPass.DepthStencilTarget.Target;
		dsv = CreateDSV(depth_buffer);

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

void CommandContext::Dispatch(const Uint3& inGroupCounts)
{
	Dispatch(inGroupCounts.x, inGroupCounts.y, inGroupCounts.z);
}

void CommandContext::DispatchMesh(uint32_t inThreadGroupsX, uint32_t inThreadGroupsY, uint32_t inThreadGroupsZ)
{
	NCR_ASSERT(mCurrentContextState == CommandContextState::Graphics);

	FlushBarriers();
	mCommandList->DispatchMesh(inThreadGroupsX, inThreadGroupsY, inThreadGroupsZ);
}

void CommandContext::ExecuteIndirect(const CommandSignature* inCommandSignature, uint32_t inMaxCommandCount, Buffer* inArgumentBuffer, uint32_t inArgumentBufferOffset)
{
	NCR_ASSERT(mCurrentContextState != CommandContextState::None);

	FlushBarriers();
	mCommandList->ExecuteIndirect(inCommandSignature->Get(), inMaxCommandCount, inArgumentBuffer->GetResource(), inArgumentBufferOffset, nullptr, 0);
}

void CommandContext::CopyResource(const GraphicsResource* inSource, const GraphicsResource* inDestination)
{
	NCR_ASSERT_MSG(inSource && inSource->GetResource(), "Source resource is invalid.");
	NCR_ASSERT_MSG(inDestination && inDestination->GetResource(), "Destination resource is invalid.");

	FlushBarriers();

	mCommandList->CopyResource(inDestination->GetResource(), inSource->GetResource());
}

void CommandContext::CopyTexture(const Texture* inSource, const Buffer* inDestination, 
	const Uint3& inSourceOffset, const Uint3& inSourceSize, uint32_t inSourceMip, uint32_t inArrayIndex, uint32_t inDestinationOffset)
{
	NCR_ASSERT(inSource && inSource->GetResource());
	NCR_ASSERT(inDestination && inDestination->GetResource());

	D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {
		.Offset = 0,
		.Footprint = {
			.Format = inSource->GetFormat(),
			.Width = inSourceSize.x,
			.Height = inSourceSize.y,
			.Depth = inSourceSize.z,
			.RowPitch = Math::AlignUp<uint32_t>(DX12::GetRowPitch(inSource->GetFormat(), inSourceSize.x), D3D12_TEXTURE_DATA_PITCH_ALIGNMENT)
		}
	};

	uint32_t subresource = D3D12CalcSubresource(0, 0, 0, inSource->GetNumMips(), inSource->GetArraySize());
	CD3DX12_TEXTURE_COPY_LOCATION src_location(inSource->GetResource(), subresource);
	CD3DX12_TEXTURE_COPY_LOCATION dest_location(inDestination->GetResource(), footprint);

	FlushBarriers();

	CD3DX12_BOX src_box(inSourceOffset.x, inSourceOffset.y, inSourceOffset.z,
		inSourceOffset.x + inSourceSize.x, inSourceOffset.y + inSourceSize.y, inSourceOffset.z + inSourceSize.z);
	mCommandList->CopyTextureRegion(&dest_location, inDestinationOffset, 0, 0, &src_location, &src_box);
}

void CommandContext::CopyBuffer(const Buffer* inDestination, uint64_t inDestinationOffset, const Buffer* inSource, uint64_t inSourceOffset, uint64_t inSize)
{
	NCR_ASSERT(inDestination && inDestination->GetResource());
	NCR_ASSERT(inSource && inSource->GetResource());

	FlushBarriers();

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

void CommandContext::AddUAVBarrier(GraphicsResource* inResource)
{
	if (mNumQueuedBarriers >= cMaxQueuedBarriers)
	{
		FlushBarriers();
	}

	D3D12_RESOURCE_BARRIER& barrier = mResourceBarriers[mNumQueuedBarriers];
	mNumQueuedBarriers++;

	barrier = CD3DX12_RESOURCE_BARRIER::UAV(inResource ? inResource->GetResource() : nullptr);
}

void CommandContext::FlushBarriers()
{
	if (mNumQueuedBarriers > 0)
	{
		mCommandList->ResourceBarrier(mNumQueuedBarriers, mResourceBarriers.data());
		mNumQueuedBarriers = 0;
	}
}

void CommandContext::ClearTextureFloat(const Texture* inTexture, const Vector4& inValues)
{
	NCR_ASSERT(inTexture);
	ResourceView uav = inTexture->GetUAV();

	NCR_ASSERT(uav.IsValid());
	Descriptor descriptor = GetDevice()->GetResourceHeap()->DescriptorFromResourceView(uav);

	FlushBarriers();

	mCommandList->ClearUnorderedAccessViewFloat(descriptor.GPUHandle, descriptor.CPUOnlyHandle, inTexture->GetResource(), &inValues.x, 0, nullptr);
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

void CommandContext::ClearBufferUint(const Buffer* inBuffer, const Uint4& inValues)
{
	NCR_ASSERT(inBuffer);
	ResourceView uav = inBuffer->GetUAV();

	NCR_ASSERT(uav.IsValid());
	Descriptor descriptor = GetDevice()->GetResourceHeap()->DescriptorFromResourceView(uav);

	FlushBarriers();

	mCommandList->ClearUnorderedAccessViewUint(descriptor.GPUHandle, descriptor.CPUOnlyHandle, inBuffer->GetResource(), &inValues.x, 0, nullptr);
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

void CommandContext::SetRootSRV(uint32_t inRootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS inAddress)
{
	NCR_ASSERT(mCurrentContextState != CommandContextState::None);

	if (mCurrentContextState == CommandContextState::Graphics)
		mCommandList->SetGraphicsRootShaderResourceView(inRootParameterIndex, inAddress);
	else if (mCurrentContextState == CommandContextState::Compute)
		mCommandList->SetComputeRootShaderResourceView(inRootParameterIndex, inAddress);
}

void CommandContext::SetRootCBV(uint32_t inRootParameterIndex, const void* inData, size_t inSize)
{
	TempBuffer buffer = mTempBufferAllocator.Allocate(inSize, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
	memcpy(buffer.MappedMemory, inData, inSize);
	SetRootCBV(inRootParameterIndex, buffer.GPUAddress);
}

void CommandContext::SetRootSRV(uint32_t inRootParameterIndex, const void* inData, size_t inSize)
{
	// TODO: Must this be 256? Try 4 alignment.
	TempBuffer buffer = mTempBufferAllocator.Allocate(inSize, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
	memcpy(buffer.MappedMemory, inData, inSize);
	SetRootSRV(inRootParameterIndex, buffer.GPUAddress);
}

TempBuffer CommandContext::AllocateTempBuffer(uint64_t inSize, uint32_t inAlignment)
{
	return mTempBufferAllocator.Allocate(inSize, inAlignment);
}

void CommandContext::RecordTimestamp(ID3D12QueryHeap* inHeap, uint32_t inQueryIndex)
{
	mCommandList->EndQuery(inHeap, D3D12_QUERY_TYPE_TIMESTAMP, inQueryIndex);
}

D3D12_CPU_DESCRIPTOR_HANDLE CommandContext::CreateRTV(uint32_t inSlot, const Texture* inTexture)
{
	D3D12_CPU_DESCRIPTOR_HANDLE rtv = CD3DX12_CPU_DESCRIPTOR_HANDLE(mRtvHeap->GetCPUDescriptorHandleForHeapStart(), inSlot, mRtvDescriptorSize);
	GetD3D12Device()->CreateRenderTargetView(inTexture->GetResource(), nullptr, rtv);
	return rtv;
}

D3D12_CPU_DESCRIPTOR_HANDLE CommandContext::CreateDSV(const Texture* inTexture)
{
	D3D12_CPU_DESCRIPTOR_HANDLE dsv = mDsvHeap->GetCPUDescriptorHandleForHeapStart();
	GetD3D12Device()->CreateDepthStencilView(inTexture->GetResource(), nullptr, dsv);
	return dsv;
}

CommandSignature::CommandSignature(Device* inDevice, ID3D12CommandSignature* inCommandSignature)
	: GraphicsObject(inDevice), mCommandSignature(inCommandSignature)
{
}
