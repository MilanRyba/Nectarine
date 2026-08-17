#include "Pch.h"
#include "StringTools.h"

std::string StringFormat(const char* inFMT, ...)
{
	char buffer[1024];

	// Format the string
	va_list list;
	va_start(list, inFMT);
	vsnprintf(buffer, sizeof(buffer), inFMT, list);
	va_end(list);

	return std::string(buffer);
}
