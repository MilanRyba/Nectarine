#include "Pch.h"
#include "TempBufferAllocator.h"
#include "Device.h"
#include "Fence.h"
#include "Buffer.h"

TempBufferManager::TempBufferManager(Device* inDevice, uint64_t inPageSize)
	: mDevice(inDevice), mPageSize(inPageSize)
{
}

Ref<Buffer> TempBufferManager::AllocatePage()
{
	auto CreatePage = [this]()
		{
			return mDevice->CreateBuffer(BufferSettings{ .Size = mPageSize, .Flags = EBufferFlags::Upload }, "Page Buffer");
		};
	return mPagePool.Allocate(CreatePage);
}

void TempBufferManager::FreePages(const std::vector<Ref<Buffer>>& inPages, const SyncPoint& inSyncPoint)
{
	for (auto page : inPages)
		mPagePool.Free(std::move(page), inSyncPoint);
}

void TempBufferAllocator::Initialize(TempBufferManager* inManager)
{
	mManager = inManager;
}

TempBuffer TempBufferAllocator::Allocate(uint64_t inSize, uint32_t inAlignment)
{
	uint64_t buffer_size = Math::AlignUp<uint64_t>(inSize, inAlignment);
	TempBuffer buffer;
	buffer.Size = inSize;

	if (buffer_size > mManager->GetPageSize())
	{
		// TODO: Handle allocations that are bigger than a single page
		__debugbreak();
	}
	else
	{
		mCurrentPageOffset = Math::AlignUp<uint64_t>(mCurrentPageOffset, inAlignment);

		if (mCurrentPage == nullptr || mCurrentPageOffset + buffer_size > mCurrentPage->GetSize())
		{
			mCurrentPage = mManager->AllocatePage();
			mCurrentPageOffset = 0;
			mUsedPages.push_back(mCurrentPage);
		}

		buffer.BackingResource = mCurrentPage;
		buffer.MappedMemory = mCurrentPage->GetMappedData() + mCurrentPageOffset;
		buffer.GPUAddress = mCurrentPage->GetGPUAddress() + mCurrentPageOffset;
		buffer.Offset = mCurrentPageOffset;

		mCurrentPageOffset += buffer_size;
	}

	return buffer;
}

void TempBufferAllocator::Free(const SyncPoint& inSyncPoint)
{
	mManager->FreePages(mUsedPages, inSyncPoint);
	mUsedPages.clear();

	mCurrentPage = nullptr;
	mCurrentPageOffset = 0;
}
