#include "Pch.h"
#include "Logger.h"

static std::mutex sMutex;
static Logger::ELevel sVerbosity = Logger::ELevel::Info;
static Logger::EOutputFlags sOutputs = Logger::EOutputFlags::DebugWindow;

void Logger::CloseLogFileOutput()
{
}

inline const char* GetLogLevelString(Logger::ELevel inLevel)
{
	switch (inLevel)
	{
	case Logger::ELevel::Fatal:   return "[FATAL]";
	case Logger::ELevel::Error:   return "[Error]";
	case Logger::ELevel::Warning: return "(WARNING)";
	case Logger::ELevel::Info:    return "(Info)";
	default:
		NCR_UNREACHABLE_POINT;
		return nullptr;
	}
}

void Logger::Log(ELevel inLevel, const std::string_view inMessage)
{
	std::lock_guard<std::mutex> lock(sMutex);
	if (inLevel <= sVerbosity)
	{
		std::string msg = std::format("{} {}\n", GetLogLevelString(inLevel), inMessage);

		if (EnumHasAllFlags(sOutputs, Logger::EOutputFlags::DebugWindow))
		{
			OutputDebugStringA(msg.c_str());
		}
	}
}
