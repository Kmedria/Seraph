#define VOLK_IMPLEMENTATION
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <vulkan/vk_enum_string_helper.h>
#include <Volk/volk.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#define VMA_IMPLEMENTATION
#include <vma/vk_mem_alloc.h>

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader/tiny_obj_loader.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "CommonIncludes.h"

#include "Renderer/Vulkan/VulkanRenderer.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp> // For glm::quat and mat4_cast

VulkanRenderer::VulkanRenderer(SDL_Window* window, std::string name, Uint32 width, Uint32 height) : RendererContext(window) {

	windowHeight = height;
	windowWidth = width;

	// SDL
	chk(SDL_Init(SDL_INIT_VIDEO), "Failed to initialize SDL: " + std::string(SDL_GetError()));
	chk(SDL_Vulkan_LoadLibrary(NULL), "Failed to load Vulkan Library: " + std::string(SDL_GetError()));
	volkInitialize();

	window = SDL_CreateWindow(
		name.c_str(),
		windowWidth,
		windowHeight,
		SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE
	);

	chk(window, "Failed to create window: " + std::string(SDL_GetError()));

	logMessage(logLevelInfo, "Vulkan window has been sucessfully created.");

	// SDL settings
	chk(SDL_SetWindowRelativeMouseMode(window, true), "Failed to set mouse to relative mode: " + std::string(SDL_GetError()));

	// Instance
	VkApplicationInfo appInfo{
		.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
		.pApplicationName = "Seraph Game Engine",
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion = VK_API_VERSION_1_4
	};

	uint32_t instanceExtensionsCount{ 0 };
	char const* const* instanceExtensions{ SDL_Vulkan_GetInstanceExtensions(&instanceExtensionsCount) };

	const char* validationLayers[] = {
	"VK_LAYER_KHRONOS_validation"
	};

	VkInstanceCreateInfo instanceCreateInfo{
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pNext = nullptr,
		.pApplicationInfo = &appInfo,
		.enabledLayerCount = 1,
		.ppEnabledLayerNames = validationLayers,
		.enabledExtensionCount = instanceExtensionsCount,
		.ppEnabledExtensionNames = instanceExtensions,
	};

	chk(vkCreateInstance(&instanceCreateInfo, nullptr, &instance), "Failed to create instance");

	volkLoadInstance(instance);

	// Device
	uint32_t deviceCount{ 0 };
	chk(vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr), "No physical Graphics devices found");

	devices = std::vector<VkPhysicalDevice>(deviceCount);
	deviceIndex = { 0 };

	chk(vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()), "Was unable to correctly read physical device data");

	for (int index = 0; index < deviceCount; index++) {
		VkPhysicalDeviceProperties2 deviceProperties{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = nullptr };
		vkGetPhysicalDeviceProperties2(devices[index], &deviceProperties);
		std::cout << "Selected device: " << deviceProperties.properties.deviceName << "\n";
	}

	// Queue
	uint32_t queueFamilyCount{ 0 };
	vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &queueFamilyCount, nullptr);
	std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &queueFamilyCount, queueFamilies.data());
	uint32_t queueFamily{ 0 };
	for (size_t i = 0; i < queueFamilies.size(); i++) {
		if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
			queueFamily = i;
			break;
		}
	}

	chk(SDL_Vulkan_GetPresentationSupport(instance, devices[deviceIndex], queueFamily), "The selected queue family does not support presentation");

	const float qfpriorities{ 1.0f };
	VkDeviceQueueCreateInfo queueCI{
		.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
		.queueFamilyIndex = queueFamily,
		.queueCount = 1,
		.pQueuePriorities = &qfpriorities
	};

	// Extentions
	const std::vector<const char*> deviceExtensions{ VK_KHR_SWAPCHAIN_EXTENSION_NAME };

	VkPhysicalDeviceFeatures2 enabledVk10Features{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
		.pNext = nullptr,
		.features = {.sampleRateShading = VK_TRUE, .samplerAnisotropy = VK_TRUE,}
	};
	VkPhysicalDeviceVulkan12Features enabledVk12Features{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
		.pNext = &enabledVk10Features,
		.descriptorIndexing = true,
		.shaderSampledImageArrayNonUniformIndexing = true,
		.descriptorBindingVariableDescriptorCount = true,
		.runtimeDescriptorArray = true,
		.bufferDeviceAddress = true
	};
	VkPhysicalDeviceVulkan13Features enabledVk13Features{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
		.pNext = &enabledVk12Features,
		.synchronization2 = true,
		.dynamicRendering = true
	};
	VkPhysicalDeviceVulkan14Features enabledVk14Features{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
		.pNext = &enabledVk13Features
	};

	VkDeviceCreateInfo deviceCI{
		.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.pNext = &enabledVk14Features,
		.queueCreateInfoCount = 1,
		.pQueueCreateInfos = &queueCI,
		.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size()),
		.ppEnabledExtensionNames = deviceExtensions.data()
	};
	chk(vkCreateDevice(devices[deviceIndex], &deviceCI, nullptr, &device), "Failed to create logical graphics device");

	vkGetDeviceQueue(device, queueFamily, 0, &queue);

	// Vulkan Memory Allocator
	VmaVulkanFunctions vkFunctions{
		.vkGetInstanceProcAddr = vkGetInstanceProcAddr,
		.vkGetDeviceProcAddr = vkGetDeviceProcAddr,
		.vkCreateImage = vkCreateImage
	};
	VmaAllocatorCreateInfo allocatorCI{
		.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
		.physicalDevice = devices[deviceIndex],
		.device = device,
		.pVulkanFunctions = &vkFunctions,
		.instance = instance
	};
	chk(vmaCreateAllocator(&allocatorCI, &allocator), "Failed to create VMA allocator");

	// Command Pool and command buffers
	VkCommandPoolCreateInfo commandPoolCI{
	.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
	.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
	.queueFamilyIndex = queueFamily
	};
	chk(vkCreateCommandPool(device, &commandPoolCI, nullptr, &commandPool), "Failed to create command pool");

	VkCommandBufferAllocateInfo cbAllocCI{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = commandPool,
		.commandBufferCount = maxFramesInFlight
	};
	chk(vkAllocateCommandBuffers(device, &cbAllocCI, commandBuffers.data()), "Failed to allocate command buffers");

	// SURFACE
	chk(SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface), "Failed to create Surface");
	surfaceCaps = {};
	chk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(devices[deviceIndex], surface, &surfaceCaps), "Failed to get surface's device capabilities");

	// SWAPCHAIN
	VkExtent2D swapchainExtent{ surfaceCaps.currentExtent };
	if (surfaceCaps.currentExtent.width == 0xFFFFFFFF) {
		swapchainExtent = { .width = static_cast<uint32_t>(windowWidth), .height = static_cast<uint32_t>(windowHeight) };
	}

	swapchainCI = {
		.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
		.surface = surface,
		.minImageCount = surfaceCaps.minImageCount,
		.imageFormat = imageFormat,
		.imageColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR,
		.imageExtent{.width = swapchainExtent.width, .height = swapchainExtent.height },
		.imageArrayLayers = 1,
		.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
		.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
		.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		.presentMode = VK_PRESENT_MODE_FIFO_KHR
	};
	chk(vkCreateSwapchainKHR(device, &swapchainCI, nullptr, &swapchain), "Failed to create the swapchain");

	imageCount = { 0 };
	chk(vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr), "Failed to get swapchain images count");
	swapchainImages.resize(imageCount);
	chk(vkGetSwapchainImagesKHR(device, swapchain, &imageCount, swapchainImages.data()), "Failed to get swapchain images");
	swapchainImageViews.resize(imageCount);
	for (auto i = 0; i < imageCount; i++) {
		VkImageViewCreateInfo viewCI{ .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = swapchainImages[i], .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = imageFormat, .subresourceRange{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 } };
		chk(vkCreateImageView(device, &viewCI, nullptr, &swapchainImageViews[i]), "Failed to create Image views");
	}	

	// DEPTH attachment
	std::vector<VkFormat> depthFormatList{ VK_FORMAT_D32_SFLOAT_S8_UINT};
	depthFormat = VK_FORMAT_D32_SFLOAT;

	// TODO: if no stencil format is available, and then it falls back to defualt.

	for (VkFormat& format : depthFormatList) {
		VkFormatProperties2 formatProperties{ .sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2 };
		vkGetPhysicalDeviceFormatProperties2(devices[deviceIndex], format, &formatProperties);
		if (formatProperties.formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
			depthFormat = format;
			break;
		}
	}

	depthImageCI = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.imageType = VK_IMAGE_TYPE_2D,
		.format = depthFormat,
		.extent{.width = static_cast<uint32_t>(windowWidth), .height = static_cast<uint32_t>(windowHeight), .depth = 1 },
		.mipLevels = 1,
		.arrayLayers = 1,
		.samples = VK_SAMPLE_COUNT_4_BIT,
		.tiling = VK_IMAGE_TILING_OPTIMAL,
		.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
	};
	VmaAllocationCreateInfo allocCI{
		.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
		.usage = VMA_MEMORY_USAGE_AUTO
	};
	chk(vmaCreateImage(allocator, &depthImageCI, &allocCI, &depthImage, &depthImageAllocation, nullptr), "Failed to allocate depth image");
	VkImageViewCreateInfo depthViewCI{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = depthImage,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = depthFormat,
		.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT, .levelCount = 1, .layerCount = 1 }
	};
	chk(vkCreateImageView(device, &depthViewCI, nullptr, &depthImageView), "Failed to create Depth image view");

	// multisampling image
	multisamplingImageCI = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.imageType = VK_IMAGE_TYPE_2D,
		.format = imageFormat,
		.extent{.width = static_cast<uint32_t>(windowWidth), .height = static_cast<uint32_t>(windowHeight), .depth = 1 },
		.mipLevels = 1,
		.arrayLayers = 1,
		.samples = VK_SAMPLE_COUNT_4_BIT,
		.tiling = VK_IMAGE_TILING_OPTIMAL,
		.usage = VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
	};
	VmaAllocationCreateInfo msaaAllocCI{
		.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
		.usage = VMA_MEMORY_USAGE_AUTO
	};
	chk(vmaCreateImage(allocator, &multisamplingImageCI, &msaaAllocCI, &multisampledImage, &multisampledImageAllocation, nullptr), "Failed to allocate msaa image");
	VkImageViewCreateInfo msaaViewCI{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = multisampledImage,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = imageFormat,
		.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
	};
	chk(vkCreateImageView(device, &msaaViewCI, nullptr, &multisampledImageView), "Failed to create MSAA image view");

	VkPipelineMultisampleStateCreateInfo multisampling{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_4_BIT,
		.sampleShadingEnable = VK_TRUE,
		.minSampleShading = 1.0f,
	};

	std::vector<uint32_t> texMap(28 * 28, 0);

	// Loading Textures
	{
		int texHeight = 0, texWidth = 0, texChannels = 0;
		stbi_uc* pixels = stbi_load("assets/rungholt-RGBA.png", &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
		assert(pixels != nullptr && "Failed to load texture.");

		const uint32_t tileSize = 72;
		const uint32_t gridCols = 28;
		const uint32_t gridRows = 28;
		uint32_t layerCount = gridCols * gridRows;
		const uint32_t bytesPerPixel = 4;
		const uint32_t tileRowBytes = tileSize * bytesPerPixel;
		const uint32_t layerBytes = tileSize * tileRowBytes;

		texWidth = tileSize, texHeight = tileSize;

		VkDeviceSize imageSize = layerCount * layerBytes;
		uint32_t imageSizeSoFar = 0;

		std::vector<stbi_uc> gridToSlice;
		gridToSlice.resize(imageSize);
		std::vector<stbi_uc> packedLayers;
		uint32_t actualLayerCount = 0;


		for (uint32_t row = 0; row < gridRows; ++row) {
			for (uint32_t col = 0; col < gridCols; ++col) {

				uint32_t indexYstart = row * tileSize;
				uint32_t indexYend = (row + 1) * tileSize;

				uint32_t indexXstart = col * tileSize;
				uint32_t indexXend = (col + 1) * tileSize;

				bool found = false;

				for (uint32_t y = indexYstart; y < indexYend; y++) {
					for (uint32_t x = indexXstart; x < indexXend; x++) {
						auto pixelCoord = (y * 2048 + x) * 4;

						if ((pixels[pixelCoord + 0] == 255) && (pixels[pixelCoord + 1] == 255) && (pixels[pixelCoord + 2] == 255) && (pixels[pixelCoord + 3] == 0)) {
							continue;
						}
						else {
							found = true;
							break;
						}
					}
					if (found) {
						break;
					}
				}

				if (found) {
					texMap[row * 28 + col] = actualLayerCount;
					actualLayerCount++;
					for (uint32_t y = indexYstart; y < indexYend; y++) {
						auto pixelCoord = (y * 2048 + indexXstart) * 4;
						std::memcpy(gridToSlice.data() + imageSizeSoFar, pixels + pixelCoord, tileSize * 4);
						imageSizeSoFar += tileSize * 4;
					}
				}
			}
		}

		stbi_image_free(pixels);

		layerCount = actualLayerCount;
		imageSize = actualLayerCount * layerBytes;

		packedLayers.resize(imageSize);
		std::memcpy(packedLayers.data(), gridToSlice.data(), imageSize);

		uint32_t mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1;

		logMessage(logLevelInfo, "Mip level has been selected as " + std::to_string(mipLevels));
		logMessage(logLevelInfo, "Actual layer count is " + std::to_string(actualLayerCount));

		texture.mipLevel = mipLevels;

		VkImageCreateInfo texImgCI{
			.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
			.imageType = VK_IMAGE_TYPE_2D,
			.format = VK_FORMAT_R8G8B8A8_SRGB,
			.extent = {.width = (uint32_t)tileSize, .height = (uint32_t)tileSize, .depth = 1 },
			.mipLevels = mipLevels,
			.arrayLayers = layerCount,
			.samples = VK_SAMPLE_COUNT_1_BIT,
			.tiling = VK_IMAGE_TILING_OPTIMAL,
			.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
			.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
		};
		VmaAllocationCreateInfo texImageAllocCI{ .usage = VMA_MEMORY_USAGE_AUTO };
		chk(vmaCreateImage(allocator, &texImgCI, &texImageAllocCI, &texture.image, &texture.allocation, nullptr), "Failed to allocate memory for the texture image.");

		VkImageViewCreateInfo texViewCI{ .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = texture.image, .viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY, .format = texImgCI.format, .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = mipLevels, .layerCount = layerCount } };
		chk(vkCreateImageView(device, &texViewCI, nullptr, &texture.view), "Failed to allocate memory for the texture image view.");

		VkBuffer imgSrcBuffer{};
		VmaAllocation imgSrcAllocation{};
		VkBufferCreateInfo imgSrcBufferCI{
			.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
			.size = (uint32_t)imageSize,
			.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT
		};
		VmaAllocationCreateInfo imgSrcAllocCI{
			.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
			.usage = VMA_MEMORY_USAGE_AUTO };
		VmaAllocationInfo imgSrcAllocInfo{};
		chk(vmaCreateBuffer(allocator, &imgSrcBufferCI, &imgSrcAllocCI, &imgSrcBuffer, &imgSrcAllocation, &imgSrcAllocInfo), "Failed to create buffer for texture.");
		memcpy(imgSrcAllocInfo.pMappedData, packedLayers.data(), imageSize);
		VkFenceCreateInfo fenceOneTimeCI{ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
		VkFence fenceOneTime{};
		chk(vkCreateFence(device, &fenceOneTimeCI, nullptr, &fenceOneTime), "Failed to create Fence.");
		VkCommandBuffer cbOneTime{};
		VkCommandBufferAllocateInfo cbOneTimeAI{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = commandPool,
			.commandBufferCount = 1
		};
		chk(vkAllocateCommandBuffers(device, &cbOneTimeAI, &cbOneTime), "Failed to allocate command buffer.");
		VkCommandBufferBeginInfo cbOneTimeBI{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
			.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
		};
		chk(vkBeginCommandBuffer(cbOneTime, &cbOneTimeBI), "Failed to begin command buffer.");
		VkImageMemoryBarrier2 barrierTexImage{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.srcStageMask = VK_PIPELINE_STAGE_2_NONE,
			.srcAccessMask = VK_ACCESS_2_NONE,
			.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
			.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
			.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
			.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			.image = texture.image,
			.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = mipLevels, .layerCount = layerCount }
		};
		VkDependencyInfo barrierTexInfo{
			.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers = &barrierTexImage
		};
		vkCmdPipelineBarrier2(cbOneTime, &barrierTexInfo);

		VkBufferImageCopy copyRegion{
			.bufferOffset = 0,
			.bufferRowLength = 0,
			.bufferImageHeight = 0,
			.imageSubresource = {
				.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
				.mipLevel = 0,
				.baseArrayLayer = 0,
				.layerCount = layerCount
			},
			.imageOffset = { 0, 0, 0 },
			.imageExtent = {
				.width = tileSize,
				.height = tileSize,
			.depth = 1
			}
		};

		vkCmdCopyBufferToImage(cbOneTime, imgSrcBuffer, texture.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);

		VkImageMemoryBarrier2 mipBarrier{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.image = texture.image,
			.subresourceRange = {
				.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
				.baseMipLevel = 0,
				.levelCount = 1,
				.layerCount = layerCount
			}
		};
		VkDependencyInfo mipDepInfo{
			.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers = &mipBarrier
		};

		int32_t mipWidth = texWidth;
		int32_t mipHeight = texHeight;

		for (uint32_t i = 1; i < mipLevels; i++) {
			mipBarrier.subresourceRange.baseMipLevel = i - 1;
			mipBarrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			mipBarrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
			mipBarrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
			mipBarrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
			mipBarrier.dstStageMask = VK_PIPELINE_STAGE_2_BLIT_BIT;
			mipBarrier.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
			vkCmdPipelineBarrier2(cbOneTime, &mipDepInfo);

			VkImageBlit2 blit{
				.sType = VK_STRUCTURE_TYPE_IMAGE_BLIT_2,
				.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, i - 1, 0, layerCount },
				.srcOffsets = { { 0, 0, 0 }, { mipWidth, mipHeight, 1 } },
				.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, i, 0,layerCount },
				.dstOffsets = { { 0, 0, 0 }, { mipWidth > 1 ? mipWidth / 2 : 1, mipHeight > 1 ? mipHeight / 2 : 1, 1 } }
			};
			VkBlitImageInfo2 blitInfo{
				.sType = VK_STRUCTURE_TYPE_BLIT_IMAGE_INFO_2,
				.srcImage = texture.image,
				.srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
				.dstImage = texture.image,
				.dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
				.regionCount = 1,
				.pRegions = &blit,
				.filter = VK_FILTER_LINEAR
			};
			vkCmdBlitImage2(cbOneTime, &blitInfo);

			mipBarrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
			mipBarrier.newLayout = VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL;
			mipBarrier.srcStageMask = VK_PIPELINE_STAGE_2_BLIT_BIT;
			mipBarrier.srcAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
			mipBarrier.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
			mipBarrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
			vkCmdPipelineBarrier2(cbOneTime, &mipDepInfo);

			if (mipWidth > 1) mipWidth /= 2;
			if (mipHeight > 1) mipHeight /= 2;
		}

		mipBarrier.subresourceRange.baseMipLevel = mipLevels - 1;
		mipBarrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		mipBarrier.newLayout = VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL;
		mipBarrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
		mipBarrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
		mipBarrier.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
		mipBarrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
		vkCmdPipelineBarrier2(cbOneTime, &mipDepInfo);
		chk(vkEndCommandBuffer(cbOneTime), "Failed to end command buffer for texture reading.");

		VkCommandBufferSubmitInfo cbOneTimeSubmitInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
			.commandBuffer = cbOneTime
		};
		VkSubmitInfo2 oneTimeSI{
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
			.commandBufferInfoCount = 1,
			.pCommandBufferInfos = &cbOneTimeSubmitInfo
		};
		chk(vkQueueSubmit2(queue, 1, &oneTimeSI, fenceOneTime), "Failed to submit queue for texture reading.");
		chk(vkWaitForFences(device, 1, &fenceOneTime, VK_TRUE, UINT64_MAX), "Failed to wait for fence for texture reading.");
		vkDestroyFence(device, fenceOneTime, nullptr);
		vmaDestroyBuffer(allocator, imgSrcBuffer, imgSrcAllocation);
		vkFreeCommandBuffers(device, commandPool, 1, &cbOneTime);
		// Sampler
		VkSamplerCreateInfo samplerCI{
			.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
			.magFilter = VK_FILTER_LINEAR,
			.minFilter = VK_FILTER_LINEAR,
			.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
			.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.mipLodBias = 0.0f,
			.anisotropyEnable = VK_TRUE,
			.maxAnisotropy = 16.0f,
			.minLod = 0.0f,
			.maxLod = 4.0f //static_cast<float>(mipLevels),
		};
		chk(vkCreateSampler(device, &samplerCI, nullptr, &texture.sampler), "Failed to end command buffer for texture reading.");

		VkDescriptorImageInfo textureDescriptor{
			.sampler = texture.sampler,
			.imageView = texture.view,
			.imageLayout = VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL
		};

		VkDescriptorBindingFlags descVariableFlag{ VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT };
		VkDescriptorSetLayoutBindingFlagsCreateInfo descBindingFlags{ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO, .bindingCount = 1, .pBindingFlags = &descVariableFlag };
		VkDescriptorSetLayoutBinding descLayoutBindingTex{ .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT };
		VkDescriptorSetLayoutCreateInfo descLayoutTexCI{ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .pNext = &descBindingFlags, .bindingCount = 1, .pBindings = &descLayoutBindingTex };
		chk(vkCreateDescriptorSetLayout(device, &descLayoutTexCI, nullptr, &descriptorSetLayoutTex), "Failed to create desript set layout");
		VkDescriptorPoolSize poolSize{ .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1 };
		VkDescriptorPoolCreateInfo descPoolCI{ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &poolSize };
		chk(vkCreateDescriptorPool(device, &descPoolCI, nullptr, &descriptorPool), "Failed to create descriptor set pool.");
		uint32_t variableDescCount{ 1 };
		VkDescriptorSetVariableDescriptorCountAllocateInfo variableDescCountAI{ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO_EXT, .descriptorSetCount = 1, .pDescriptorCounts = &variableDescCount };
		VkDescriptorSetAllocateInfo texDescSetAlloc{ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .pNext = &variableDescCountAI, .descriptorPool = descriptorPool, .descriptorSetCount = 1, .pSetLayouts = &descriptorSetLayoutTex };
		chk(vkAllocateDescriptorSets(device, &texDescSetAlloc, &descriptorSetTex), "Faile to allocate descriptor sets.");
		VkWriteDescriptorSet writeDescSet{ .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = descriptorSetTex, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &textureDescriptor };
		vkUpdateDescriptorSets(device, 1, &writeDescSet, 0, nullptr);

	}

	// Mesh data
	tinyobj::attrib_t attrib;
	std::vector<tinyobj::shape_t> shapes;
	std::vector<tinyobj::material_t> materials;
	std::string warn;
	std::string err;
	chk(tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, "assets/utah_teapot2.obj", nullptr, true), "Failed to load object");

	unsigned long long indexCount = 0;
	for (const auto& shape : shapes) {
		indexCount += shape.mesh.indices.size();
	}
	indexCountDynamic = { indexCount };
	// Load vertex and index data
	for (const auto& shape : shapes) {
		for (auto& index : shape.mesh.indices) {
			Vertex v{
				.pos = { attrib.vertices[index.vertex_index * 3], -attrib.vertices[index.vertex_index * 3 + 1], attrib.vertices[index.vertex_index * 3 + 2] },
				.normal = { attrib.normals[index.normal_index * 3], -attrib.normals[index.normal_index * 3 + 1], attrib.normals[index.normal_index * 3 + 2] },
				.uv = { attrib.texcoords[index.texcoord_index * 2], 1.0 - attrib.texcoords[index.texcoord_index * 2 + 1] }
			};
			verticesDynamic.push_back(v);
			indicesDynamic.push_back(indicesDynamic.size());
		}
	}

	struct MeshCacheHeader {
		uint64_t vertexCount;
		uint64_t indexCount;
	};

	std::ifstream sMeshFile{ "assets/rungholt.bin", std::ios::in | std::ios::binary };
	if (sMeshFile) {
		MeshCacheHeader header{};
		sMeshFile.read(reinterpret_cast<char*>(&header), sizeof(header));

		verticesStatic.resize(header.vertexCount);
		indicesStatic.resize(header.indexCount);

		indexCountStatic = { header.indexCount };

		sMeshFile.read(reinterpret_cast<char*>(verticesStatic.data()), header.vertexCount * sizeof(Vertex));
		sMeshFile.read(reinterpret_cast<char*>(indicesStatic.data()), header.indexCount * sizeof(uint32_t));
		sMeshFile.close();
	}
	else {
		logMessage(logLevelInfo, "Failed to read file from path 'assets/rungholt.bin'. Creating file from source wave file.");

		chk(tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, "assets/rungholt.obj", nullptr, true), "Failed to load object");

		indexCount = 0;
		for (const auto& shape : shapes) {
			indexCount += shape.mesh.indices.size();
		}
		indexCountStatic = { indexCount };
		// Load vertex and index data
		verticesStatic.reserve(attrib.vertices.size() / 3);
		indicesStatic.reserve(indexCountStatic);

		std::vector<Vertex> triangle(3);
		int triCount = 0;

		float ratio = 72.0f / (2048.0f);

		for (const auto& shape : shapes) {

			for (auto& index : shape.mesh.indices) {	

				Vertex v{
				.pos = { attrib.vertices[index.vertex_index * 3], -attrib.vertices[index.vertex_index * 3 + 1], attrib.vertices[index.vertex_index * 3 + 2] },
				.normal = { attrib.normals[index.normal_index * 3], -attrib.normals[index.normal_index * 3 + 1], attrib.normals[index.normal_index * 3 + 2] },
				.uv = { attrib.texcoords[index.texcoord_index * 2], 1.0f - attrib.texcoords[index.texcoord_index * 2 + 1] },
				.texIndex = 0,
				};

				triangle[triCount++] = v;

				if (triCount == 3) {

					float minU = std::min({ triangle[0].uv[0], triangle[1].uv[0], triangle[2].uv[0] });
					float minV = std::min({ triangle[0].uv[1], triangle[1].uv[1], triangle[2].uv[1] });

					int rawCol = static_cast<int>(std::floor((minU + 1e-4f) / ratio));
					int rawRow = static_cast<int>(std::floor((minV + 1e-4f) / ratio));
					uint32_t col = static_cast<uint32_t>(std::clamp(rawCol, 0, 27));
					uint32_t row = static_cast<uint32_t>(std::clamp(rawRow, 0, 27));

					uint32_t packedLayer = texMap[row * 28 + col];

					for (int indexVert = 0; indexVert < 3; indexVert++) {
						// Then for each of the 3 vertices in that triangle:
						triangle[indexVert].uv[0] = (triangle[indexVert].uv[0] / ratio) - static_cast<float>(col); // Cleanly stays in [0.0, 1.0]
						triangle[indexVert].uv[1] = (triangle[indexVert].uv[1] / ratio) - static_cast<float>(row); // Cleanly stays in [0.0, 1.0]
						triangle[indexVert].texIndex = packedLayer;

						verticesStatic.push_back(triangle[indexVert]);
						indicesStatic.push_back(indicesStatic.size());
					}

					triCount = (triCount) % 3;
				}
			}
		}

		std::ofstream out("assets/rungholt.bin", std::ios::out | std::ios::binary);
		if (!out) {
			logMessage(logLevelError, "Failed to create file from path 'assets/rungholt.bin'.");
			throw std::runtime_error("Failed to create asset bin file.");
		};

		MeshCacheHeader header{
			.vertexCount = verticesStatic.size(),
			.indexCount = indicesStatic.size()
		};

		out.write(reinterpret_cast<const char*>(&header), sizeof(header));
		out.write(reinterpret_cast<const char*>(verticesStatic.data()), header.vertexCount * sizeof(Vertex));
		out.write(reinterpret_cast<const char*>(indicesStatic.data()), header.indexCount * sizeof(uint32_t));
		out.close();
	}

	// Static Vertex buffer
	VkDeviceSize vStaticBufSize{ sizeof(Vertex) * verticesStatic.size() };
	VkDeviceSize iStaticBufSize{ sizeof(uint32_t) * indicesStatic.size() };
	VkBufferCreateInfo stagingBufferCI{
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.size = vStaticBufSize + iStaticBufSize,
		.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT
	};
	VmaAllocationCreateInfo stagingBufferAllocCI{
	.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
	.usage = VMA_MEMORY_USAGE_AUTO
	};

	VkBuffer stagingBuffer{};
	VmaAllocation stagingAlloc{};
	VmaAllocationInfo stagingAllocInfo{};
	chk(vmaCreateBuffer(allocator, &stagingBufferCI, &stagingBufferAllocCI, &stagingBuffer, &stagingAlloc, &stagingAllocInfo), "Failed to allocate staging buffer");

	memcpy(stagingAllocInfo.pMappedData, verticesStatic.data(), vStaticBufSize);
	memcpy(static_cast<char*>(stagingAllocInfo.pMappedData) + vStaticBufSize, indicesStatic.data(), iStaticBufSize);
	vmaFlushAllocation(allocator, stagingAlloc, 0, VK_WHOLE_SIZE);

	VkBufferCreateInfo bufferCI{
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.size = vStaticBufSize + iStaticBufSize,
		.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
	};
	VmaAllocationCreateInfo vBufferAllocCI{
	.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE
	};
	chk(vmaCreateBuffer(allocator, &bufferCI, &vBufferAllocCI, &vStaticBuffer, &vStaticBufferAllocation, nullptr), "Failed to allocate vertex and index buffer");

	{
		VkCommandBufferAllocateInfo cmdAllocInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = commandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1
		};

		VkCommandBuffer copyCmd{};
		chk(vkAllocateCommandBuffers(device, &cmdAllocInfo, &copyCmd), "Failed to allocate copy command buffer");

		VkCommandBufferBeginInfo beginInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
			.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
		};
		chk(vkBeginCommandBuffer(copyCmd, &beginInfo), "Failed to begin copy command buffer");

		VkBufferCopy copyRegion{
			.srcOffset = 0,
			.dstOffset = 0,
			.size = vStaticBufSize + iStaticBufSize
		};
		vkCmdCopyBuffer(copyCmd, stagingBuffer, vStaticBuffer, 1, &copyRegion);

		chk(vkEndCommandBuffer(copyCmd), "Failed to end copy command buffer");

		VkSubmitInfo submitInfo{
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
			.commandBufferCount = 1,
			.pCommandBuffers = &copyCmd
		};
		chk(vkQueueSubmit(queue, 1, &submitInfo, VK_NULL_HANDLE), "Failed to submit copy command buffer");
		chk(vkQueueWaitIdle(queue), "Failed waiting for copy queue");

		vkFreeCommandBuffers(device, commandPool, 1, &copyCmd);
		vmaDestroyBuffer(allocator, stagingBuffer, stagingAlloc);
	}

	// Dynamic Vertex buffer 
	VkDeviceSize vDynamicBufferSize{ sizeof(Vertex) * verticesDynamic.size() };
	VkDeviceSize iDynamicBufSize{ sizeof(uint32_t) * indicesDynamic.size() };
	VkBufferCreateInfo dynamicbufferCI{
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.size = vDynamicBufferSize + iDynamicBufSize,
		.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT
	};
	VmaAllocationCreateInfo dynamicvBufferAllocCI{
	.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
	.usage = VMA_MEMORY_USAGE_AUTO
	};
	VmaAllocationInfo dynamicvBufferAllocInfo{};
	chk(vmaCreateBuffer(allocator, &dynamicbufferCI, &dynamicvBufferAllocCI, &vDynamicBuffer, &vDynamicBufferAllocation, &dynamicvBufferAllocInfo), "Failed to allocate vertex and index buffer");

	memcpy(dynamicvBufferAllocInfo.pMappedData, verticesDynamic.data(), vDynamicBufferSize);
	memcpy(((char*)dynamicvBufferAllocInfo.pMappedData) + vDynamicBufferSize, indicesDynamic.data(), iDynamicBufSize);

	// Shader buffers
	for (auto i = 0; i < maxFramesInFlight; i++) {
		VkBufferCreateInfo uBufferCI{
			.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
			.size = sizeof(ShaderData),
			.usage = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT
		};
		VmaAllocationCreateInfo uBufferAllocCI{
			.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
			.usage = VMA_MEMORY_USAGE_AUTO
		};

		chk(vmaCreateBuffer(allocator, &uBufferCI, &uBufferAllocCI, &shaderDataBuffers[i].buffer, &shaderDataBuffers[i].allocation, &shaderDataBuffers[i].allocationInfo), "Failed to allocate shader data buffer");

		VkBufferDeviceAddressInfo uBufferBdaInfo{
			.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
			.buffer = shaderDataBuffers[i].buffer
		};
		shaderDataBuffers[i].deviceAddress = vkGetBufferDeviceAddress(device, &uBufferBdaInfo);
	}

	// Syncronization

	semaphoreCI = {
	.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
	};

	VkFenceCreateInfo fenceCI{
		.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
		.flags = VK_FENCE_CREATE_SIGNALED_BIT
	};
	for (auto i = 0; i < maxFramesInFlight; i++) {
		chk(vkCreateFence(device, &fenceCI, nullptr, &fences[i]), "Failed to create Fence for frames in flight");
		chk(vkCreateSemaphore(device, &semaphoreCI, nullptr, &imageAcquiredSemaphores[i]), "Failed to create Semaphore for frames in flight");
	}
	renderCompleteSemaphores.resize(swapchainImages.size());
	for (auto& semaphore : renderCompleteSemaphores) {
		chk(vkCreateSemaphore(device, &semaphoreCI, nullptr, &semaphore), "Failed to create Fence for swapchains");
	}

	// Loading Shaders
	std::string slangShaderCode;
	std::ifstream shaderFile{ "shaders/shader.slang" };
	if (shaderFile.is_open()) {
		std::stringstream buffer;
		buffer << shaderFile.rdbuf();
		slangShaderCode = buffer.str();
		shaderFile.close();
	}
	else {
		logMessage(logLevelError, "Failed to read file from path 'shaders/shader.slang'");
		throw std::runtime_error("Shader file not found");
	}

	Slang::ComPtr<slang::IGlobalSession> slangGlobalSession;
	slang::createGlobalSession(slangGlobalSession.writeRef());

	auto slangTargets{ std::to_array<slang::TargetDesc>({ {
		.format{SLANG_SPIRV},
		.profile{slangGlobalSession->findProfile("spirv_1_6")}
	} }) };
	auto slangOptions{ std::to_array<slang::CompilerOptionEntry>({ {
		slang::CompilerOptionName::EmitSpirvDirectly,
		{slang::CompilerOptionValueKind::Int, 1}
	} }) };
	slang::SessionDesc slangSessionDesc{
		.targets{slangTargets.data()},
		.targetCount{SlangInt(slangTargets.size())},
		.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR,
		.compilerOptionEntries{slangOptions.data()},
		.compilerOptionEntryCount{uint32_t(slangOptions.size())}
	};
	Slang::ComPtr<slang::ISession> slangSession;
	slangGlobalSession->createSession(slangSessionDesc, slangSession.writeRef());

	Slang::ComPtr<slang::IBlob> diagnosticsBlob;

	std::string moduleName = "seraphEngine_SlangShaderModule" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());

	Slang::ComPtr<slang::IModule> slangModule{
		slangSession->loadModuleFromSourceString(moduleName.c_str(), "shaders/shader.slang", slangShaderCode.c_str(), diagnosticsBlob.writeRef())
	};

	if (!slangModule) {
		if (diagnosticsBlob) {
			std::string errText = "Slang Error: " + std::string((const char*)diagnosticsBlob->getBufferPointer());
			logMessage(logLevelError, errText);
			throw std::runtime_error(errText);
		}
		else {
			logMessage(logLevelError, "Slang Error: Failed to open or parse shader file (Path might be incorrect).");
			throw std::runtime_error("Slang Error: Failed to open or parse shader file (Path might be incorrect).");
		}
		return; // Stop here before dereferencing a nullptr!
	}

	Slang::ComPtr<ISlangBlob> spirv;
	slangModule->getTargetCode(0, spirv.writeRef());

	VkShaderModuleCreateInfo shaderModuleCI{
		.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
		.codeSize = spirv->getBufferSize(),
		.pCode = (uint32_t*)spirv->getBufferPointer()
	};
	shaderModule = {};
	chk(vkCreateShaderModule(device, &shaderModuleCI, nullptr, &shaderModule), "Failed to create shader module");

	// Push constants
	VkPushConstantRange pushConstantRange{
		.stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
		.size = sizeof(VkDeviceAddress)
	};

	// Create Graphics Pipeline
	VkPipelineLayoutCreateInfo pipelineLayoutCI{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = 1,
		.pSetLayouts = &descriptorSetLayoutTex,
		.pushConstantRangeCount = 1,
		.pPushConstantRanges = &pushConstantRange
	};
	chk(vkCreatePipelineLayout(device, &pipelineLayoutCI, nullptr, &pipelineLayout), "Failed to create pipeline layout");

	VkVertexInputBindingDescription vertexBinding{
		.binding = 0,
		.stride = sizeof(Vertex),
		.inputRate = VK_VERTEX_INPUT_RATE_VERTEX
	};

	std::vector<VkVertexInputAttributeDescription> vertexAttributes{
		{.location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT },
		{.location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(Vertex, normal) },
		{.location = 2, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(Vertex, uv) },
		{.location = 3, .binding = 0, .format = VK_FORMAT_R32_UINT, .offset = offsetof(Vertex, texIndex)},
	};

	VkPipelineVertexInputStateCreateInfo vertexInputState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = 1,
		.pVertexBindingDescriptions = &vertexBinding,
		.vertexAttributeDescriptionCount = static_cast<uint32_t>(vertexAttributes.size()),
		.pVertexAttributeDescriptions = vertexAttributes.data(),
	};

	VkPipelineInputAssemblyStateCreateInfo inputAssemblyState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST
	};

	std::vector<VkPipelineShaderStageCreateInfo> shaderStages{
		{.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		 .stage = VK_SHADER_STAGE_VERTEX_BIT,
		 .module = shaderModule, .pName = "main"},
		{.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		 .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
		 .module = shaderModule, .pName = "main" }
	};

	VkPipelineViewportStateCreateInfo viewportState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.scissorCount = 1
	};

	std::vector<VkDynamicState> dynamicStates{ VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
	VkPipelineDynamicStateCreateInfo dynamicState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = 2,
		.pDynamicStates = dynamicStates.data()
	};

	VkPipelineDepthStencilStateCreateInfo depthStencilState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
		.depthTestEnable = VK_TRUE,
		.depthWriteEnable = VK_TRUE,
		.depthCompareOp = VK_COMPARE_OP_GREATER
	};

	VkPipelineRenderingCreateInfo renderingCI{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &imageFormat,
		.depthAttachmentFormat = depthFormat
	};

	VkPipelineColorBlendAttachmentState blendAttachment{
		.colorWriteMask = 0xF
	};
	VkPipelineColorBlendStateCreateInfo colorBlendState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.attachmentCount = 1,
		.pAttachments = &blendAttachment
	};
	VkPipelineRasterizationStateCreateInfo rasterizationState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_BACK_BIT,
		.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
		.lineWidth = 1.0f,
	};
	VkPipelineMultisampleStateCreateInfo multisampleState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_4_BIT,
		.sampleShadingEnable = VK_TRUE,
		.minSampleShading = 1.0f,
		.alphaToCoverageEnable = VK_TRUE,
	};

	VkGraphicsPipelineCreateInfo pipelineCI{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &renderingCI,
		.stageCount = 2,
		.pStages = shaderStages.data(),
		.pVertexInputState = &vertexInputState,
		.pInputAssemblyState = &inputAssemblyState,
		.pViewportState = &viewportState,
		.pRasterizationState = &rasterizationState,
		.pMultisampleState = &multisampleState,
		.pDepthStencilState = &depthStencilState,
		.pColorBlendState = &colorBlendState,
		.pDynamicState = &dynamicState,
		.layout = pipelineLayout
	};
	chk(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineCI, nullptr, &pipeline), "Failed to create graphics pipeline");

}

