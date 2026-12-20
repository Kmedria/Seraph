	#pragma once
	#include <chrono>

	#include <string>

	// Based on the timer from -The Cherno-
	class Timer {
	public:
		Timer() {
			startTime = std::chrono::high_resolution_clock::now();
			message = "";
		}

		template<typename... Args>
		Timer(std::string_view format, Args&&... args) {
			startTime = std::chrono::high_resolution_clock::now();
			message = std::vformat(format, std::make_format_args(args...));
		}

		~Timer() {
			stop();
		}

		void stop() {
			auto endTime = std::chrono::high_resolution_clock::now();

			std::chrono::duration<float, std::milli> duration = endTime - startTime;

			logMessage(logLevelInfo, "Timer: [{}] has taken {:.3f}ms to complete the task.", message,  duration.count());
		}

	private:
	
		std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
		std::string message;
	};