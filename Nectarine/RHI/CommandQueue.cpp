#include "Pch.h"
#include "CommandQueue.h"
#include "Fence.h"
#include "Context.h"

#include "DX12Helper.h"

#include "Nectarine/Core/Logger.h"
#include <span>

CommandQueue::CommandQueue(ID3D12Device* inDevice, D3D12_COMMAND_LIST_TYPE inType)
	: mType(inType)
{
	D3D12_COMMAND_QUEUE_DESC queue_desc = {};
	queue_desc.Type = mType;
	queue_desc.NodeMask = 0;
	queue_desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	queue_desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	NCR_VERIFY_HR(inDevice->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&mQueue)));

	std::string queue_name = std::format("Command Queue {}", DX12::CommandListTypeToString(mType));
	NCR_VERIFY_HR(mQueue->SetName(TO_WSTRING(queue_name.c_str())));

	queue_name = std::format("Fence {}", queue_name);
	mFence = new Fence(inDevice, queue_name.c_str());
}

SyncPoint CommandQueue::ExecuteCommandList(CommandContext* inContext)
{
	// This lock is for updating the sync point
	std::lock_guard<std::mutex> lock(mExecuteMutex);

	ID3D12GraphicsCommandListX* cmd_list = inContext->GetCommandList();
	NCR_VERIFY_HR(cmd_list->Close());

	mQueue->ExecuteCommandLists(1, (ID3D12CommandList**)&cmd_list);

	uint64_t fence_value = mFence->Signal(this);
	mLatestSyncPoint = SyncPoint(mFence, fence_value);

	inContext->Free(mLatestSyncPoint);

	return mLatestSyncPoint;
}

void CommandQueue::InsertWait(const SyncPoint& inSyncPoint)
{
	if (inSyncPoint.IsValid())
	{
		mQueue->Wait(inSyncPoint.GetFence()->GetFence(), inSyncPoint.GetFenceValue());
	}
}

void CommandQueue::InsertWait(CommandQueue* inQueue)
{
	InsertWait(inQueue->mLatestSyncPoint);
}

void CommandQueue::WaitForIdle()
{
	uint64_t fence_value = mFence->Signal(this);
	mFence->CPUWait(fence_value);
}
