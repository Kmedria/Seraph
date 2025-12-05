#include "CommonIncludes.h"
#include "Seraph.h"

#include <fstream>
#include <string>
#include <iomanip>
#include <chrono>

// #include <Windows.h>

#include "Engine/Entity/World.h"

int initEngine();
int runEngine();

int main() {

	Timer(program, "Seraph Game engine");
	logRecord("Seraph Engine has started");

	int state = initEngine();

	if (state) {
		throwError("Seraph Engine Initialisization Failed\n", logLevelCritical);
	}

	state = runEngine();

	if (state) {
		throwError("Failed to run Seraph Engine.\n", logLevelCritical);
	}
}

int initEngine() {
	Timer(engineInit, "Seraph Engine Initialisation");

	const char* name = "Seraph";
	int height = 540;
	int width = 960;

	seraph.rendererContext = Renderer::Context("Seraph", width, height);
	seraph.rendererContext.vertices.clear();
	seraph.rendererContext.indices.clear();
	seraph.rendererContext.vertices.push_back({ {  500,  500, 2000}, {0,0,0}, { 255, 255, 255, 255 } });
	seraph.rendererContext.vertices.push_back({ {  500,  500, 1000}, {0,0,0}, {255, 255, 255, 255} });
	seraph.rendererContext.vertices.push_back({ {  500,  -500, 2000}, {0,0,0}, {255, 255, 255, 255} });
	seraph.rendererContext.vertices.push_back({ {  500,  -500, 1000}, {0,0,0}, {255, 255, 255, 255} });
	seraph.rendererContext.vertices.push_back({ {  -500,  500, 2000}, {0,0,0}, {255, 255, 255, 255} });
	seraph.rendererContext.vertices.push_back({ {  -500,  500, 1000}, {0,0,0}, {255, 255, 255, 255} });
	seraph.rendererContext.vertices.push_back({ {  -500,  -500, 2000}, {0,0,0}, {255, 255, 255, 255} });
	seraph.rendererContext.vertices.push_back({ {  -500,  -500, 1000}, {0,0,0}, {255, 255, 255, 255} });
	//seraph.rendererContext.vertices = { { {0,  1.0f},   {0.5f, 0.0f, 0.0f, 0.5f} },
	//								    { {0.5f, -0.5f},  {0.0f, 0.5f, 0.0f, 0.5f} },
	// 							        { {-0.5f, -0.5f}, {0.0f, 0.0f, 0.5f, 0.5f} } };
	seraph.rendererContext.indices = { 0, 1, 3, 0, 3, 2, 0, 2, 6, 0, 6, 4, 2, 3, 7, 6, 2, 7, 6, 7, 5, 4, 6, 5, 3, 1, 5, 3, 5, 7, 1, 0, 4, 1, 4, 5 };

	Renderer::initRenderer(seraph.rendererContext);

	int sizeOfPlayer = sizeof(Player);
	int sizeOfPPball = sizeof(Ball);
	int spaceRequiredInBytes = sizeOfPlayer * 2 + sizeOfPPball;
	seraph.memoryArena = MemoryArena(spaceRequiredInBytes);
	return 0;
}

