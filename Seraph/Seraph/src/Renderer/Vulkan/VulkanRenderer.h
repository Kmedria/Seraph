#pragma once

#include "Renderer/Renderer.h"

#include <vulkan/vulkan.h>
#include <vulkan/vk_enum_string_helper.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include <vector>
#include <array>
#include <string>
#include <iostream>
#include <filesystem>

#include <vma/vk_mem_alloc.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include "slang/slang.h"
#include "slang/slang-com-ptr.h"

#include "Renderer/Vertex.h"
#include "Renderer/ShaderData.h"


constexpr uint32_t maxFramesInFlight{ 2 };

class VulkanRenderer : public RendererContext {
public:
	std::vector<Vertex> verticesStatic{};
	std::vector<uint32_t> indicesStatic{};
	std::vector<Vertex> verticesDynamic{};
	std::vector<uint32_t> indicesDynamic{};

	VkDeviceSize indexCountStatic;
	VkDeviceSize indexCountDynamic;

	std::vector<glm::vec3> objectRotations{ {0.0f, 90.0f, 40.0f }, {65.0f, 0.0f, 23.0f }, {-10.0f, -60.0f, -10.0f } };

private:

	uint32_t imageIndex{ 0 };
	uint32_t frameIndex{ 0 };
	VkInstance instance{ VK_NULL_HANDLE };
	VkDevice device{ VK_NULL_HANDLE };
	VkQueue queue{ VK_NULL_HANDLE };
	VkSurfaceKHR surface{ VK_NULL_HANDLE };
	bool updateSwapchain{ false };
	VkSwapchainKHR swapchain{ VK_NULL_HANDLE };
	VkCommandPool commandPool{ VK_NULL_HANDLE };
	VkPipeline pipeline{ VK_NULL_HANDLE };
	VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };

	VmaAllocator allocator{ VK_NULL_HANDLE };
	
	VkImage depthImage;
	VmaAllocation depthImageAllocation;
	VkImageView depthImageView;

	VkImage multisampledImage;
	VmaAllocation multisampledImageAllocation;
	VkImageView multisampledImageView;

	std::vector<VkImage> swapchainImages;
	std::vector<VkImageView> swapchainImageViews;
	std::array<VkCommandBuffer, maxFramesInFlight> commandBuffers;
	std::array<VkFence, maxFramesInFlight> fences;
	std::array<VkSemaphore, maxFramesInFlight> imageAcquiredSemaphores;
	std::vector<VkSemaphore> renderCompleteSemaphores;

	VmaAllocation vStaticBufferAllocation{ VK_NULL_HANDLE };
	VkBuffer vStaticBuffer{ VK_NULL_HANDLE };

	VmaAllocation vDynamicBufferAllocation{ VK_NULL_HANDLE };
	VkBuffer vDynamicBuffer{ VK_NULL_HANDLE };

	ShaderData shaderData{};
	struct ShaderDataBuffer {
		VmaAllocation allocation{ VK_NULL_HANDLE };
		VmaAllocationInfo allocationInfo{};
		VkBuffer buffer{ VK_NULL_HANDLE };
		VkDeviceAddress deviceAddress{};
	};
	std::array<ShaderDataBuffer, maxFramesInFlight> shaderDataBuffers;

	VkShaderModule shaderModule;

	// update swapchain
	VkSwapchainCreateInfoKHR swapchainCI;

	std::vector<VkPhysicalDevice> devices{};
	uint32_t deviceIndex{0};

	VkSurfaceCapabilitiesKHR surfaceCaps{};
	uint32_t imageCount{0};

	const VkFormat imageFormat{ VK_FORMAT_B8G8R8A8_SRGB };
	VkFormat depthFormat{ VK_FORMAT_UNDEFINED };

	VkSemaphoreCreateInfo semaphoreCI;
	VkImageCreateInfo depthImageCI;
	VkImageCreateInfo multisamplingImageCI;

	// Texture
	struct Texture {
		VmaAllocation allocation{ VK_NULL_HANDLE };
		VkImage image{ VK_NULL_HANDLE };
		VkImageView view{ VK_NULL_HANDLE };
		VkSampler sampler{ VK_NULL_HANDLE };
		unsigned int mipLevel = 1;
	};
	Texture texture;

	VkDescriptorPool descriptorPool{ VK_NULL_HANDLE };
	VkDescriptorSetLayout descriptorSetLayoutTex{ VK_NULL_HANDLE };
	VkDescriptorSet descriptorSetTex{ VK_NULL_HANDLE };

	void chk(VkResult result, std::string message) {
		if (result != VK_SUCCESS) {
			throw std::runtime_error(message + "\nGot Result: " + string_VkResult(result));
			exit(result);
		}
	}

	void chkSwapchain(VkResult result, std::string message) {
		if (result < VK_SUCCESS) {
			if (result == VK_ERROR_OUT_OF_DATE_KHR) {
				updateSwapchain = true;
				return;
			}
			throw std::runtime_error(message + "\nGot Result: " + string_VkResult(result));
			exit(result);
		}
	}

	void chk(bool result, std::string message) {
		if (!result) {
			throw std::runtime_error(message);
			exit(result);
		}
	}

public:

	VulkanRenderer(SDL_Window* window, std::string name, Uint32 width, Uint32 height);

	~VulkanRenderer() override;

	void initialise() override;
	bool isRunning() override;
	void BeginFrame(glm::vec3 camPos, float pitch, float yaw) override;
	void Draw() override;
	void EndFrame() override;
	
	void updateSwapChain(int32_t newWidth, int32_t newHeight) override;
};