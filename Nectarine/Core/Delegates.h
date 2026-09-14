#pragma once
#include <memory>
#include <vector>

template<bool IsConst, typename Object, typename RetVal, typename... Args>
struct MemberFunction;

template<typename Object, typename RetVal, typename... Args>
struct MemberFunction<false, Object, RetVal, Args...>
{
	using Type = RetVal(Object::*)(Args...);
};

template<typename Object, typename RetVal, typename... Args>
struct MemberFunction<true, Object, RetVal, Args...>
{
	using Type = RetVal(Object::*)(Args...) const;
};

class DelegateHandle
{
public:
	DelegateHandle()
		: mID(GetNewID())
	{
	}

	bool IsValid() const { return mID != sInvalidID; }

	void Reset() { mID = sInvalidID; }

	operator bool() const { return IsValid(); }

	constexpr static const uint32_t sInvalidID = 0xffffffff;

private:
	uint32_t mID;
	static uint32_t sIDCounter;

	static uint32_t GetNewID()
	{
		uint32_t id = DelegateHandle::sIDCounter++;
		if (DelegateHandle::sIDCounter == sInvalidID)
			DelegateHandle::sIDCounter = 0;

		return id;
	}

};

template<size_t MaxStackSize>
class DelegateAllocator
{
public:
	DelegateAllocator() : mSize(0) {}

	void* Allocate(size_t inSize)
	{
		if (mSize == inSize)
			return (void*)mBuffer;

		Free();
		mSize = inSize;

		if (inSize > MaxStackSize)
		{
			mPtr = malloc(inSize);
			return mPtr;
		}

		return (void*)mBuffer;
	}

	void Free()
	{
		// If the current allocation is bigger than MaxStackSize, 
		// it was allocated on the heap
		if (mSize > MaxStackSize)
			free(mPtr);

		mSize = 0;
	}

	void* GetAllocation() const
	{
		if (HasAllocation())
			return HasHeapAllocation() ? mPtr : (void*)mBuffer;
		else
			return nullptr;
	}

	bool HasAllocation() const
	{
		return mSize > 0;
	}

	bool HasHeapAllocation() const
	{
		return mSize > MaxStackSize;
	}

private:
	union
	{
		uint8_t mBuffer[MaxStackSize];
		void* mPtr;
	};
	size_t mSize;
};

template<typename RetVal, typename... Args>
class IDelegate
{
public:
	virtual ~IDelegate() noexcept = default;
	virtual RetVal Execute(Args&&... inArgs) = 0;
};

template<typename RetVal, typename... Args>
class StaticDelegate : public IDelegate<RetVal, Args...>
{
public:
	using DelegateFunction = RetVal(*)(Args...);

	StaticDelegate(DelegateFunction inFunction)
		: mFunction(inFunction)
	{
	}

	virtual RetVal Execute(Args&&... inArgs) override
	{
		return mFunction(std::forward<Args>(inArgs)...);
	}

private:
	DelegateFunction mFunction;
};

template<bool IsConst, typename Object, typename RetVal, typename... Args>
class RawDelegate : public IDelegate<RetVal, Args...>
{
public:
	using DelegateFunction = typename MemberFunction<IsConst, Object, RetVal, Args...>::Type;

	RawDelegate(Object* inObject, DelegateFunction inFunction)
		: mObject(inObject), mFunction(inFunction)
	{
	}

	virtual RetVal Execute(Args&&... inArgs) override
	{
		return (mObject->*mFunction)(std::forward<Args>(inArgs)...);
	}

private:
	Object* mObject;
	DelegateFunction mFunction;
};

template<bool IsConst, typename Object, typename RetVal, typename... Args>
class SPDelegate : public IDelegate<RetVal, Args...>
{
public:
	using DelegateFunction = typename MemberFunction<IsConst, Object, RetVal, Args...>::Type;

	SPDelegate(std::shared_ptr<Object> inObject, DelegateFunction inFunction)
		: mObject(inObject), mFunction(inFunction)
	{
	}

	virtual RetVal Execute(Args&&... inArgs) override
	{
		if (mObject.expired())
			return RetVal();
		else
		{
			std::shared_ptr<Object> shared = mObject.lock();
			return (shared.get()->*mFunction)(std::forward<Args>(inArgs)...);
		}
	}

private:
	std::weak_ptr<Object> mObject;
	DelegateFunction mFunction;
};

template<typename TLambda, typename RetVal, typename... Args>
class LambdaDelegate : public IDelegate<RetVal, Args...>
{
public:
	LambdaDelegate(TLambda&& inLambda)
		: mLambda(std::forward<TLambda>(inLambda))
	{
	}

	virtual RetVal Execute(Args&&... inArgs) override
	{
		return (RetVal)mLambda(std::forward<Args>(inArgs)...);
	}

private:
	TLambda mLambda;
};

template<typename RetVal, typename... Args>
class Delegate
{
public:
	template<typename Object>
	using ConstMemberFunction = typename MemberFunction<true, Object, RetVal, Args...>::Type;

	template<typename Object>
	using NonConstMemberFunction = typename MemberFunction<false, Object, RetVal, Args...>::Type;

	using DelegateType = IDelegate<RetVal, Args...>;

	static Delegate CreateStatic(RetVal(*inFunction)(Args...))
	{
		Delegate d;
		d.Bind<StaticDelegate<RetVal, Args...>>(inFunction);
		return d;
	}

