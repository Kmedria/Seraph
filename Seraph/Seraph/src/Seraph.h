#pragma once

#include <SDL3/SDL.h>
#include <memory>
#include "Engine/MemoryArena/MemoryArena.h"
#include "Renderer/Renderer.h"
#include "CommonIncludes.h"

struct Seraph {
private:
	int initGameEngine();
	int runGameEngine();
	int cleanupGameEngine() { return 0; };

public:
    SDL_Window* window;
    std::unique_ptr<MemoryArena> memoryArena;
    std::unique_ptr<RendererContext> renderer;

    Seraph() {
		logMessage(logLevelInfo, "Seraph Engine has started\n");

		int state = initGameEngine();

		if (0 != state) {
			logMessage(logLevelCritical, "Seraph Engine Initialisization Failed\n");
		}
    }


    ~Seraph() {
		int state = cleanupGameEngine();

		if (0 != state) {
			logMessage(logLevelCritical, "Seraph Engine Cleanup Failed\n");
		}

    }

	void runEngine() {
		int state = runGameEngine();

		if (0 != state) {
			logMessage(logLevelCritical, "Failed to run Seraph Engine.\n");
		}

	};

};
