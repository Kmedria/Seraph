#pragma once
#include <iostream>
#include <format>

enum LogLevel {
	logLevelNone,		// There is no logging enabled.
	logLevelCritical,	// This level is reserved for error messages regarding running of the program in its most basic state.
	logLevelError,		// This level is reserved for error messages ragarding running extra features that are not vital to the program.
	logLevelWarning,	// This level is reserved for messages that do not directly cause errors but may result in undefined behaviour.
	logLevelDebug,		// This level is reserved for messages to track the state of the program.
	logLevelInfo,		// This level provides info on the program as it runs. This info is supposed to be verbose and should only be used if the other logLevels do not suffice.
	logLevelAll			// Everything is printed to the console.
};

static const char* logLevelPaddedNames[logLevelAll + 1] = { 
	"[  None  ]",
	"[Critical]",
	"[ Error  ]",
	"[Warning ]",
	"[ Debug  ]",
	"[  Info  ]",
	"[  All   ]" };

static LogLevel programLogLevel = LogLevel::logLevelInfo;

static void setLogOutputColour(int textColour) { std::cout << "\033[" << textColour << "m"; }

static void setOutColor(LogLevel somelevel) {
	switch (somelevel)
	{
	case logLevelCritical:
		setLogOutputColour(31);
		break;
	case logLevelError:
		setLogOutputColour(91);
		break;
	case logLevelWarning:
		setLogOutputColour(33);
		break;
	case logLevelDebug:
		setLogOutputColour(35);
		break;
	default:
		setLogOutputColour(37);
		break;
	}
}

template<typename... Args>
void logToConsole(LogLevel level, const char* funcSource, std::string_view format, Args&&... args) {
	if (level <= programLogLevel) {
		setOutColor(level);
		std::string message = std::vformat(format, std::make_format_args(args...));
		std::cout << "[Logger]"  << logLevelPaddedNames[level] << "[" << funcSource << "] " << message << "\033[0m\n";
	}
}

#define logMessage(level, format, ...) logToConsole(level, __FUNCSIG__, format, ##__VA_ARGS__)