	template<typename T>
	static Delegate CreateRaw(T* inObject, ConstMemberFunction<T> inFunction)
	{
		Delegate d;
		d.Bind<RawDelegate<true, T, RetVal, Args...>>(inObject, inFunction);
		return d;
	}

	template<typename T>
	static Delegate CreateRaw(T* inObject, NonConstMemberFunction<T> inFunction)
	{
		static_assert(!std::is_const<T>::value, "Cannot bind a non-const member function on a const object");
		Delegate d;
		d.Bind<RawDelegate<false, T, RetVal, Args...>>(inObject, inFunction);
		return d;
	}

	template<typename T>
	static Delegate CreateLambda(T&& inLambda)
	{
		Delegate d;
		d.Bind<LambdaDelegate<T, RetVal, Args...>>(std::forward<T>(inLambda));
		return d;
	}

	/// Binds a global function
	void BindStatic(RetVal(*inFunction)(Args...))
	{
		Bind<StaticDelegate<RetVal, Args...>>(inFunction);
	}

	/// Binds a const member function
	template<typename T>
	void BindRaw(T* inObject, ConstMemberFunction<T> inFunction)
	{
		Bind<RawDelegate<true, T, RetVal, Args...>>(inObject, inFunction);
	}

	/// Binds a member function
	template<typename T>
	void BindRaw(T* inObject, NonConstMemberFunction<T> inFunction)
	{
		static_assert(!std::is_const<T>::value, "Cannot bind a non-const member function on a const object");
		Bind<RawDelegate<false, T, RetVal, Args...>>(inObject, inFunction);
	}

	/// Binds a const member function on an object wrapped in shared ptr
	template<typename T>
	void BindSP(std::shared_ptr<T> inObject, ConstMemberFunction<T> inFunction)
	{
		Bind<SPDelegate<true, T, RetVal, Args...>>(inObject, inFunction);
	}

	/// Binds a member function on an object wrapped in shared ptr
	template<typename T>
	void BindSP(std::shared_ptr<T> inObject, NonConstMemberFunction<T> inFunction)
	{
		static_assert(!std::is_const<T>::value, "Cannot bind a non-const member function on a const object");
		Bind<SPDelegate<false, T, RetVal, Args...>>(inObject, inFunction);
	}

	template<typename T>
	void BindLambda(T&& inLambda)
	{
		Bind<LambdaDelegate<T, RetVal, Args...>>(std::forward<T>(inLambda));
	}

	void UnBind()
	{
		// Check if bound
		mAllocator.Free();
	}

	// TODO: Why is there by value paremeter??
	RetVal Execute(Args... inArgs)
	{
		return static_cast<DelegateType*>(mAllocator.GetAllocation())->Execute(std::forward<Args>(inArgs)...);
	}

private:
	template<typename TDelegate, typename... Args2>
	void Bind(Args2&&... inArgs)
	{
		// Release previously bound delegate

		void* allocation = mAllocator.Allocate(sizeof(TDelegate));
		new (allocation) TDelegate(std::forward<Args2>(inArgs)...);
	}

	DelegateAllocator<32> mAllocator;
};

template<typename... Args>
class MulticastDelegate
{
public:
	template<typename Object>
	using ConstMemberFunction = typename MemberFunction<true, Object, void, Args...>::Type;

	template<typename Object>
	using NonConstMemberFunction = typename MemberFunction<false, Object, void, Args...>::Type;

	using DelegateType = Delegate<void, Args...>;

	struct DelegatePair
	{
		DelegateHandle Handle;
		DelegateType D;

		DelegatePair(DelegateHandle inHandle, DelegateType inD) : Handle(inHandle), D(inD) {}
	};

	DelegateHandle AddStatic(void(*inFunction)(Args...))
	{
		return Add(DelegateType::CreateStatic(inFunction));
	}

	/// Binds a const member function
	template<typename T>
	DelegateHandle AddRaw(T* inObject, ConstMemberFunction<T> inFunction)
	{
		return Add(DelegateType::CreateRaw(inObject, inFunction));
	}

	/// Binds a member function
	template<typename T>
	DelegateHandle AddRaw(T* inObject, NonConstMemberFunction<T> inFunction)
	{
		return Add(DelegateType::CreateRaw(inObject, inFunction));
	}

	template<typename T>
	DelegateHandle AddLambda(T&& inLambda)
	{
		return Add(DelegateType::CreateLambda(std::forward<T>(inLambda)));
	}

	DelegateHandle Add(DelegateType&& inDelegate)
	{
		for (size_t i = 0; i < mDelegates.size(); i++)
		{
			if (mDelegates[i].Handle.IsValid() == false)
			{
				mDelegates[i] = DelegatePair(DelegateHandle(), std::move(inDelegate));
				return mDelegates[i].Handle;
			}
		}
		mDelegates.emplace_back(DelegateHandle(), std::move(inDelegate));
		return mDelegates.back().Handle;
	}

	void Broadcast(Args... inArgs)
	{
		// Locking...
		for (size_t i = 0; i < mDelegates.size(); i++)
		{
			if (mDelegates[i].Handle.IsValid())
			{
				mDelegates[i].D.Execute(inArgs...);
			}
		}
	}

private:
	std::vector<DelegatePair> mDelegates;
};
