#pragma once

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

	static void Log(ELevel inLevel, const std::string_view inMessage);

private:

};
DECLARE_ENUM_CLASS_OPERATORS(Logger::EOutputFlags)

inline void LogInfo(const std::string_view inMessage)
{
	Logger::Log(Logger::ELevel::Info, inMessage);
}

template<typename... Args>
inline void LogInfo(std::format_string<Args...> inFMT, Args&&... inArgs)
{
	Logger::Log(Logger::ELevel::Info, std::format(inFMT, std::forward<Args>(inArgs)...));
}

inline void LogWarning(const std::string_view inMessage)
{
	Logger::Log(Logger::ELevel::Warning, inMessage);
}

template<typename... Args>
inline void LogWarning(std::format_string<Args...> inFMT, Args&&... inArgs)
{
	Logger::Log(Logger::ELevel::Warning, std::format(inFMT, std::forward<Args>(inArgs)...));
}

inline void LogError(const std::string_view inMessage)
{
	Logger::Log(Logger::ELevel::Error, inMessage);
}

template<typename... Args>
inline void LogError(std::format_string<Args...> inFMT, Args&&... inArgs)
{
	Logger::Log(Logger::ELevel::Error, std::format(inFMT, std::forward<Args>(inArgs)...));
}

inline void LogFatal(const std::string_view inMessage)
{
	Logger::Log(Logger::ELevel::Fatal, inMessage);
}

template<typename... Args>
inline void LogFatal(std::format_string<Args...> inFMT, Args&&... inArgs)
{
	Logger::Log(Logger::ELevel::Fatal, std::format(inFMT, std::forward<Args>(inArgs)...));
}

#ifdef NCR_DEBUG
	#define NCR_INFO(msg, ...) LogInfo(msg, __VA_ARGS__)
	#define NCR_WARNING(msg, ...) LogWarning(msg, __VA_ARGS__)
	#define NCR_ERROR(msg, ...) LogError(msg, __VA_ARGS__)
	#define NCR_FATAL(msg, ...) LogFatal(msg, __VA_ARGS__)
#else
	#define NCR_INFO(msg, ...)
	#define NCR_WARNING(msg, ...)
	#define NCR_ERROR(msg, ...)
	#define NCR_FATAL(msg, ...)
#endif