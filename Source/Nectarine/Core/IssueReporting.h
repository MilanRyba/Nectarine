#pragma once

#include "Logger.h"

#if defined(NCR_DEBUG) && !defined(ENABLE_ASSERTS)
	#define NCR_ENABLE_ASSERTS
#endif

#ifdef NCR_ENABLE_ASSERTS
	inline void AssertFailed(const char* inExpression, const char* inMessage, const char* inFile, uint32_t inLine)
	{
		NCR_ERROR("{}, ({}): Assert Failed: {}", inFile, inLine, inMessage != nullptr ? inMessage : inExpression);
	}
	
	inline void AssertFailedParamHelper(const char* inExpression, const char* inFile, uint32_t inLine)
	{
		return AssertFailed(inExpression, nullptr, inFile, inLine);
	}
	
	inline void AssertFailedParamHelper(const char* inExpression, const char* inFile, uint32_t inLine, const char* inMessage)
	{
		AssertFailed(inExpression, inMessage, inFile, inLine);
	}

	#define NCR_ASSERT(inExpression, ...) \
		do \
		{ \
			if (!(inExpression)) \
			{ \
				AssertFailedParamHelper(#inExpression, __FILE__, __LINE__, ##__VA_ARGS__); \
				__debugbreak(); \
			} \
		} while(false)

	inline std::string GetWin32ErrorString(DWORD inErrorCode)
	{
		char error_string[MAX_PATH];
		FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, 0, inErrorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), error_string, MAX_PATH, NULL);
		std::string message = "Win32 Error: ";
		message += error_string;
		return message;
	}

	#define NCR_WIN32(inExpression, ...) \
		do \
		{\
			BOOL res = inExpression; \
			NCR_ASSERT(res != 0, GetWin32ErrorString(GetLastError()).c_str()); \
		} while (false)


	#define NCR_DX12(inDX12Function) \
		do \
		{ \
			HRESULT _hr = inDX12Function; \
			if (FAILED(_hr)) \
			{ \
				std::string message = std::system_category().message(_hr); \
				AssertFailedParamHelper(nullptr, __FILE__, __LINE__, message.c_str()); \
				__debugbreak(); \
			} \
		} while (false)
#else
	#define NCR_ASSERT(inExpression, ...) ((void)0)
	#define NCR_WIN32(inExpression, ...) (inExpression)
	#define NCR_DX12(inDX12Function) (inDX12Function)
#endif

#define NCR_UNREACHABLE_POINT NCR_ASSERT(false, "Should not have reached this point!")

