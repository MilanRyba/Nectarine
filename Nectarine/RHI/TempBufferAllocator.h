#pragma once
#include "Fence.h"

class Device;
class Buffer;
class SyncPoint;

struct TempBuffer
{
	void* MappedMemory = nullptr;
	D3D12_GPU_VIRTUAL_ADDRESS GPUAddress = 0;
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