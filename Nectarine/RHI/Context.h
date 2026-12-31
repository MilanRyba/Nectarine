#pragma once
#include "TempBufferAllocator.h"
#include "GraphicsObject.h"

class Device;
class SyncPoint;
class Buffer;
class Texture;
class RootSignature;
class CommandSignature;

enum class CommandContextState : uint8_t
{
	None = 0, 
	Graphics,
	Compute
};

enum class ERenderPassColorFlags : uint8_t
{
	None = 0,
	Clear = 1 << 0,
};
DECLARE_ENUM_CLASS_OPERATORS(ERenderPassColorFlags);

enum class ERenderPassDepthFlags : uint8_t
{
	None = 0,
	ClearDepth = 1 << 0,
	ClearStencil = 1 << 1,

	Clear = ClearDepth | ClearStencil,
};
DECLARE_ENUM_CLASS_OPERATORS(ERenderPassDepthFlags);

struct RenderPassSettings
{
	struct RenderTargetSettings
	{
		Texture* Target = nullptr;
		ERenderPassColorFlags Flags = ERenderPassColorFlags::None;
	};

	struct DepthTargetSettings
	{
		Texture* Target = nullptr;
		ERenderPassDepthFlags Flags = ERenderPassDepthFlags::None;
	};

	RenderPassSettings() = default;
	RenderPassSettings(Texture* inRenderTarget, ERenderPassColorFlags inColorFlags, Texture* inDepthBuffer, ERenderPassDepthFlags inDepthFlags)
		: NumRenderTargets(1)
	{
		RenderTargets[0].Target = inRenderTarget;
		RenderTargets[0].Flags = inColorFlags;
		DepthStencilTarget.Target = inDepthBuffer;
		DepthStencilTarget.Flags = inDepthFlags;
	}

	static RenderPassSettings DepthOnly(Texture* inDepthBuffer, ERenderPassDepthFlags inDepthFlags)
	{
		RenderPassSettings settings;
		settings.DepthStencilTarget.Target = inDepthBuffer;
		settings.DepthStencilTarget.Flags = inDepthFlags;
		return settings;
	}

	uint32_t NumRenderTargets = 0;
	std::array<RenderTargetSettings, D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT> RenderTargets;
	DepthTargetSettings DepthStencilTarget = {};
};

class CommandContext : public GraphicsObject
{
public:
	/// Constructor
	/// @param inDevice Pointer to the main device object
	/// @param inList Command list that will be used by this context for recording
	/// @param inType Type of the command context which determines on which queue the commands will be submitted
	CommandContext(Device* inDevice, ComPtr<ID3D12CommandList> inList, D3D12_COMMAND_LIST_TYPE inType, TempBufferManager* inTempBufferManager);

	void Reset();
	void Free(const SyncPoint& inSyncPoint);

	/// Bind and clear render targets + depth buffer described by inRenderPass.
	void BeginRenderPass(const RenderPassSettings& inRenderPass);
	void EndRenderPass();

	void DrawIndexedInstanced(uint32_t inNumIndicesPerInstance, uint32_t inNumInstances,
		uint32_t inStartIndexLocation, uint32_t inBaseVertexLocation, uint32_t inStartInstanceLocation);

	/// Dispatch a compute shader with the specified number of thread groups.
	void Dispatch(uint32_t inThreadGroupsX, uint32_t inThreadGroupsY = 1, uint32_t inThreadGroupsZ = 1);
	void Dispatch(const Uint3& inGroupCounts);

	void DispatchMesh(uint32_t inThreadGroupsX, uint32_t inThreadGroupsY = 1, uint32_t inThreadGroupsZ = 1);

	void ExecuteIndirect(const CommandSignature* inCommandSignature, uint32_t inMaxCommandCount, Buffer* inArgumentBuffer, uint32_t inArgumentBufferOffset);

	// TODO: Switch destination and source order (to source, destination)
	void CopyResource(const GraphicsResource* inSource, const GraphicsResource* inDestination);
	void CopyTexture(const Texture* inSource, const Buffer* inDestination, const Uint3& inSourceOffset, const Uint3& inSourceSize, 
		uint32_t inSourceMip = 0, uint32_t inArrayIndex = 0, uint32_t inDestinationOffset = 0);
	void CopyBuffer(const Buffer* inDestination, uint64_t inDestinationOffset, const Buffer* inSource, uint64_t inSourceOffset, uint64_t inSize);

	void AddBarrier(GraphicsResource* inResource, D3D12_RESOURCE_STATES inNewState);

