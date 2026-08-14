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


	uint32_t CreateSRV(Texture* inTexture, TextureSRVSettings inSRVSettings);
	uint32_t CreateSRV(Buffer* inBuffer);
	uint32_t CreateUAV(Texture* inTexture, TextureUAVSettings inUAVSettings);
	uint32_t CreateUAV(Buffer* inBuffer);

	void FreeDescriptors(Texture* inTexture);
	void FreeDescriptors(Buffer* inBuffer);

	ComPtr<ID3DBlob> CompileShader(const char* inFileName, const char* inEntryPoint, EShaderType inType);

	// TODO: This maybe should take reference to the pointer and set it to nullptr
	void SubmitContextWork(CommandContext* inContext);

	void DeferRelease(ID3D12Object* inObject);

	ID3D12Device5* GetDevice() const { return mDevice.Get(); }
	IDXGIFactory4* GetFactory() const { return mDXGIFactory.Get(); }
	SwapChain* GetSwapChain() const { return mSwapChain; }
	uint32_t GetFrameIndex() const { return mFrameIndex; }
	uint32_t GetFrameCount() const { return cFrameCount; } // TODO: This value needs to be better distributed

	CommandQueue* GetGraphicsQueue() const { return mGraphicsQueue; }
	CommandQueue* GetComputeQueue() const { return mComputeQueue; }
	CommandQueue* GetUploadQueue() const { return mUploadQueue; }

	DescriptorHeap* GetCbvSrvUavHeap() const { return mCbvSrvUavHeap; }
	DescriptorHeap* GetRtvHeap() const { return mRtvHeap; }
	DescriptorHeap* GetDsvHeap() const { return mDsvHeap; }

private:
	uint32_t ConvertCommandListTypeToIndex(D3D12_COMMAND_LIST_TYPE inType);

	uint32_t mCurrentBackBufferIdx = 0;

	static const uint32_t cFrameCount = 2;
	uint32_t mFrameIndex = 0;

	ComPtr<IDXGIFactoryX> mDXGIFactory;
	ComPtr<ID3D12DeviceX> mDevice;

	GraphicsCapabilities mGraphicsCapabilities;

	Ref<CommandQueue> mGraphicsQueue;
	Ref<CommandQueue> mComputeQueue;
	Ref<CommandQueue> mUploadQueue;

	Ref<DescriptorHeap> mRtvHeap;
	Ref<DescriptorHeap> mDsvHeap;
	Ref<DescriptorHeap> mCbvSrvUavHeap;

	Ref<SwapChain> mSwapChain;
	
	std::array<std::vector<Ref<CommandContext>>, 3> mContextPool;
	std::array<std::queue<CommandContext*>, 3> mContextFreeList;
	std::array<FencedPool<ComPtr<ID3D12CommandAllocator>>, 3> mCommandAllocatorPool;
	std::mutex mContextAllocationMutex;

	Ref<TempBufferManager> mTempBufferManager;
	Ref<UploadRingBuffer> mUploadRingBuffer;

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

	Ref<Fence> mFrameFence; // Fence object used to signal the end of a frame
	uint64_t mFrameFenceValues[cFrameCount] = {}; // Values that were used to signal completion of one of the two (or three) frames

	std::unique_ptr<ShaderCompiler> mShaderCompiler;

	bool mShuttingDown = false;
};