VulkanRenderer::~VulkanRenderer() {

	chk(vkDeviceWaitIdle(device), "Failed to wait for device to go idle while deconstructing graphics object");
	for (auto i = 0; i < maxFramesInFlight; i++) {
		vkDestroyFence(device, fences[i], nullptr);
		vkDestroySemaphore(device, imageAcquiredSemaphores[i], nullptr);
		vmaDestroyBuffer(allocator, shaderDataBuffers[i].buffer, shaderDataBuffers[i].allocation);
	}
	for (auto i = 0; i < renderCompleteSemaphores.size(); i++) {
		vkDestroySemaphore(device, renderCompleteSemaphores[i], nullptr);
	}
	vmaDestroyImage(allocator, depthImage, depthImageAllocation);
	vkDestroyImageView(device, depthImageView, nullptr);
	vmaDestroyImage(allocator, multisampledImage, multisampledImageAllocation);
	vkDestroyImageView(device, multisampledImageView, nullptr);
	for (auto i = 0; i < swapchainImageViews.size(); i++) {
		vkDestroyImageView(device, swapchainImageViews[i], nullptr);
	}
	vmaDestroyBuffer(allocator, vDynamicBuffer, vDynamicBufferAllocation);
	vmaDestroyBuffer(allocator, vStaticBuffer, vStaticBufferAllocation);
	vkDestroyImageView(device, texture.view, nullptr);
	vkDestroySampler(device, texture.sampler, nullptr);
	vmaDestroyImage(allocator, texture.image, texture.allocation);
	vkDestroyDescriptorSetLayout(device, descriptorSetLayoutTex, nullptr);
	vkDestroyDescriptorPool(device, descriptorPool, nullptr);
	vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
	vkDestroyPipeline(device, pipeline, nullptr);
	vkDestroySwapchainKHR(device, swapchain, nullptr);
	vkDestroySurfaceKHR(instance, surface, nullptr);
	vkDestroyCommandPool(device, commandPool, nullptr);
	vkDestroyShaderModule(device, shaderModule, nullptr);
	vmaDestroyAllocator(allocator);
	SDL_DestroyWindow(window);
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
	SDL_Quit();
	vkDestroyDevice(device, nullptr);
	vkDestroyInstance(instance, nullptr);
}