int runEngine() {

	Timer(engineRun, "Seraph Engine Running");

	// Our state
	bool show_demo_window = true;
	bool show_another_window = false;
	ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

	//if (vkCreateDescriptorPool(seraph.rendererContext.vk_device, &pool_info, nullptr, &seraph.rendererContext.imguiPool) != VK_SUCCESS) {
	//	throwError("failed to create instance!", logLevelCritical);
	//}

	// 2: initialize imgui library

	//this initializes the core structures of imgui
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // IF using Docking Branch
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
	ImGui::StyleColorsDark();
	ImGuiStyle& style = ImGui::GetStyle();
	if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	{
		style.WindowRounding = 0.0f;
		style.Colors[ImGuiCol_WindowBg].w = 1.0f;
	}
	ImGui_ImplGlfw_InitForVulkan(seraph.rendererContext.window, true);

	//this initializes imgui for Vulkan
	ImGui_ImplVulkan_InitInfo init_info = {};
	init_info.Instance = seraph.rendererContext.vk_instance;
	init_info.PhysicalDevice = seraph.rendererContext.vk_physicalDevice;
	init_info.Device = seraph.rendererContext.vk_device;
	init_info.Queue = seraph.rendererContext.vk_graphicsQueue;
	init_info.QueueFamily = seraph.rendererContext.graphicsQueueFamilyCount;
	init_info.PipelineCache = VK_NULL_HANDLE;
	init_info.DescriptorPool = seraph.rendererContext.vk_descriptorPool;
	init_info.RenderPass = seraph.rendererContext.vk_renderPass;
	init_info.Subpass = 0;
	init_info.MinImageCount = seraph.rendererContext.vk_swapChainImages.size();
	init_info.ImageCount = seraph.rendererContext.vk_swapChainImages.size();
	init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
	init_info.Allocator = nullptr;
	init_info.CheckVkResultFn = nullptr;

	ImGui_ImplVulkan_Init(&init_info);
	//ImGui_ImplVulkan_CreateFontsTexture();

	//VkDescriptorSet m_Dset = ImGui_ImplVulkan_AddTexture(seraph.rendererContext.vk_textureSampler, seraph.rendererContext.vk_swapChainImageViews[currentFrame], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	// std::vector<VkImageView> m_SwapChainImageViews;

	///////////////////////////////////////

	DataBlockCodeType p1_Code = seraph.memoryArena.allocateData(sizeof(Player));
	DataBlockCodeType p2_Code = seraph.memoryArena.allocateData(sizeof(Player));
	DataBlockCodeType ppBall_Code = seraph.memoryArena.allocateData(sizeof(Ball));

	Player* p1 = (Player*)seraph.memoryArena.getDataAddress(p1_Code);
	Player* p2 = (Player*)seraph.memoryArena.getDataAddress(p2_Code);
	Ball* ppBall = (Ball*)seraph.memoryArena.getDataAddress(ppBall_Code);

	// get initial data
	short xBuffer = screenWidth - wallBufferWidth;
	short yBuffer = screenHeight - wallBufferHeight;
	PlayerState state = PlayerState();
	Location p1Pos = Location(wallBufferWidth, wallBufferHeight);
	Location p2Pos = Location(xBuffer, wallBufferHeight);
	PlayerSize p1Size = PlayerSize(p1_puckWidth, p1_puckLength);
	PlayerSize p2Size = PlayerSize(p2_puckWidth, p2_puckLength);
	*p1 = Player(p1_Health, state, p1Pos, p1Size);
	*p2 = Player(p2_Health, state, p2Pos, p2Size);
	Location ppballPos = Location(0, 0);
	*ppBall = Ball(PingPongBall_Radius, ppballPos);

	// set world data
	seraph.rendererContext.vertices.clear();
	seraph.rendererContext.indices.clear();

	Mesh teapotMesh;
	GameObject teapot;
	teapot.mesh = &teapotMesh;
	teapotMesh.loadMesh("src/teapot.txt");
	teapot.addToBufferNoIndex(seraph.rendererContext.vertices, seraph.rendererContext.indices);
	//Renderer::updateBuffer(seraph.rendererContext);

	//seraph.rendererContext.vertices.clear();
	//seraph.rendererContext.indices.clear();
	Mesh floorMesh;
	GameObject floor;
	floor.mesh = &floorMesh;
	int n = 100;
	floorMesh.m_vertexCount = (n+1)*(n+1); // 10 by 10 grid needs 11 by 11 points
	floorMesh.m_vertexData = new Vertex[floorMesh.m_vertexCount];
	floorMesh.m_indicesCount = (n*n) * 2 * 3;
	floorMesh.m_indices = new uint16_t[floorMesh.m_indicesCount];

	srand(time(0));

	int numWaves = 10;

	std::vector<float> ampValues;
	std::vector<float> wavelength;
	std::vector<float> rotation;
	std::vector<float> phase;

	for (int i = 0; i < numWaves; i++) {
		ampValues.push_back(2*((float)rand()) / RAND_MAX);
		wavelength.push_back(100*((float)rand()) / RAND_MAX);
		rotation.push_back(10*pi*((float)rand()) / RAND_MAX);
		phase.push_back(10*pi*((float)rand()) / RAND_MAX);
	}

	for (int i = 0; i < n+1; i++) {
		for (int k = 0; k < n+1; k++) {
			float y = 0;
			float x = i;
			float z = k;
			for (int j = 0; j < numWaves; j++) {
				//y += ampValues[j] * sin(1 * x * XRatios[j] + 360 * XphaseShifts[j]) + YampValues[j] * sin(1 * y * YRatios[j] + 360 * YphaseShifts[j]);
				y += ampValues[j] * sin((2 * pi / wavelength[j]) * (x * cos(rotation[j]) + z * sin(rotation[j])) + phase[j]);
			}

			floorMesh.m_vertexData[i * (n + 1) + k] = Vertex({ {x, y, z}, {0,0,0}, { 255, 255, 255, 255 } });
		}
	}
	//seraph.rendererContext.vertices = { { {0,  1.0f},   {0.5f, 0.0f, 0.0f, 0.5f} },
	//								    { {0.5f, -0.5f},  {0.0f, 0.5f, 0.0f, 0.5f} },
	// 							        { {-0.5f, -0.5f}, {0.0f, 0.0f, 0.5f, 0.5f} } };

	for (int i = 0; i < n+1; i++) {
		for (int k = 0; k < n+1; k++) {
			if (k != n && i != n) {
				floorMesh.m_indices[2 * 3 * (i * n + k)] = i * (n + 1) + k;
				floorMesh.m_indices[2 * 3 * (i * n + k) + 1] = i * (n + 1) + (k + 1);
				floorMesh.m_indices[2 * 3 * (i * n + k) + 2] = (i + 1) * (n + 1) + k;

				floorMesh.m_indices[2 * 3 * (i * n + k) + 3] = i * (n + 1) + (k + 1);
				floorMesh.m_indices[2 * 3 * (i * n + k) + 4] = (i + 1) * (n + 1) + (k + 1);
				floorMesh.m_indices[2 * 3 * (i * n + k) + 5] = (i + 1) * (n + 1) + k;
			}
		}
	}

	for (int i = 0; i < n + 1; i++) {
		for (int k = 0; k < n + 1; k++) {
			if (k != n && i != n) {
				Vertex& v1 = floorMesh.m_vertexData[floorMesh.m_indices[2 * 3 * (i * n + k)]];
				Vertex& v2 = floorMesh.m_vertexData[floorMesh.m_indices[2 * 3 * (i * n + k) + 1]];
				Vertex& v3 = floorMesh.m_vertexData[floorMesh.m_indices[2 * 3 * (i * n + k) + 2]];

				Vec3 temp1 = v1.pos - v2.pos;
				Vec3 temp2 = v3.pos - v2.pos;

				Vec3 normal = Vec3::cross(temp1, temp2);

				v1.normal += normal;
				v2.normal += normal;
				v3.normal += normal;

				Vertex& v4 = floorMesh.m_vertexData[floorMesh.m_indices[2 * 3 * (i * n + k) + 3]];
				Vertex& v5 = floorMesh.m_vertexData[floorMesh.m_indices[2 * 3 * (i * n + k) + 4]];
				Vertex& v6 = floorMesh.m_vertexData[floorMesh.m_indices[2 * 3 * (i * n + k) + 5]];

				temp1 = v4.pos - v5.pos;
				temp2 = v6.pos - v5.pos;

				normal = Vec3::cross(temp1, temp2);

				v4.normal += normal;
				v5.normal += normal;
				v6.normal += normal;
			}
		}
	}

	for (int i = 0; i < n + 1; i++) {
		for (int k = 0; k < n + 1; k++) {
			if (0 != floorMesh.m_vertexData[i * (n + 1) + k].normal.abs()) {
				floorMesh.m_vertexData[i * (n + 1) + k].normal /= floorMesh.m_vertexData[i * (n + 1) + k].normal.abs();
			}
		}
	}

	floor.addToBuffer(seraph.rendererContext.vertices, seraph.rendererContext.indices);
	Renderer::updateBuffer(seraph.rendererContext);

	// = { 0, 1, 3, 0, 3, 2, 0, 2, 6, 0, 6, 4, 2, 3, 7, 6, 2, 7, 6, 7, 5, 4, 6, 5, 3, 1, 5, 3, 5, 7, 1, 0, 4, 1, 4, 5 };

	// draw initial graphics

	float tempVarForVertex = 0;
	int shift = 1;
	float sum = 0;
	double speed = 2;

	float elapsedAngleX = 0;
	float elapsedAngleY = 0;

	int cursorMode = 0; // 0 for normal (disabled, 1 for hidden)

	double lastFrameTime = glfwGetTime();

	double lastX = 0, lastY = 0;
	glfwGetCursorPos(seraph.rendererContext.window, &lastX, &lastY);

	//if (glfwRawMouseMotionSupported()) glfwSetInputMode(seraph.rendererContext.window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

	//glfwSetInputMode(seraph.rendererContext.window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	double elapsedTime = 0;

	double timeTakenForFrame = 0;
	double timeTakenForDraw = 0;
	double timeTakenForPoll = 0;
	double timeTakenForRot = 0;
	double timeTakenForAddToVec = 0;

	int frameCount = 0;

	bool fullScreen = true;
	float screenTime;

	while (!Renderer::frameClosed(seraph.rendererContext)) {

		Timer(mainFrameTime, "Frame Time: ", timeTakenForFrame);

		// //Timer(a, "FIRST");
		{
			glfwPollEvents();
		}

		// Start the Dear ImGui frame
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		static bool demoShow = true;

		// 1. Show the big demo window (Most of the sample code is in ImGui::ShowDemoWindow()! You can browse its code to learn more about Dear ImGui!).
		ImGui::ShowDemoWindow(&demoShow);

		{

			ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
			static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None | ImGuiDockNodeFlags_PassthruCentralNode;

			static bool createDockspace = true;

			static bool firstEver = true;

			ImGuiViewport* view = ImGui::GetMainViewport();

			ImVec2 size = ImVec2(view->Size.x, view->Size.y);

			if (firstEver) {
				firstEver = false;
				ImGui::SetNextWindowViewport(view->ID);
			}

			if (createDockspace) {
				ImGui::SetNextWindowPos(view->Pos);
				ImGui::SetNextWindowSize(size);

				window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
				window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoBackground;

				ImGui::Begin("Dockspace", &createDockspace, window_flags);                          // Create a window called "Hello, world!" and append into it
				ImGuiID dockspace_id = ImGui::GetID("DockSpace");
				ImGui::DockSpace(dockspace_id, size, dockspace_flags);
				ImGui::End();
			}	
		}

		double timeDelta = glfwGetTime() - lastFrameTime;
		lastFrameTime = glfwGetTime();

		{
			ImGui::Begin("hi", &fullScreen, ImGuiWindowFlags_NoBackground);
			ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
			ImGui::Text("Frame time %.3f ms/frame", timeTakenForFrame / 1000.0f);
			ImGui::Text("GLFWPoll time %.3f ms/frame", timeTakenForPoll / 1000.0f);
			ImGui::Text("Draw time %.3f ms/frame", timeTakenForDraw / 1000.0f);
			ImGui::Text("Rot time %.3f ms/frame", timeTakenForRot / 1000.0f);
			ImGui::Text("Add time %.3f ms/frame", timeTakenForAddToVec / 1000.0f);
			ImGui::End();
		}

		{
			ImGui::Begin("hello");
			ImVec2 viewportPanelSize = ImGui::GetContentRegionAvail();
			//ImGui::Image(m_Dset, ImVec2{ viewportPanelSize.x, viewportPanelSize.y });
			ImGui::End();
		}

		//Timer(b, "SECOND");
		frameCount++;

		elapsedTime += timeDelta;

		if (elapsedTime > 1) {
			//std::cout << frameCount << "\r";
			frameCount = 0;
			elapsedTime = 0;
		}

		if (seraph.rendererContext.vertices.size() > 0 && seraph.rendererContext.indices.size() > 0) {
			Renderer::updateBuffer(seraph.rendererContext);
		}

		// Rendering
		ImGui::Render();
		// Update and Render additional Platform Windows
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			ImGui::UpdatePlatformWindows();
			ImGui::RenderPlatformWindowsDefault();
		}

		ImDrawData* drawData = ImGui::GetDrawData();
		{
			Timer(cullingTimer, "Timer For Culling", timeTakenForDraw);
			Renderer::runFrame(seraph.rendererContext, drawData);

		}

		double xDynamicShift = 0, yDynamicShift = 0, zDynamicShift = 0;
		double xWorldShift = 0, yWorldShift = 0, zWorldShift = 0;

		int state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_W);
		if (state == GLFW_PRESS) {
			zWorldShift -= speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_A);
		if (state == GLFW_PRESS) {
			xWorldShift += speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_S);
		if (state == GLFW_PRESS) {
			zWorldShift += speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_D);
		if (state == GLFW_PRESS) {
			xWorldShift -= speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_SPACE);
		if (state == GLFW_PRESS) {
			yWorldShift += speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_LEFT_CONTROL);
		if (state == GLFW_PRESS) {
			yWorldShift -= speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_LEFT_SHIFT);
		if (state == GLFW_PRESS) {
			xWorldShift *= 10;
			yWorldShift *= 10;
			zWorldShift *= 10;
		}

		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_UP);
		if (state == GLFW_PRESS) {
			zDynamicShift -= speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_LEFT);
		if (state == GLFW_PRESS) {
			xDynamicShift += speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_DOWN);
		if (state == GLFW_PRESS) {
			zDynamicShift += speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_RIGHT);
		if (state == GLFW_PRESS) {
			xDynamicShift -= speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_KP_8);
		if (state == GLFW_PRESS) {
			yDynamicShift += speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_KP_2);
		if (state == GLFW_PRESS) {
			yDynamicShift -= speed * timeDelta;
		}
		state = glfwGetKey(seraph.rendererContext.window, GLFW_KEY_RIGHT_SHIFT);
		if (state == GLFW_PRESS) {
			xDynamicShift *= 10;
			yDynamicShift *= 10;
			zDynamicShift *= 10;
		}

		double newX;
		double newY;
		glfwGetCursorPos(seraph.rendererContext.window, &newX, &newY);

		double diffX = newX - lastX;
		double diffY = (newY - lastY);

		double spinAlongY = -diffX / seraph.rendererContext.windowWidth * 2 * 2 * pi;
		double spinAlongX = diffY / seraph.rendererContext.windowHeight * 2 * 2 * pi;

		if (spinAlongX + elapsedAngleX >= pi / 4) {
			//spinAlongX = pi / 4 - elapsedAngleX;
		}
		if (spinAlongX + elapsedAngleX <= -pi / 4) {
			//spinAlongX = -pi / 4 - elapsedAngleX;
		}

		//elapsedAngleX += spinAlongX;
		//elapsedAngleY += spinAlongY;

		/////////////////// percentage of screen travelled              x2 for speed, x2pi for radian.

		// rotation around the y-axis (looking around)

		//teapot.shiftNRot(xShift, yShift, zShift, spinAlongY, spinAlongX);

		bool found = true;
		int indexFound = 0;

		int gravity = 10;

		Vec3 p0{ 0, -1, 0 };
		Vec3 u = Vec3{ 0,0,0 } - p0;

		{
			bool found = false;

			//Timer(rotTimer, "Timer For collision", timeTakenForShading);
			for (int index = 0; index < seraph.rendererContext.indices.size(); index += 3) {
				break;
				int v1Pos = seraph.rendererContext.indices[index];
				int v2Pos = seraph.rendererContext.indices[index + 1];
				int v3Pos = seraph.rendererContext.indices[index + 2];

				Vec3 v1 = seraph.rendererContext.vertices[v1Pos].pos;
				Vec3 v2 = seraph.rendererContext.vertices[v2Pos].pos;
				Vec3 v3 = seraph.rendererContext.vertices[v3Pos].pos;

				float minMag = v1.abs();
				minMag = std::min(v2.abs(), minMag);
				minMag = std::min(v3.abs(), minMag);


				if (minMag < 0.5) {
					found = true;
					break;
				}
			}
		}

		if (!found) {
			yWorldShift -= gravity * 1000 * timeDelta;
		}

		{
			Timer(rotTimer, "Timer For Culling", timeTakenForRot);
			//teapot.shiftNRot(xWorldShift + xDynamicShift, yWorldShift + yDynamicShift, zWorldShift + zDynamicShift, spinAlongY, spinAlongX);
			floor.shiftNRot(xWorldShift, yWorldShift, zWorldShift, spinAlongY, spinAlongX);
		}

		seraph.rendererContext.indices.clear();
		seraph.rendererContext.vertices.clear();

		{
			Timer(addTimer, "Timer For Culling", timeTakenForAddToVec);
			//teapot.addToBufferNoIndex(seraph.rendererContext.vertices, seraph.rendererContext.indices);
			floor.addToBufferNoIndex(seraph.rendererContext.vertices, seraph.rendererContext.indices);
		}

		lastX = newX;
		lastY = newY;

		//std::cout << "start" << std::endl;

	}


		std::cout << elapsedTime / frameCount << "time per frame";

		//_ renContext.m_vertices[0].pos[0] = tempVarForVertex;
		tempVarForVertex += shift * 0.001;
		if (tempVarForVertex > 0.75) { shift *= -1; }
		if (tempVarForVertex < -0.75) { shift *= -1; }

	Renderer::waitForDeviceIdle(seraph.rendererContext);

	ImGui_ImplVulkan_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	//vkDestroyDescriptorPool(seraph.rendererContext.vk_device, seraph.rendererContext.imguiPool, nullptr);

	return 0;

}

