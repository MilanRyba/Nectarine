#include "Pch.h"
#include "Span.h"

/*
Span::Span()
	: mValue(nullptr), mCount(0)
{
}

template<size_t N>
Span::Span(const std::array<std::remove_cv_t<T>, N>& inArray)
	: mValue(inArray.data()), mCount((uint32_t)inArray.size())
{
}

Span::Span(const std::vector<std::remove_cv_t<T>>& inArray)
	: mValue(inArray.data()), mCount((uint32_t)inArray.size())
{
}

Span::Span(const std::initializer_list<std::remove_cv_t<T>>& inList)
	: mValue(inList.begin()), mCount((uint32_t)inList.size())
{
}

Span::Span(const T* inValue, uint32_t inCount)
	: mValue(inValue), mCount(inCount)
{
}

Span::Span(const T& inValue)
	: mValue(inValue), mCount(1)
{
}

Span Span::Subspan(uint32_t inFrom, uint32_t inCount = 0xffffffff) const
{
	uint32_t count = inCount == 0xffffffff ? mCount - inFrom : inCount;
	NCR_ASSERT(inFrom <= mCount);
	NCR_ASSERT(inFrom + count <= mCount);
	return Span(mValue + inFrom, count);
}

std::vector<T> Span::ToVector() const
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
*/