void VulkanRenderer::initialise() {
	if (initialised) {
		throw std::runtime_error("Trying to Initialise VulkanRenderer when its already initialised");
	}
	initialised = true;

};

bool VulkanRenderer::isRunning() { return false; };

void VulkanRenderer::BeginFrame(glm::vec3 camPos, float pitch, float yaw) {
	// Wait on fence
	chk(vkWaitForFences(device, 1, &fences[frameIndex], true, UINT64_MAX), "Failed when waiting for frame fences");
	chk(vkResetFences(device, 1, &fences[frameIndex]), "Failed to reset frame fences");

	// Acquire next image
	chkSwapchain(vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, imageAcquiredSemaphores[frameIndex], VK_NULL_HANDLE, &imageIndex), "Failed to aquire next swapchain image");

	// Update shader data
	shaderData.projection = glm::perspectiveRH_ZO(glm::radians(45.0f), (float)windowWidth / (float)windowHeight, 10000.0f, 0.01f);
	glm::mat4 view = glm::mat4(1.0f);
	view = glm::rotate(view, glm::radians(pitch), glm::vec3(1.0f, 0.0f, 0.0f));
	view = glm::rotate(view, glm::radians(yaw), glm::vec3(0.0f, 1.0f, 0.0f));
	view = glm::translate(view, camPos);
	shaderData.camPos = camPos;
	shaderData.view = view;

	float terrainScale = 10.0f;
	shaderData.model[0] = glm::scale(glm::mat4(1.0f), glm::vec3(terrainScale));
	shaderData.isTextured[0] = 0;

	for (auto i = 0; i < 3; i++) {
		auto instancePos = glm::vec3((float)(i - 1) * 7.0f, 0.0f, -20.0f);
		shaderData.model[i + 1] = glm::translate(glm::mat4(1.0f), instancePos) * glm::mat4_cast(glm::quat(objectRotations[i]));
		shaderData.isTextured[i + 1] = -1;
	}

	memcpy(shaderDataBuffers[frameIndex].allocationInfo.pMappedData, &shaderData, sizeof(ShaderData));
};

