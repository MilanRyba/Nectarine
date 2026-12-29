#pragma once

template<typename T>
class Span
{
public:
	Span()
		: mValue(nullptr), mCount(0) {}

	template<size_t N>
	Span(const std::array<std::remove_cv_t<T>, N>& inArray)
		: mValue(inArray.data()), mCount((uint32_t)inArray.size()) {}

	Span(const std::vector<std::remove_cv_t<T>>& inArray)
		: mValue(inArray.data()), mCount((uint32_t)inArray.size()) {}

	Span(const std::initializer_list<std::remove_cv_t<T>>& inList)
		: mValue(inList.begin()), mCount((uint32_t)inList.size()) {}

	Span(const T* inValue, uint32_t inCount)
		: mValue(inValue), mCount(inCount) {}

	Span(const T& inValue)
		: mValue(inValue), mCount(1) {}

	Span Subspan(uint32_t inFrom, uint32_t inCount = 0xffffffff) const
	{
		uint32_t count = inCount == 0xffffffff ? mCount - inFrom : inCount;
		NCR_ASSERT(inFrom <= mCount);
		NCR_ASSERT(inFrom + count <= mCount);
		return Span(mValue + inFrom, count);
	}

	std::vector<T> ToVector() const
	{
		std::vector<T> array(GetCount());
		for (size_t i = 0; i < array.size(); i++)
			array[i] = mValue[i];
		return array;
	}

	const T& operator [] (uint32_t inIdx) const
	{
		NCR_ASSERT(inIdx < mCount);
		return mValue[inIdx];
	}

	const T* begin() const { return mValue; }
	const T* end() const { return mValue + mCount; }

	const T* GetData() const { return mValue; }
	uint32_t GetCount() const { return mCount; }

private:
	const T* mValue;
	uint32_t mCount;
};