void cullVertices(std::vector<Vertex>& verts, std::vector<uint16_t>& indices) {
	
	
}

/*
	clipVertices(seraph.rendererContext.vertices, seraph.rendererContext.indices, fovRadians * aspectRatio, true, -1.0, true, false); }
	clipVertices(seraph.rendererContext.vertices, seraph.rendererContext.indices, fovRadians, true, -1.0, false, false); }
	clipVertices(seraph.rendererContext.vertices, seraph.rendererContext.indices, fovRadians * aspectRatio, false, 1.0, true, true); }
	clipVertices(seraph.rendererContext.vertices, seraph.rendererContext.indices, fovRadians, false, 1.0, false, true); }
*/



void clipVerticesForZnearPlane(std::vector<Vertex>& verts, std::vector<uint16_t>& indices, std::vector<Vertex>& vertsDst, std::vector<uint16_t>& indicesDst) {
	bool change = false;
	return;
	vertsDst.clear();
	vertsDst.reserve(verts.size());
	indicesDst.clear();
	indicesDst.reserve(indices.size());
	
	int countIn = 0;
	int countTot = 0;

	// compare left x
	{
		float Znear = seraph.rendererContext.Znear;

		for (int index = 0; index < indices.size(); index += 3) {

			int oobCount = 0;

			bool first = false, second = false, third = false;

			Vertex& p1 = verts[indices[index]];
			Vertex& p2 = verts[indices[index + 1]];
			Vertex& p3 = verts[indices[index + 2]];

			Vec3& v1 = p1.pos;
			Vec3& v2 = p2.pos;
			Vec3& v3 = p3.pos;

			{
				if (p1.pos.z < Znear) {
					first = true;
					oobCount++;
				}
				if (p2.pos.z < Znear) {
					second = true;
					oobCount++;
				}
				if (p3.pos.z < Znear) {
					third = true;
					oobCount++;
				}
				countIn += oobCount;
				countTot += 3;
			}
			int size = vertsDst.size();

			bool firstAndSecond = first&&second, secondAndThird = second&&third, thirdAndFirst=first&&third;

			{
				switch (oobCount) {
				case 0:

					vertsDst.push_back(p1);
					vertsDst.push_back(p2);
					vertsDst.push_back(p3);
					indicesDst.push_back(size);
					indicesDst.push_back(size + 1);
					indicesDst.push_back(size + 2);
					break;
				case 1:
					change = true;
					if (first) {
						Vec3 Vd1to2 = v2 - v1;
						Vec3 Vd1to3 = v3 - v1;

						float distance = (Znear - v1.z);

						Vec3 poi1n2 = v1 + (distance / (Vd1to2.z)) * Vd1to2;
						Vec3 poi1n3 = v1 + (distance / (Vd1to3.z)) * Vd1to3;

						Vertex V4 = p1;
						Vertex V5 = p1;						

						V4.pos = poi1n2;
						V5.pos = poi1n3;
						
						vertsDst.push_back(V4);
						vertsDst.push_back(V5);
						vertsDst.push_back(verts[indices[index + 1]]);
						vertsDst.push_back(verts[indices[index + 2]]);
						indicesDst.push_back(size);
						indicesDst.push_back(size + 2);
						indicesDst.push_back(size + 3);
						indicesDst.push_back(size);
						indicesDst.push_back(size + 3);
						indicesDst.push_back(size + 1);

					}
					else if (second) {

						Vec3 Vd2to1 = v1 - v2;
						Vec3 Vd2to3 = v3 - v2;

						float distance = (Znear - v2.z);

						Vec3 poi2n1 = v2 + (distance / (Vd2to1.z)) * Vd2to1;
						Vec3 poi2n3 = v2 + (distance / (Vd2to3.z)) * Vd2to3;

						Vertex V4 = p2;
						Vertex V5 = p2;

						V4.pos = poi2n1;
						V5.pos = poi2n3;

						vertsDst.push_back(verts[indices[index]]);
						vertsDst.push_back(V4);
						vertsDst.push_back(V5);
						vertsDst.push_back(verts[indices[index + 2]]);
						indicesDst.push_back(size);
						indicesDst.push_back(size + 1);
						indicesDst.push_back(size + 2);
						indicesDst.push_back(size);
						indicesDst.push_back(size + 2);
						indicesDst.push_back(size + 3);
					}
					else if (third) {
						Vec3 Vd3to1 = v1 - v3;
						Vec3 Vd3to2 = v2 - v3;

						float distance = (Znear - v3.z);

						Vec3 poi3n1 = v3 + (distance / (Vd3to1.z)) * Vd3to1;
						Vec3 poi3n2 = v3 + (distance / (Vd3to2.z)) * Vd3to2;

						p3.color[1] = 0;
						Vertex V4 = p3;
						Vertex V5 = p3;
						p3.color[0] = 0;

						V4.pos = poi3n1;
						V5.pos = poi3n2;

						vertsDst.push_back(verts[indices[index]]);
						vertsDst.push_back(verts[indices[index + 1]]);
						vertsDst.push_back(V4);
						vertsDst.push_back(V5);
						indicesDst.push_back(size);
						indicesDst.push_back(size + 1);
						indicesDst.push_back(size + 3);
						indicesDst.push_back(size);
						indicesDst.push_back(size + 3);
						indicesDst.push_back(size + 2);
						
					}
					break;
				case 2:
					change = true;
					if (firstAndSecond) {

						Vec3 Vd3to1 = v1 - v3;
						Vec3 Vd3to2 = v2 - v3;

						float distance = (Znear - v3.z);

						Vec3 poi3n1 = v3 + (distance / (Vd3to1.z)) * Vd3to1;
						Vec3 poi3n2 = v3 + (distance / (Vd3to2.z)) * Vd3to2;

						Vertex V4 = p3;
						Vertex V5 = p3;

						V4.pos = poi3n1;
						V5.pos = poi3n2;

						vertsDst.push_back(V4);
						vertsDst.push_back(V5);
						vertsDst.push_back(verts[indices[index + 2]]);
						indicesDst.push_back(size);
						indicesDst.push_back(size + 1);
						indicesDst.push_back(size + 2);

					}
					else if (thirdAndFirst) {
						Vec3 Vd2to1 = v1 - v2;
						Vec3 Vd2to3 = v3 - v2;

						float distance = (Znear - v2.z);

						Vec3 poi2n1 = v2 + distance / (Vd2to1.z) * Vd2to1;
						Vec3 poi2n3 = v2 + distance / (Vd2to3.z) * Vd2to3;

						Vertex V4 = p2;
						Vertex V5 = p2;

						V4.pos = poi2n1;
						V5.pos = poi2n3;

						vertsDst.push_back(V4);
						vertsDst.push_back(verts[indices[index + 1]]);
						vertsDst.push_back(V5);
						indicesDst.push_back(size);
						indicesDst.push_back(size + 1);
						indicesDst.push_back(size + 2);
					}
					else if (secondAndThird) {
						Vec3 Vd1to2 = v2 - v1;
						Vec3 Vd1to3 = v3 - v1;

						float distance = (Znear - v1.z);

						Vec3 poi1n2 = v1 + (distance / (Vd1to2.z)) * Vd1to2;
						Vec3 poi1n3 = v1 + (distance / (Vd1to3.z)) * Vd1to3;

						Vertex V4 = p1;
						Vertex V5 = p1;

						V4.pos = poi1n2;
						V5.pos = poi1n3;

						vertsDst.push_back(verts[indices[index]]);
						vertsDst.push_back(V4);
						vertsDst.push_back(V5);
						indicesDst.push_back(size);
						indicesDst.push_back(size + 1);
						indicesDst.push_back(size + 2);
					}
				case 3:
					change = true;
					break;
				default:
					break;
				}
			}
		}
	}

	seraph.rendererContext.vertices = vertsDst;
	seraph.rendererContext.indices = indicesDst;

	//std::cout << "In: " << countIn << "\t/" << countTot << "\t\n";

}