void VulkanRenderer::Draw() {
	// Record command buffer
	auto cb = commandBuffers[frameIndex];
	chk(vkResetCommandBuffer(cb, 0), "Failed to reset Command Buffer for Draw");
	VkCommandBufferBeginInfo cbBI{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
	};
	chk(vkBeginCommandBuffer(cb, &cbBI), "Faied to begin Command buffer for Draw");
	std::array<VkImageMemoryBarrier2, 3> outputBarriers{
		VkImageMemoryBarrier2{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			.srcAccessMask = 0,
			.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
			.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
			.newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
			.image = swapchainImages[imageIndex],
			.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
		},
		VkImageMemoryBarrier2{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			.srcAccessMask = 0,
			.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
			.newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
			.image = multisampledImage,
			.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
		},
		VkImageMemoryBarrier2{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.srcStageMask = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
			.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			.dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,
			.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
			.newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
			.image = depthImage,
			.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT, .levelCount = 1, .layerCount = 1 }
		}
	};
	VkDependencyInfo barrierDependencyInfo{
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.imageMemoryBarrierCount = 3,
		.pImageMemoryBarriers = outputBarriers.data()
	};
	vkCmdPipelineBarrier2(cb, &barrierDependencyInfo);

	VkRenderingAttachmentInfo colorAttachmentInfo{
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = multisampledImageView,
		.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
		.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT,
		.resolveImageView = swapchainImageViews[imageIndex],
		.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
		.clearValue{.color{ 0.2f, 0.2f, 0.8f, 1.0f }}
	};
	VkRenderingAttachmentInfo depthAttachmentInfo{
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = depthImageView,
		.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
		.clearValue = {.depthStencil = {0.0f,  0}}
	};

	VkRenderingInfo renderingInfo{
		.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea{.extent{.width = static_cast<uint32_t>(windowWidth), .height = static_cast<uint32_t>(windowHeight) }},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &colorAttachmentInfo,
		.pDepthAttachment = &depthAttachmentInfo
	};
	vkCmdBeginRendering(cb, &renderingInfo);

	VkViewport vp{
	.width = static_cast<float>(windowWidth),
	.height = static_cast<float>(windowHeight),
	.minDepth = 0.0f,
	.maxDepth = 1.0f
	};
	vkCmdSetViewport(cb, 0, 1, &vp);
	VkRect2D scissor{ .extent{.width = static_cast<uint32_t>(windowWidth), .height = static_cast<uint32_t>(windowHeight) } };
	vkCmdSetScissor(cb, 0, 1, &scissor);

	VkDeviceSize vStaticBufSize{ sizeof(Vertex) * verticesStatic.size() };
	VkDeviceSize vDynamicBufSize{ sizeof(Vertex) * verticesDynamic.size() };

	vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);

	// static buffer first

	VkDeviceSize vOffset{ 0 };
	vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSetTex, 0, nullptr);
	vkCmdBindVertexBuffers(cb, 0, 1, &vStaticBuffer, &vOffset);
	vkCmdBindIndexBuffer(cb, vStaticBuffer, vStaticBufSize, VK_INDEX_TYPE_UINT32);

	vkCmdPushConstants(cb, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(VkDeviceAddress), &shaderDataBuffers[frameIndex].deviceAddress);

	vkCmdDrawIndexed(cb, indexCountStatic, 1, 0, 0, 0);

	// dynamic buffer after
	VkDeviceSize vDyanmicOffset{ 0 };
	vkCmdBindVertexBuffers(cb, 0, 1, &vDynamicBuffer, &vDyanmicOffset);
	//vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSetTex, 0, nullptr);
	vkCmdBindIndexBuffer(cb, vDynamicBuffer, vDynamicBufSize, VK_INDEX_TYPE_UINT32);

	vkCmdPushConstants(cb, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(VkDeviceAddress), &shaderDataBuffers[frameIndex].deviceAddress);

	vkCmdDrawIndexed(cb, indexCountDynamic, 3, 0, 0, 1);

	vkCmdEndRendering(cb);

	VkImageMemoryBarrier2 barrierPresent{
	.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
	.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
	.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
	.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
	.dstAccessMask = 0,
	.oldLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
	.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
	.image = swapchainImages[imageIndex],
	.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
	};

	VkDependencyInfo barrierPresentDependencyInfo{
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.imageMemoryBarrierCount = 1,
		.pImageMemoryBarriers = &barrierPresent
	};
	vkCmdPipelineBarrier2(cb, &barrierPresentDependencyInfo);

	vkEndCommandBuffer(cb);

	VkSemaphoreSubmitInfo waitSemaphoreInfo{
	.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
	.semaphore = imageAcquiredSemaphores[frameIndex],
	.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
	};
	VkCommandBufferSubmitInfo commandBufferSubmitInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
		.commandBuffer = cb
	};
	VkSemaphoreSubmitInfo signalSemaphoreInfo{
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
		.semaphore = renderCompleteSemaphores[imageIndex],
		.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
	};
	VkSubmitInfo2 submitInfo{
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
		.waitSemaphoreInfoCount = 1,
		.pWaitSemaphoreInfos = &waitSemaphoreInfo,
		.commandBufferInfoCount = 1,
		.pCommandBufferInfos = &commandBufferSubmitInfo,
		.signalSemaphoreInfoCount = 1,
		.pSignalSemaphoreInfos = &signalSemaphoreInfo,
	};

	chk(vkQueueSubmit2(queue, 1, &submitInfo, fences[frameIndex]), "Failed to submit queue");
};

