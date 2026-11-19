#include "Pch.h"
#include "UploadRingBuffer.h"
#include "Device.h"
#include "Buffer.h"
#include "CommandQueue.h"

// TODO:
// Multithreading. Add mutex.
// Resize the buffer if we want to make mega allocation.
// What to do when we can't find suitable space for an allocation.

UploadRingBuffer::UploadRingBuffer(Device* inDevice, uint64_t inBufferSize)
	: mDevice(inDevice), mBufferSize(inBufferSize), mUploadQueue(mDevice->GetUploadQueue()), mBufferStart(0), mBufferEnd(0)
{
	BufferSettings settings = {
		.Size = inBufferSize,
		.Flags = EBufferFlags::Upload
	};
	mBuffer = mDevice->CreateBuffer(settings, "Upload Ring Buffer");
}

UploadRingBuffer::~UploadRingBuffer()
{
	WaitForAllUploads();
}

RingBufferAllocation UploadRingBuffer::Allocate(uint64_t inSize)
{
	NCR_ASSERT(inSize > 0);

	while (!mRetiredAllocations.empty())
	{
		const RetiredAllocation& retired = mRetiredAllocations.front();
		if (!retired.Sync.IsComplete())
			break;

		// Update the ring buffer end point
		mBufferEnd = retired.Offset + retired.Size;

		mRetiredAllocations.pop();
	}

	if (inSize > mBufferSize)
	{
		NCR_UNREACHABLE_POINT;
		// TODO: Handle allocations bigger than the entire ring buffer
		// I would like to try to resize
	}

	uint64_t offset = uint64_t(-1);

	// mBufferStart is in front of mBufferEnd and...
	if (mBufferStart >= mBufferEnd)
	{
		// ... there is enough room for this allocation before running into the buffer 'border'
		if (mBufferStart + inSize <= mBufferSize)
		{
			offset = mBufferStart;
			mBufferStart += inSize;
		}
		// ... the allocation would overflow. Instead check if there is room at the buffer start
		else if (inSize <= mBufferEnd)
		{
			// Reserve buffer space right at start
			offset = 0;
			mBufferStart = inSize;
		}
	}
	// mBufferStart is behind mBufferEnd, but there is still enough room for this allocation before running into mBufferEnd
	else if (mBufferStart + inSize <= mBufferEnd)
	{
		offset = mBufferStart;
		mBufferStart += inSize;
	}

	NCR_ASSERT_MSG(offset != uint64_t(-1), "Could not allocate space in the UploadRingBuffer. For now this means stopping the program :(.");

	RingBufferAllocation allocation;
	allocation.Context = mDevice->AllocateCommandContext(D3D12_COMMAND_LIST_TYPE_COPY);
	allocation.Resource = mBuffer;
	allocation.MappedMemory = mBuffer->GetMappedData() + offset;
	allocation.ResourceOffset = offset;
	allocation.Size = inSize;
	return allocation;
}

void UploadRingBuffer::SubmitUpload(RingBufferAllocation& inAllocation)
{
	RetiredAllocation retired;
	retired.Offset = inAllocation.ResourceOffset;
	retired.Size = inAllocation.Size;
	retired.Sync = mUploadQueue->ExecuteCommandList(inAllocation.Context);
	mRetiredAllocations.push(retired);

	mLastSyncPoint = retired.Sync;

	inAllocation.Context = nullptr;
	inAllocation.Resource = nullptr;
	inAllocation.MappedMemory = nullptr;
}

void UploadRingBuffer::WaitForAllUploads()
{
	if (mLastSyncPoint.IsValid())
		mLastSyncPoint.Wait();
}
