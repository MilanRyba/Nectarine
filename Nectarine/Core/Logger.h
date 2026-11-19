#pragma once
#include <string_view>

class Logger
{
public:
	enum class ELevel
	{
		Disabled,
		Fatal,
		Error,
		Warning,
		Info,
		NumLevels
	};

	enum class EOutputFlags
	{
		None,
		Console = 1 << 0,
		File = 1 << 1,
		DebugWindow = 1 << 2
	};
	
	static void CloseLogFileOutput();

	static void Log(ELevel inLevel, const std::string_view inMessage)
	{
		if (!Logger::ShouldLog(inLevel))
			return;

		LogInternal(inLevel, inMessage);
	}

	template<typename... Args>
	static void Log(ELevel inLevel, std::format_string<Args...> inFMT, Args&&... inArgs)
	{
		if (!Logger::ShouldLog(inLevel))
			return;

		LogInternal(inLevel, std::format(inFMT, std::forward<Args>(inArgs)...));
	}

private:
	static void LogInternal(ELevel inLevel, const std::string_view inMessage);
	static bool ShouldLog(ELevel inLevel);
};
DECLARE_ENUM_CLASS_OPERATORS(Logger::EOutputFlags)

#ifndef NCR_RETAIL
	#define NCR_INFO(msg, ...)    Logger::Log(Logger::ELevel::Info, msg, __VA_ARGS__)
	#define NCR_WARNING(msg, ...) Logger::Log(Logger::ELevel::Warning, msg, __VA_ARGS__)
	#define NCR_ERROR(msg, ...)   Logger::Log(Logger::ELevel::Error, msg, __VA_ARGS__)
	#define NCR_FATAL(msg, ...)   Logger::Log(Logger::ELevel::Fatal, msg, __VA_ARGS__)
#else
	#define NCR_INFO(msg, ...)
	#define NCR_WARNING(msg, ...)
	#define NCR_ERROR(msg, ...)
	#define NCR_FATAL(msg, ...)
#endif