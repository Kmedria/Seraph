#pragma once

#include "SDL3/SDL.h"
#include "glm/vec3.hpp"
#include <stdexcept>

class RendererContext {
protected:

	SDL_Window* window = nullptr;

	bool initialised = false;
	bool cleaned = false;

	float theta = 60.0f;
	float Znear = 0.1f;
	float Zfar = 1000.0f;

	uint16_t windowHeight = 0;
	uint16_t windowWidth = 0;

public:

	RendererContext() {}

	RendererContext(SDL_Window* window) {
		this->window = window;
	}

	virtual ~RendererContext() {
		// cleanup must be handled in destructors
	}

	virtual void initialise() {};
	virtual bool isRunning() { return false; };
	virtual void BeginFrame(glm::vec3 camPos, float pitch, float yaw) {};
	virtual void Draw() {};
	virtual void EndFrame() {};
	virtual void updateSwapChain(int32_t newWidth, int32_t newHeight) {};

};