void VulkanRenderer::EndFrame() {
	// Submit command buffer
	frameIndex = (frameIndex + 1) % maxFramesInFlight;

	// Present image
	VkPresentInfoKHR presentInfo{
	.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
	.waitSemaphoreCount = 1,
	.pWaitSemaphores = &renderCompleteSemaphores[imageIndex],
	.swapchainCount = 1,
	.pSwapchains = &swapchain,
	.pImageIndices = &imageIndex
	};
	chkSwapchain(vkQueuePresentKHR(queue, &presentInfo), "Failed to present swaphain in graphics queue");
};

void VulkanRenderer::updateSwapChain(int32_t newWidth, int32_t newHeight) {
	chk(vkDeviceWaitIdle(device), "Device failed to go idle when updating swapchain");
	chk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(devices[deviceIndex], surface, &surfaceCaps), "Failed to get surface capabilities when updating swapchain");

	windowWidth = newWidth, windowHeight = newHeight;

	// recreate swapchain
	swapchainCI.oldSwapchain = swapchain;
	swapchainCI.imageExtent = { .width = static_cast<uint32_t>(windowWidth), .height = static_cast<uint32_t>(windowHeight) };
	chk(vkCreateSwapchainKHR(device, &swapchainCI, nullptr, &swapchain), "Failed to recreate swapchain while updating swapchain");
	for (auto i = 0; i < imageCount; i++) {
		vkDestroyImageView(device, swapchainImageViews[i], nullptr);
	}
	chk(vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr), "Failed to get swapchain image count when updating swapchain");
	swapchainImages.resize(imageCount);
	chk(vkGetSwapchainImagesKHR(device, swapchain, &imageCount, swapchainImages.data()), "Failed to get swapchain image data when updating swapchain");
	swapchainImageViews.resize(imageCount);
	for (auto i = 0; i < imageCount; i++) {
		VkImageViewCreateInfo viewCI{
			.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.image = swapchainImages[i],
			.viewType = VK_IMAGE_VIEW_TYPE_2D,
			.format = imageFormat,
			.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1}
		};
		chk(vkCreateImageView(device, &viewCI, nullptr, &swapchainImageViews[i]), "Failed to recreate swapchain view when updating swapchain");
	}
	for (auto& semaphore : renderCompleteSemaphores) {
		vkDestroySemaphore(device, semaphore, nullptr);
	}
	renderCompleteSemaphores.resize(imageCount);
	for (auto& semaphore : renderCompleteSemaphores) {
		chk(vkCreateSemaphore(device, &semaphoreCI, nullptr, &semaphore), "Failed to recreate swapchain semaphores when updating swapchain.");
	}
	vkDestroySwapchainKHR(device, swapchainCI.oldSwapchain, nullptr);
	
	// recreate depth image
	vkDestroyImageView(device, depthImageView, nullptr);
	vmaDestroyImage(allocator, depthImage, depthImageAllocation);
	depthImageCI.extent = { .width = static_cast<uint32_t>(windowWidth), .height = static_cast<uint32_t>(windowHeight), .depth = 1 };
	VmaAllocationCreateInfo allocCI{
		.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
		.usage = VMA_MEMORY_USAGE_AUTO
	};
	chk(vmaCreateImage(allocator, &depthImageCI, &allocCI, &depthImage, &depthImageAllocation, nullptr), "Failed to allocate depth image when recreating swapchain");
	VkImageViewCreateInfo viewCI{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = depthImage,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = depthFormat,
		.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT, .levelCount = 1, .layerCount = 1 }
	};
	chk(vkCreateImageView(device, &viewCI, nullptr, &depthImageView), "Failed to recreate depth image view when updating swapchain");

	// recreate msaa image
	vkDestroyImageView(device, multisampledImageView, nullptr);
	vmaDestroyImage(allocator, multisampledImage, multisampledImageAllocation);
	multisamplingImageCI.extent = { .width = static_cast<uint32_t>(windowWidth), .height = static_cast<uint32_t>(windowHeight), .depth = 1 };
	VmaAllocationCreateInfo msaaAllocCI{
		.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
		.usage = VMA_MEMORY_USAGE_AUTO
	};
	chk(vmaCreateImage(allocator, &multisamplingImageCI, &msaaAllocCI, &multisampledImage, &multisampledImageAllocation, nullptr), "Failed to allocate msaa image when recreating swapchain");
	VkImageViewCreateInfo msaaViewCI{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = multisampledImage,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = imageFormat,
		.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
	};
	chk(vkCreateImageView(device, &msaaViewCI, nullptr, &multisampledImageView), "Failed to recreate msaa image view when updating swapchain");

};