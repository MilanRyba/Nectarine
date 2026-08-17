#pragma once
#include <atomic>

template<class T>
class RefTarget
{
public:
	inline					RefTarget() = default;
	inline					RefTarget(const RefTarget& inRHS) { /* Don't copy ref count */ }

	uint32_t					GetRefCount() const { return mRefCount; }
	void					AddRef() { mRefCount.fetch_add(1, std::memory_order_relaxed); }
	void					Release()
	{
		uint32_t prev_count = mRefCount.fetch_sub(1, std::memory_order_relaxed);
		NCR_ASSERT(prev_count >= 1);
		if (prev_count == 1)
			delete static_cast<T*>(this);
	}

	template<class U>
	friend class Ref;

private:
	std::atomic<uint32_t>		mRefCount = 0;
};

template<class T>
class Ref
{
public:
	inline					Ref() : mPtr(nullptr) {}
	inline					Ref(T* inRHS) : mPtr(inRHS) { AddRef(); }
	inline					Ref(const Ref<T>& inRHS) : mPtr(inRHS.mPtr) { AddRef(); }
	inline					Ref(Ref<T>&& inRHS) noexcept : mPtr(inRHS.mPtr) { inRHS.mPtr = nullptr; }

	inline					~Ref() { Release(); }

	// Assignment operators
	inline Ref<T>& operator = (T* inRHS)
	{
		if (mPtr != inRHS)
		{
			Release();
			mPtr = inRHS;
			AddRef();
		}
		return *this;
	}

	inline Ref<T>& operator = (const Ref<T>& inRHS)
	{
		if (mPtr != inRHS.mPtr)
		{
			Release();
			mPtr = inRHS.mPtr;
			AddRef();
		}
		return *this;
	}

	inline Ref<T>& operator = (Ref<T>&& inRHS) noexcept
	{
		if (mPtr != inRHS.mPtr)
		{
			Release();
			mPtr = inRHS.mPtr;
			inRHS.mPtr = nullptr;
		}
		return *this;
	}

	// Casting operatos
	inline					operator T* () { return mPtr; }
	inline					operator T* const () const { return mPtr; }

	// For access like normal pointer
	inline T* const			operator -> () const { return mPtr; }
	inline T* operator -> () { return mPtr; }
	inline T& operator * () const { return *mPtr; }

	// Comparison
	inline bool				operator == (const T* inRHS) const { return mPtr == inRHS; }
	inline bool				operator == (const Ref<T>& inRHS) const { return mPtr == inRHS.mPtr; }
	inline bool				operator != (const T* inRHS) const { return mPtr != inRHS; }
	inline bool				operator != (const Ref<T>& inRHS) const { return mPtr != inRHS.mPtr; }

	operator bool() { return mPtr != nullptr; }
	operator bool() const { return mPtr != nullptr; }

	inline T* GetPtr() const { return mPtr; }

	inline void				Reset() { Release(); }

private:
	void					AddRef() const
	{
		if (mPtr != nullptr)
			mPtr->AddRef();
	}

	void					Release()
	{
		T* temp = mPtr;
		if (mPtr != nullptr)
		{
			mPtr = nullptr;
			temp->Release();
		}
	}

	T* mPtr;
};


// template<class T>
// class RefTarget
// {
// public:
// 	// Constructor
// 	inline RefTarget() = default;
// 	inline RefTarget(const RefTarget&) { /* Do not copy ref count */ }
// 	// TODO: IMPLEMENT
// 	inline ~RefTarget() {}
// 
// 	// Assignment operator
// 	inline RefTarget& operator = (const RefTarget&) { /* Do not copy ref count */ return *this; }
// 
// 	// TODO: IMPLEMENT
// 	// inline void SetEmbedded() const { mRefCount.fetch_add(cEmbedded, std::memory_order_relaxed) }
// 
// 	// Get current ref count of this object
// 	uint32_t GetRefCount() const { return mRefCount.load(std::memory_order_relaxed); }
// 
// 	// Add a reference to this object
// 	inline void AddRef() const
// 	{
// 		mRefCount.fetch_add(1, std::memory_order_relaxed);
// 	}
// 
// 	// Release a reference to this object
// 	inline void Release() const
// 	{
// 		uint32_t old_value = mRefCount.fetch_sub(1);
// 		if (old_value == 1)
// 			delete static_cast<T*>(this);
// 	}
// 
// protected:
// 	// static constexpr uint32_t cEmbedded = 0x0ebedded;
// 
// 	mutable std::atomic<uint32_t> mRefCount = 0; // Current reference count
// };
// 
// template<class T>
// class Ref
// {
// public:
// 	// Constructor
// 	inline Ref()                        : mPtr(nullptr) {}
// 	inline Ref(T* inRHS)                : mPtr(inRHS) { AddRef(); }
// 	inline Ref(const Ref<T>& inRHS)     : mPtr(inRHS.mPtr) { AddRef(); }
// 	inline Ref(Ref<T>&& inRHS) noexcept : mPtr(inRHS.mPtr) { inRHS.mPtr = nullptr; }
// 	inline ~Ref() { Release(); }
// 
// 	// Assignment operators
// 	inline Ref<T>& operator = (T* inRHS)
// 	{
// 		if (mPtr != inRHS)
// 		{
// 			Release();
// 			mPtr = inRHS;
// 			AddRef();
// 		}
// 		return *this;
// 	}
// 
// 	inline Ref<T>& operator = (const Ref<T>& inRHS)
// 	{
// 		if (mPtr != inRHS.mPtr)
// 		{
// 			Release();
// 			mPtr = inRHS.mPtr;
// 			AddRef();
// 		}
// 		return *this;
// 	}
// 
// 	inline Ref<T>& operator = (Ref<T>&& inRHS) noexcept
// 	{
// 		if (mPtr != inRHS.mPtr)
// 		{
// 			Release();
// 			mPtr = inRHS.mPtr;
// 			inRHS.mPtr = nullptr;
// 		}
// 		return *this;
// 	}
// 
// 	// Casting operator
// 	inline operator T* () const { return mPtr; }
// 
// 	// Access like a normal pointer
// 	inline T* operator -> () const { return mPtr; }
// 	inline T& operator * () const { return *mPtr; }
// 
// 	// Comparison
// 	inline bool operator == (const T* inRHS) const { return mPtr == inRHS; }
// 	inline bool operator == (const Ref<T>& inRHS) const { return mPtr == inRHS.mPtr; }
// 	inline bool operator != (const T* inRHS) const { return mPtr != inRHS; }
// 	inline bool operator != (const Ref<T>& inRHS) const { return mPtr != inRHS.mPtr; }
// 
// 	inline T* GetPtr() const { return mPtr; }
// 
// private:
// 	inline void AddRef()
// 	{
// 		if (mPtr != nullptr)
// 			mPtr->AddRef();
// 	}
// 
// 	inline void Release()
// 	{
// 		if (mPtr != nullptr)
// 			mPtr->Release();
// 	}
// 
// 	T* mPtr; // Pointer to object that we are reference counting
// };
