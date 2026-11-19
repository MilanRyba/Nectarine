#pragma once

#include "Logger.h"

namespace Assert {

	inline void ReportFailure(const char* inType, const char* expr, const char* file, int line, const std::string_view message)
	{
		Logger::Log(Logger::ELevel::Error, "[{}]\nExpression: {}\nFile: {}\nLine: {}", inType, expr, file, line);

		if (!message.empty())
			Logger::Log(Logger::ELevel::Error, message);
	}

	inline void AssertParamHelper(const char* inType, const char* expr, const char* file, uint32_t line)
	{
		ReportFailure(inType, expr, file, line, "");
	}

	inline void AssertParamHelper(const char* inType, const char* expr, const char* file, uint32_t line, std::string_view msg)
	{
		ReportFailure(inType, expr, file, line, msg);
	}

	template<typename... Args>
	inline void AssertParamHelper(const char* inType, const char* expr, const char* file, uint32_t line,
		std::format_string<Args...> fmt, Args&&... args)
	{
		ReportFailure(inType, expr, file, line, std::format(fmt, std::forward<Args>(args)...));
	}


	inline std::string HrToString(HRESULT hr)
	{
		char* buffer = nullptr;

		const DWORD flags =
			FORMAT_MESSAGE_ALLOCATE_BUFFER |
			FORMAT_MESSAGE_FROM_SYSTEM |
			FORMAT_MESSAGE_IGNORE_INSERTS;

		const DWORD length = FormatMessageA(
				flags,
				nullptr,
				hr,
				MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
				reinterpret_cast<LPSTR>(&buffer),
				0,
				nullptr);

		if (length == 0)
			return "Unknown HRESULT";

		std::string result(buffer, length);

		LocalFree(buffer);

		while (!result.empty())
		{
			const char c = result.back();

			if (c == '\r' || c == '\n')
				result.pop_back();
			else
				break;
		}

		return result;
	}

	inline void ReportHrFailure(HRESULT hr, const char* expr, const char* file, uint32_t line)
	{
		Logger::Log(Logger::ELevel::Error, 
			"[HRESULT VERIFY]\nExpression: {}\nHRESULT: 0x{:08X}\nDescription: {}\nFile: {}\nLine: {}\n", 
			expr, static_cast<uint32_t>(hr), HrToString(hr), file, line);
	}

	inline HRESULT GetLastHr()
	{
		return HRESULT_FROM_WIN32(GetLastError());
	}

}

#if NCR_RETAIL
	#define NCR_ASSERT(inExpr) ((void)0)
	#define NCR_ASSERT_MSG(inExpr, ...) ((void)0)

	#define NCR_VERIFY(inExpr) ((void)(inExpr))
	#define NCR_VERIFY_MSG(inExpr, ...) ((void)(inExpr))

	#define NCR_VERIFY_HR(inExpr) ((void)inExpr)
	#define NCR_VERIFY_WIN32(inExpr) ((void)inExpr)
#else
	#define NCR_ASSERT(inExpr)                                                                 \
		    do                                                                                 \
			{                                                                                  \
				if (!(inExpr))                                                                 \
				{                                                                              \
					Assert::AssertParamHelper("ASSERT", #inExpr, __FILE__, __LINE__);          \
		            __debugbreak();                                                            \
		      }                                                                                \
		    } while (false)

	#define NCR_ASSERT_MSG(inExpr, ...)                                                        \
		    do                                                                                 \
			{                                                                                  \
				if (!(inExpr))                                                                 \
				{                                                                              \
					Assert::AssertParamHelper("ASSERT", #inExpr, __FILE__, __LINE__, ##__VA_ARGS__); \
		            __debugbreak();                                                            \
		      }                                                                                \
		    } while (false)

	#define NCR_VERIFY(inExpr)                                                                 \
	        do                                                                                 \
	        {                                                                                  \
	            if (!(inExpr))                                                                 \
	            {                                                                              \
	                Assert::AssertParamHelper("VERIFY", #inExpr, __FILE__, __LINE__);          \
	                __debugbreak();                                                            \
	            }                                                                              \
	        } while (false)

	#define NCR_VERIFY_MSG(inExpr, ...)                                                        \
		    do                                                                                 \
		    {                                                                                  \
				if (!(inExpr))                                                                 \
				{                                                                              \
					Assert::AssertParamHelper("VERIFY", #inExpr, __FILE__, __LINE__, ##__VA_ARGS__); \
					__debugbreak();                                                            \
				}                                                                              \
		    } while (false)

#define NCR_VERIFY_HR(inExpr) \
    do \
    { \
		HRESULT _hr = inExpr; \
        if (FAILED(_hr)) \
        { \
			Assert::ReportHrFailure(_hr, #inExpr, __FILE__, __LINE__); \
            __debugbreak(); \
        } \
    } while (false)

#define NCR_VERIFY_WIN32(inExpr) \
    do \
    { \
		BOOL _hr = inExpr; \
        if (_hr == 0) \
        { \
			Assert::ReportHrFailure(Assert::GetLastHr(), #inExpr, __FILE__, __LINE__); \
            __debugbreak(); \
        } \
    } while (false)

#endif

#define NCR_UNREACHABLE_POINT NCR_ASSERT_MSG(false, "Should not have reached this point!")
