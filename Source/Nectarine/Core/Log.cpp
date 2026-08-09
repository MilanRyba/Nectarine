#include "Pch.h"

#include "Log.h"

void FatalErrorIfFailed(HRESULT inHResult)
{
	if (FAILED(inHResult))
	{
		std::string message = std::system_category().message(inHResult);
		// FatalError("DirectX error returned: %s (%s)", ConvertToString(inHResult).c_str(), message.c_str());
		__debugbreak();
	}
}

void FatalError [[noreturn]] (const char* inFMT, ...)
{
	// Format the message
	va_list list;
	va_start(list, inFMT);
	char buffer[1024];
	vsnprintf(buffer, sizeof(buffer), inFMT, list);
	va_end(list);

	NCR_FATAL("Fatal Error {}", buffer);

	MessageBoxA(nullptr, buffer, "Fatal Error", MB_OK | MB_ICONERROR);

	exit(1);
}