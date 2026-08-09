#pragma once
#include <codecvt>

std::string StringFormat(const char* inFMT, ...);

// Convert type to string
// template<typename T>
// std::string ConvertToString(const T& inValue)
// {
//     std::ostringstream oss;
//     oss << inValue;
//     return oss.str();
// }

template<typename TCharSource, typename TCharDest>
inline size_t ConvertString(const TCharSource* inSource, TCharDest* inDestination, size_t inDestinationSize);

template<>
inline size_t ConvertString(const char* inSource, wchar_t* inDestination, size_t inDestinationSize)
{
	size_t converted = 0;
	mbstowcs_s(&converted, inDestination, inDestinationSize, inSource, inDestinationSize);
	return converted;
}

template<>
inline size_t ConvertString(const wchar_t* inSource, char* inDestination, size_t inDestinationSize)
{
	size_t converted = 0;
	wcstombs_s(&converted, inDestination, inDestinationSize, inSource, inDestinationSize);
	return converted;
}

template<typename TCharSource, typename TCharDest>
class StringConverter
{
public:
	StringConverter(const TCharSource* inSource)
	{
		ConvertString<TCharSource, TCharDest>(inSource, mString, 128);
	}

	const TCharDest* Get() const { return mString; }

private:
	TCharDest mString[128];
};

#define TO_WSTRING(string) StringConverter<char, wchar_t>(string).Get()
#define TO_STRING(wstring) StringConverter<wchar_t, char>(wstring).Get()
