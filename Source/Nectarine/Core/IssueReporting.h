#pragma once

#if defined(_DEBUG) && !defined(ENABLE_ASSERTS)
	#define ENABLE_ASSERTS
#endif

#ifdef ENABLE_ASSERTS
	inline bool AssertFailed(const char* inExpression, const char* inMessage, const char* inFile, uint32_t inLine)
	{
		// Trace("%s (%d): Assert Failed: %s", inFile, inLine, inMessage != nullptr ? inMessage : inExpression);
		return true;
	}
	
	inline bool AssertFailedParamHelper(const char* inExpression, const char* inFile, uint32_t inLine)
	{
		return AssertFailed(inExpression, nullptr, inFile, inLine);
	}
	
	inline bool AssertFailedParamHelper(const char* inExpression, const char* inFile, uint32_t inLine, const char* inMessage)
	{
		return AssertFailed(inExpression, inMessage, inFile, inLine);
	}

	#define ASSERT(inExpression, ...) \
		do \
		{ \
			if (!(inExpression) && AssertFailedParamHelper(#inExpression, __FILE__, __LINE__, ##__VA_ARGS__)) \
			{ \
				__debugbreak(); \
			} \
		} while(false)

	#define VERIFY(inExpression, inValidation) \
		do \
		{ \
			if (!((inExpression) inValidation)) \
			{ \
				__debugbreak(); \
			} \
		} while(false)

#define gVerify(expression, validation, ...)													\
	do																							\
	{																							\
		if(!((expression) validation))															\
		{																						\
			__debugbreak();																		\
		}																						\
	} while(0)
#else
	#define ASSERT(inExpression, ...) ((void)0)
	#define VERIFY(inExpression, inValidation) (inExpression)
#endif

#define UNREACHABLE_POINT ASSERT(false, "Should not have reached this point!")

