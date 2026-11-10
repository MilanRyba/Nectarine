#pragma once

#include "Fence.h"

class Device;
class Buffer;
class CommandContext;
class CommandQueue;

struct RingBufferAllocation
{
	CommandContext* Context = nullptr; // Upload context for recording copy commands
	Ref<Buffer> Resource;              // GPU resource on the upload heap
	void* MappedMemory = nullptr;        // CPU address of the upload resource
	uint64_t ResourceOffset = 0;       // Offset in the upload resource
	uint64_t Size = 0;
};

class UploadRingBuffer : public RefTarget<UploadRingBuffer>
{
public:
	UploadRingBuffer(Device* inDevice, uint64_t inBufferSize);
	~UploadRingBuffer();

	// Allocates space in the ring buffer and returns an object for uploading resources
	RingBufferAllocation Allocate(uint64_t inSize);

	void SubmitUpload(RingBufferAllocation& inAllocation);

	void WaitForAllUploads();

private:
	struct RetiredAllocation
	{
		uint64_t Offset;
		uint64_t Size;
		SyncPoint Sync;
	};
	std::queue<RetiredAllocation> mRetiredAllocations;

	Device* mDevice;
	uint64_t mBufferSize;
	CommandQueue* mUploadQueue;
	SyncPoint mLastSyncPoint;

	Ref<Buffer> mBuffer;
	uint64_t mBufferStart;
	uint64_t mBufferEnd;
};