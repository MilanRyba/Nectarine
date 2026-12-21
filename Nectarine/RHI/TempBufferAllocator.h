#pragma once
#include "Fence.h"

class Device;
class Buffer;
class SyncPoint;

struct TempBuffer
{
	Ref<Buffer> BackingResource = nullptr;
	D3D12_GPU_VIRTUAL_ADDRESS GPUAddress = 0;
	void* MappedMemory = nullptr;

	uint64_t Offset = 0; ///< Offset in the BackingResource
	uint64_t Size = 0; ///< Size in bytes of the temp buffer allocation

	template<typename T>
	T& As()
	{
		NCR_ASSERT(sizeof(T) <= Size);
		return *static_cast<T*>(MappedMemory);
	}

	void Store(const void* inData, uint64_t inSize = 0)
	{
		NCR_ASSERT(inSize <= Size);
		memcpy(MappedMemory, inData, inSize > 0 ? inSize : Size);
	}
};

class TempBufferManager : public RefTarget<TempBufferManager>
{
public:
	TempBufferManager(Device* inDevice, uint64_t inPageSize);

	Ref<Buffer> AllocatePage();
	void FreePages(const std::vector<Ref<Buffer>>& inPages, const SyncPoint& inSyncPoint);

	uint64_t GetPageSize() const { return mPageSize; }

private:
	Device* mDevice;

	uint64_t mPageSize;
	FencedPool<Ref<Buffer>> mPagePool;
};

class TempBufferAllocator
{
public:
	// CANT THIS JUST BE A CONSTRUCTOR??
	void Initialize(TempBufferManager* inManager);
	TempBuffer Allocate(uint64_t inSize, uint32_t inAlignment);
	void Free(const SyncPoint& inSyncPoint);

private:
	TempBufferManager* mManager;

	Ref<Buffer> mCurrentPage;
	uint64_t mCurrentPageOffset = 0;
	std::vector<Ref<Buffer>> mUsedPages;
};
