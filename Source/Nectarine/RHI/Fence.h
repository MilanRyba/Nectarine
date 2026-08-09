#pragma once

class CommandQueue;

class Fence : public RefTarget<Fence>
{
public:
	Fence(ID3D12Device* inDevice, const char* inName, uint64_t inFenceValue = 0);
	~Fence();

	// Signal the fence on the GPU and return the signaled fence value
	uint64_t Signal(CommandQueue* inQueue);

	// Stall CPU until fence value is signaled on the GPU
	void CPUWait(uint64_t inFenceValue);

	// Stall CPU until the last singaled fence value is signaled on the GPU
	void CPUWait();

	// Check if inFenceValue was completed
	bool IsComplete(uint64_t inFenceValue);

	uint64_t GetNextFenceValue() const { return mNextFenceValue; }
	uint64_t GetLastSignaledFenceValue() const { return mLastSignaledFenceValue; }

	ID3D12Fence* GetFence() const { return mFence.Get(); }

private:
	ComPtr<ID3D12Fence> mFence;
	std::mutex mEventMutex;
	uint64_t mNextFenceValue; // Fence value that will be signaled next
	uint64_t mLastSignaledFenceValue;
	uint64_t mLastCompletedFenceValue;
	HANDLE mFenceEventHandle;
};

class SyncPoint
{
public:
	SyncPoint() = default;
	SyncPoint(Fence* inFence, uint64_t inFenceValue)
		: mFence(inFence), mFenceValue(inFenceValue)
	{}

	void Wait() const;
	bool IsComplete() const;

	Fence* GetFence() const { return mFence; }
	uint64_t GetFenceValue() const { return mFenceValue; }

	bool IsValid() const { return mFence != nullptr; }
	operator bool() const { return IsValid(); }

private:
	Fence* mFence = nullptr;
	uint64_t mFenceValue = 0;
};

template<typename TObject>
class FencedPool
{
public:
	FencedPool() = default;
	FencedPool(const FencedPool&) = delete;
	FencedPool& operator = (const FencedPool&) = delete;

	template<typename TCreateFn>
	TObject Allocate(TCreateFn&& inCreateFn)
	{
		std::lock_guard<std::mutex> lock(mMutex);

		if (mObjectPool.empty() || mObjectPool.front().Sync.IsComplete() == false)
		{
			return inCreateFn();
		}

		TObject object = std::move(mObjectPool.front().Object);
		mObjectPool.pop();
		return object;
	}

	void Free(TObject&& inObject, const SyncPoint& inSyncPoint)
	{
		std::lock_guard<std::mutex> lock(mMutex);
		mObjectPool.push({ std::move(inObject), inSyncPoint });
	}

private:
	struct FencedObject
	{
		TObject Object;
		SyncPoint Sync;
	};

	std::queue<FencedObject> mObjectPool;
	std::mutex mMutex; // Used for locking the object pool
};