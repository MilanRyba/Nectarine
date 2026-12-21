#pragma once
#include "Nectarine/Core/Reference.h"
#include "Fence.h"

class SyncPoint;
class Fence;
class CommandContext;

class CommandQueue : public RefTarget<CommandQueue>
{
public:
	CommandQueue(ID3D12Device* inDevice, D3D12_COMMAND_LIST_TYPE inQueueType);

	/// Execute one command list. The command list should be already closed.
	/// Returns the singaled fence value.
	SyncPoint ExecuteCommandList(CommandContext* inContext);

	// A GPU-side wait is where the GPU waits until the specified fence reaches or exceeds the specified value.
	// https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12commandqueue-wait

	/// Insert a GPU-side wait using the fence and fence value inside of a sync point
	void InsertWait(const SyncPoint& inSyncPoint);

	/// Insert a GPU-side wait using the inQueue's latest sync point.
	/// (Make this queue wait for another queue)
	void InsertWait(CommandQueue* inQueue);

	/// Block on the CPU-side until all the work submitted on this queue is done
	void WaitForIdle();

	ID3D12CommandQueue* GetQueue() const { return mQueue.Get(); }
	D3D12_COMMAND_LIST_TYPE GetType() const { return mType; }

private:
	ComPtr<ID3D12CommandQueue> mQueue;
	D3D12_COMMAND_LIST_TYPE mType;

	Ref<Fence> mFence;
	SyncPoint mLatestSyncPoint;

	std::mutex mExecuteMutex;
};