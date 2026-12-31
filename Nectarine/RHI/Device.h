#pragma once

#include "SwapChain.h"
#include "CommandQueue.h"
#include "Fence.h"
#include "Context.h"
#include "Buffer.h"
#include "Texture.h"
#include "DescriptorHeap.h"
#include "UploadRingBuffer.h"
#include "ShaderCompiler.h"

#include <span>

class Window;

class GraphicsCapabilities
{
public:
	void Initialize(Device* inDevice);

	/// Get the highest supported shader model by the current device
	void GetShaderModel(uint8_t& outMajor, uint8_t& outMinor) const;

private:
	CD3DX12FeatureSupport mFeatureSupport;
};

class Device : public RefTarget<Device>
{
public:
	Device(Window* inWindow);
	~Device();

	void BeginFrame();
	void EndFrame();

	void WaitForGPU();

	void OnWindowResized(uint32_t inWidth, uint32_t inHeight);

	CommandContext* AllocateCommandContext(D3D12_COMMAND_LIST_TYPE inType);
	void FreeCommandContext(CommandContext* inContext);

	ComPtr<ID3D12CommandAllocator> AllocateCommandAllocator(D3D12_COMMAND_LIST_TYPE inType);
	void FreeCommandAllocator(ComPtr<ID3D12CommandAllocator>& inAllocator, D3D12_COMMAND_LIST_TYPE inType, const SyncPoint& inSyncPoint);

	Ref<Texture> CreateTexture(const TextureSettings& inSettings, const char* inName, std::span<D3D12_SUBRESOURCE_DATA> inInitData = {});
	Ref<Texture> CreateTextureFromFile(const char* inFileName, const char* inName, bool inSRGB = false);

	/// Create texture for a swap chain resource. Creates SRV and RTV.
	/// @param inResource D3D12 resource that you obtained from IDXGISwapChain::GetBuffer()
	/// @param inIndex Back buffer index - used for naming the resource
	Ref<Texture> CreateTextureForSwapChain(ID3D12ResourceX* inResource, uint32_t inIndex);

	Ref<Buffer> CreateBuffer(const BufferSettings& inSettings, const char* inName, const void* inInitData = nullptr);

	// TODO: At the moment we create a 'generic' SRV and UAV (spanning the entire resource, only first mip for UAVs...).
	//       In the future we should allow for a finer control over creating these views,  
	//       especially when we start dealing with mip maps for textures.
	// TODO: inSRVFormat is temporary because we need a different format for reading the depth buffer.
	void CreateTextureViews(Texture* inTexture, DXGI_FORMAT inSRVFormat);
	void CreateBufferViews(Buffer* inBuffer);

	void FreeResourceDescriptor(ResourceView& inResourceView);
	Descriptor GetResourceDescriptor(ResourceView inResourceView);

	ComPtr<ID3DBlob> CompileShader(const char* inFileName, const char* inEntryPoint, EShaderType inType, Span<ShaderDefine> inDefines = {});

	// TODO: This maybe should take reference to the pointer and set it to nullptr
	SyncPoint SubmitContextWork(CommandContext* inContext);

	void DeferRelease(ID3D12Object* inObject);

	ID3D12DeviceX* GetDevice() const { return mDevice.Get(); }
	IDXGIFactoryX* GetFactory() const { return mDXGIFactory.Get(); }
	SwapChain* GetSwapChain() const { return mSwapChain; }
	uint32_t GetFrameIndex() const { return mFrameIndex; }
	static uint32_t GetFrameIndexUnbound() { return sFrameIndexUnbound; }
	uint32_t GetFrameCount() const { return cFrameCount; } // TODO: This value needs to be better distributed

	CommandQueue* GetGraphicsQueue() const { return mGraphicsQueue; }
	CommandQueue* GetComputeQueue() const { return mComputeQueue; }
	CommandQueue* GetUploadQueue() const { return mUploadQueue; }

	ShaderVisibleDescriptorHeap* GetResourceHeap() const { return mResourceHeap; }

	UploadRingBuffer* GetUploadRingBuffer() const { return mUploadRingBuffer; }

	CommandSignature* GetDispatchCommandSignature() const { return mDispatchCommandSignature; }

private:
	void SyncFrame();

	void CreateCommandSignatures();

	uint32_t ConvertCommandListTypeToIndex(D3D12_COMMAND_LIST_TYPE inType);

	uint32_t mCurrentBackBufferIdx = 0;

	static const uint32_t cFrameCount = 2;
	uint32_t mFrameIndex = 0;
	static inline uint32_t sFrameIndexUnbound = 0;

	ComPtr<IDXGIFactoryX> mDXGIFactory;
	ComPtr<ID3D12DeviceX> mDevice;

	GraphicsCapabilities mGraphicsCapabilities;

	Ref<Fence> mFrameFence;                       ///< Fence object used to signal the end of a frame
	uint64_t mFrameFenceValues[cFrameCount] = {}; ///< Values that were used to signal completion of one of the two (or three) frames

	Ref<CommandQueue> mGraphicsQueue;
	Ref<CommandQueue> mComputeQueue;
	Ref<CommandQueue> mUploadQueue;

	Ref<ShaderVisibleDescriptorHeap> mResourceHeap; ///< CBV/SRV/UAV descriptor heap

	Ref<SwapChain> mSwapChain;
	
	std::array<std::vector<Ref<CommandContext>>, 3> mContextPool;
	std::array<std::queue<CommandContext*>, 3> mContextFreeList;
	std::array<FencedPool<ComPtr<ID3D12CommandAllocator>>, 3> mCommandAllocatorPool;
	std::mutex mContextAllocationMutex;

	Ref<TempBufferManager> mTempBufferManager;
	Ref<UploadRingBuffer> mUploadRingBuffer;

	Ref<CommandSignature> mDispatchCommandSignature;

	class DeferredReleaseQueue : public GraphicsObject
	{
	public:
		struct ObjectForDeferredRelease
		{
			ID3D12Object* Object;
			SyncPoint Sync;
		};

		DeferredReleaseQueue(Device* inDevice);
		~DeferredReleaseQueue();

		void EnqueueObject(ID3D12Object* inObject, Fence* inFence);
		void CollectGarbage();

	private:
		std::mutex mReleaseMutex;
		std::queue<ObjectForDeferredRelease> mReleaseQueue;
	};
	DeferredReleaseQueue mDeferredReleaseQueue;

	std::unique_ptr<ShaderCompiler> mShaderCompiler;

	bool mShuttingDown = false;
};