	/// Add a barrier for a resource in which all unordered access view (UAV) accesses (reads or writes) 
	/// must complete before any future UAV accesses (read or write) can begin.
	/// Use nullptr to indicate that any UAV access could require the barrier.
	void AddUAVBarrier(GraphicsResource* inResource = nullptr);
	void FlushBarriers();

	/// Sets all of the elements in a texture to the specified float values.
	/// inTexture must be in D3D12_RESOURCE_STATE_UNORDERED_ACCESS state.
	void ClearTextureFloat(const Texture* inTexture, const Vector4& inValues = Vector4::Zero);
	void ClearRenderTarget(D3D12_CPU_DESCRIPTOR_HANDLE inRTV, Color inColor);
	void ClearDepthStencil(D3D12_CPU_DESCRIPTOR_HANDLE inDSV, float inDepth, uint8_t inStencil);
	void ClearBufferUint(const Buffer* inBuffer, const Uint4& inValues = Uint4(0u));

	void SetDefaultViewportAndScissor(uint32_t inWidth, uint32_t inHeight);
	void SetViewport(const D3D12_VIEWPORT& inViewport);
	void SetScissorRect(const D3D12_RECT& inRect);
	void SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY inTopology);
	void SetPipelineState(ID3D12PipelineState* inPipelineState);
	void SetVertexBuffers(const D3D12_VERTEX_BUFFER_VIEW& inView);
	void SetIndexBuffer(const D3D12_INDEX_BUFFER_VIEW& inView);
	void SetGraphicsRootSignature(const RootSignature* inRootSignature);
	void SetComputeRootSignature(const RootSignature* inRootSignature);

	void SetRootCBV(uint32_t inRootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS inAddress);
	void SetRootSRV(uint32_t inRootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS inAddress);

	void SetRootCBV(uint32_t inRootParameterIndex, const void* inData, size_t inSize);
	void SetRootSRV(uint32_t inRootParameterIndex, const void* inData, size_t inSize);

	template<typename T>
	void SetRootCBV(uint32_t inRootParameterIndex, const T& inData)
	{
		static_assert(!std::is_pointer_v<T>, "Provided type is a pointer.");
		SetRootCBV(inRootParameterIndex, &inData, sizeof(T));
	}

	template<typename T>
	void SetRootSRV(uint32_t inRootParameterIndex, const T& inData)
	{
		static_assert(!std::is_pointer_v<T>, "Provided type is a pointer.");
		SetRootSRV(inRootParameterIndex, &inData, sizeof(T));
	}

	TempBuffer AllocateTempBuffer(uint64_t inSize, uint32_t inAlignment = 16);
	TempBuffer AllocateConstantBuffer(uint64_t inSize)
	{
		return AllocateTempBuffer(inSize, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
	}

	void RecordTimestamp(ID3D12QueryHeap* inHeap, uint32_t inQueryIndex);

	ID3D12GraphicsCommandListX* GetCommandList() const { return mCommandList.Get(); }
	D3D12_COMMAND_LIST_TYPE GetContextType() const { return mContextType; }

private:
	D3D12_CPU_DESCRIPTOR_HANDLE CreateRTV(uint32_t inSlot, const Texture* inTexture);
	D3D12_CPU_DESCRIPTOR_HANDLE CreateDSV(const Texture* inTexture);

	constexpr static uint32_t cMaxQueuedBarriers = 12;

	/// The type that was used during command list and command allocator creation.
    /// Dictates on which queue the recorded commands will be executed.
	D3D12_COMMAND_LIST_TYPE mContextType; 

	CommandContextState mCurrentContextState = CommandContextState::None;

	ComPtr<ID3D12GraphicsCommandListX> mCommandList;
	ComPtr<ID3D12CommandAllocator> mAllocator;

	// See the constructor for the reason why RTV and DSV heaps are managed by the CommandContext
	ComPtr<ID3D12DescriptorHeap> mRtvHeap; ///< Descriptor heap for up to D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT render target views
	uint32_t mRtvDescriptorSize = 0;       ///< Size of a render target view descriptor
	ComPtr<ID3D12DescriptorHeap> mDsvHeap; ///< Descriptor heap for a single depth stencil view

	TempBufferAllocator mTempBufferAllocator;

	std::array<D3D12_RESOURCE_BARRIER, cMaxQueuedBarriers> mResourceBarriers = {};
	uint32_t mNumQueuedBarriers = 0;

	RenderPassSettings mCurrentRenderPassSettings;
	bool mIsInRenderPass = false;
};

class CommandSignature : public GraphicsObject
{
public:
	CommandSignature(Device* inDevice, ID3D12CommandSignature* inCommandSignature);
	ID3D12CommandSignature* Get() const { return mCommandSignature.Get(); }

private:
	ComPtr<ID3D12CommandSignature> mCommandSignature;
};
