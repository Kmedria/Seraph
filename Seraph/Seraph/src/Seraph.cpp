
#include "Seraph.h"
#include "CommonIncludes.h"
#include "Renderer/Vulkan/VulkanRenderer.h"

#include <glm/gtc/matrix_transform.hpp>

int main() {
	auto main = Timer("Seraph Game engine");
	Seraph seraph;
	seraph.runEngine();
	return 0;
}

int Seraph::initGameEngine() {
	auto init = Timer("Seraph Engine Initialisation");

	std::string name = "Seraph";
	int height = 540*1.5;
	int width = 960*1.5;

	renderer = std::unique_ptr<RendererContext>( new VulkanRenderer(window, name.c_str(), width, height));
	renderer->initialise();
	return 0;
}

int Seraph::runGameEngine() {

	auto run = Timer("Seraph Engine Running");
	
	Uint64 frameCount = 0;
	uint64_t lastTime{ SDL_GetTicks() };

	bool running = true;

	float mousedx = 0.0f, mousedy = 0.0f;
	SDL_MouseButtonFlags buttons = SDL_GetRelativeMouseState(&mousedx, &mousedy);

	glm::vec3 camPos{ 0, 0, -1500 };
	float pitch = 0.0f;
	float yaw = 0.0f;

	float mouseSensitivity = 0.1f;

	while (running) {

		auto currentTime = SDL_GetTicks();
		auto deltaTime = (currentTime - lastTime) / 1000.0f;
		lastTime = currentTime;

		float xRot = 0, yRot = 0, speedRotVert = 30.0f, speedRotHor = 30.0f;
		float xShift = 0, yShift = 0, zShift = 0, speedShiftFowards = 100.0f, speedShiftBackwards = 50.0f, speedShiftSideways = 75.0f, speedShiftFlight = 100.0f;
		float sprintSpeed = 10.0f;

		for (SDL_Event event; SDL_PollEvent(&event);) {

			// Exit loop if the application is about to close
			if (event.type == SDL_EVENT_QUIT) {
				running = false;
				break;
			}

			// Window resize
			if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
				renderer.get()->updateSwapChain(event.window.data1, event.window.data2);
			}
		}

		const bool* keys = SDL_GetKeyboardState(nullptr);

		bool moveForward = keys[SDL_SCANCODE_W];
		bool moveBackward = keys[SDL_SCANCODE_S];
		bool moveLeft = keys[SDL_SCANCODE_A];
		bool moveRight = keys[SDL_SCANCODE_D];

		bool crouch = keys[SDL_SCANCODE_LCTRL];
		bool sprint = keys[SDL_SCANCODE_LSHIFT];
		bool jump = keys[SDL_SCANCODE_SPACE];

		if (moveForward) {
			zShift += speedShiftFowards;
		}
		if (moveBackward) {
			zShift -= speedShiftBackwards;
		}
		if (moveLeft) {
			xShift += speedShiftSideways;
		}
		if (moveRight) {
			xShift -= speedShiftSideways;
		}
		if (jump) {
			yShift += speedShiftFlight;
		}
		if (crouch) {
			yShift -= speedShiftFlight;
		}
		
		if (sprint) {
			xShift *= sprintSpeed;
			yShift *= sprintSpeed;
			zShift *= sprintSpeed;
		}

		xShift *= deltaTime;
		yShift *= deltaTime;
		zShift *= deltaTime;

		SDL_MouseButtonFlags buttons = SDL_GetRelativeMouseState(&mousedx, &mousedy);

		std::cout << "{" << camPos[0] << ":" << camPos[1] << ":" << camPos[2] << "}               \r";

		yaw += mousedx * mouseSensitivity;
		pitch -= mousedy * mouseSensitivity;

		glm::vec3 localMove{ xShift, yShift, zShift };
		glm::mat4 yawRot = glm::rotate(glm::mat4(1.0f), glm::radians(-yaw), glm::vec3(0.0f, 1.0f, 0.0f));
		glm::vec3 worldMove = glm::vec3(yawRot * glm::vec4(localMove, 0.0f));

		camPos = camPos + worldMove;

		//Timer("Frame {}", frameCount++);
		renderer->BeginFrame(camPos, pitch, yaw);
		renderer->Draw();
		renderer->EndFrame();

	}
	
	return 0;

}
