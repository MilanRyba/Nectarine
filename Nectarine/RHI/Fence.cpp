#include "Pch.h"
#include "Fence.h"
#include "CommandQueue.h"

Fence::Fence(ID3D12Device* inDevice, const char* inName, uint64_t inInitialValue)
	: mNextFenceValue(inInitialValue + 1), mLastSignaledFenceValue(0), mLastCompletedFenceValue(inInitialValue)
{
	NCR_VERIFY_HR(inDevice->CreateFence(mLastCompletedFenceValue, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&mFence)));
	NCR_VERIFY_HR(mFence->SetName(TO_WSTRING(inName)));

	mFenceEventHandle = CreateEventEx(nullptr, nullptr, false, EVENT_ALL_ACCESS);
	NCR_ASSERT(mFenceEventHandle != INVALID_HANDLE_VALUE);
}

Fence::~Fence()
{
	CloseHandle(mFenceEventHandle);
}

uint64_t Fence::Signal(CommandQueue* inQueue)
{
	// I worry that this function is not thread safe.
	// So either deal with this once we start dealing with multiple threads or
	// just don't call this function from multiple threads.
	inQueue->GetQueue()->Signal(mFence.Get(), mNextFenceValue);
	mLastSignaledFenceValue = mNextFenceValue;
	mNextFenceValue++;

	return mLastSignaledFenceValue;
}

void Fence::CPUWait(uint64_t inFenceValue)
{
	// Early out if the fence value was already reached
	if (IsComplete(inFenceValue))
		return;

	std::lock_guard<std::mutex> lock(mEventMutex);

	NCR_VERIFY_HR(mFence->SetEventOnCompletion(inFenceValue, mFenceEventHandle));
	WaitForSingleObjectEx(mFenceEventHandle, INFINITE, false);

	mLastCompletedFenceValue = mFence->GetCompletedValue();
}

void Fence::CPUWait()
{
	CPUWait(mLastSignaledFenceValue);
}

bool Fence::IsComplete(uint64_t inFenceValue)
{
	if (inFenceValue <= mLastCompletedFenceValue)
		return true;

	mLastCompletedFenceValue = Math::Max(mLastCompletedFenceValue, mFence->GetCompletedValue());
	return inFenceValue <= mLastCompletedFenceValue;
}

void SyncPoint::Wait() const
{
	mFence->CPUWait(mFenceValue);
}

bool SyncPoint::IsComplete() const
{
	return mFence && mFence->IsComplete(mFenceValue);
}
