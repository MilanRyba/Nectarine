#pragma once
#include "TempBufferAllocator.h"
#include "GraphicsObject.h"

class Device;
class SyncPoint;
class Buffer;

class CommandContext : public GraphicsObject
{
public:
	// Constructor
	// @param inDevice Pointer to the main device object
	// @param inList Command list that will be used by this context for recording
	// @param inType Type of the command context which determines on which queue the commands will be submitted
	CommandContext(Device* inDevice, ComPtr<ID3D12CommandList> inList, D3D12_COMMAND_LIST_TYPE inType, TempBufferManager* inTempBufferManager);

	void Reset();
	void Free(const SyncPoint& inSyncPoint);

	void AddBarrier(ID3D12Resource* inResource, D3D12_RESOURCE_STATES inCurrentState, D3D12_RESOURCE_STATES inNewState);
	void FlushBarriers();

	void ClearRenderTarget(D3D12_CPU_DESCRIPTOR_HANDLE inRTV, Color inColor);
	void ClearDepthStencil(D3D12_CPU_DESCRIPTOR_HANDLE inDSV, float inDepth, uint8_t inStencil);

	void SetRenderTargets(D3D12_CPU_DESCRIPTOR_HANDLE inRTV, D3D12_CPU_DESCRIPTOR_HANDLE inDSV);
	void SetDefaultViewportAndScissor(uint32_t inWidth, uint32_t inHeight);
	void SetViewport(const D3D12_VIEWPORT& inViewport);
	void SetScissorRect(const D3D12_RECT& inRect);
	void SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY inTopology);
	void SetPipelineState(ID3D12PipelineState* inPipelineState);
	void SetVertexBuffers(const D3D12_VERTEX_BUFFER_VIEW& inView);
	void SetIndexBuffer(const D3D12_INDEX_BUFFER_VIEW& inView);
	void SetRootSignature(ID3D12RootSignature* inRootSignature);

	void SetRootCBV(uint32_t inRootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS inAddress);
	void SetRootCBV(uint32_t inRootParameterIndex, const void* inData, size_t inSize);

	template<typename T>
	void SetRootCBV(uint32_t inRootParameterIndex, const T& inData)
	{
		static_assert(!std::is_pointer_v<T>, "Provided type is a pointer.");
		SetRootCBV(inRootParameterIndex, &inData, sizeof(T));
	}


	void DrawIndexedInstanced(uint32_t inNumIndicesPerInstance, uint32_t inNumInstances,
		uint32_t inStartIndexLocation, uint32_t inBaseVertexLocation, uint32_t inStartInstanceLocation);

	void CopyBuffer(const Buffer* inDestination, uint64_t inDestinationOffset, const Buffer* inSource, uint64_t inSourceOffset, uint64_t inSize);

	ID3D12GraphicsCommandListX* GetCommandList() const { return mCommandList.Get(); }
	D3D12_COMMAND_LIST_TYPE GetContextType() const { return mContextType; }

private:
	constexpr static uint32_t cMaxQueuedBarriers = 12;

	// Device* mDevice;
	D3D12_COMMAND_LIST_TYPE mContextType;

	ComPtr<ID3D12GraphicsCommandListX> mCommandList;
	ComPtr<ID3D12CommandAllocator> mAllocator;

	TempBufferAllocator mTempBufferAllocator;

	std::array<D3D12_RESOURCE_BARRIER, cMaxQueuedBarriers> mResourceBarriers = {};
	uint32_t mNumQueuedBarriers = 0;

};