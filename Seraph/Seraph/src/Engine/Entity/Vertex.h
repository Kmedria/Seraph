#pragma once
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include "CommonIncludes.h"
#include <array>

struct Vec3 {
	float x = 0, y = 0, z = 0;

	float& operator[](int index) {

		switch (index) {
		case 0:
			return x;
		case 1:
			return y;
		case 2:
			return z;
		default:
			throwError("Tried to access out of vector length", logLevelError);
		}
	}

	Vec3& operator+=(const Vec3& rhs) {
		x += rhs.x;
		y += rhs.y;
		z += rhs.z;
		return *this;
	}

	Vec3 operator+(const Vec3& rhs) {
		Vec3 temp = { x, y, z };
		temp += rhs;
		return temp;
	}

	Vec3 operator-(const Vec3& rhs) {
		Vec3 temp = -rhs;
		Vec3 tempThis = { x, y, z };
		tempThis += temp;
		return tempThis;
	}

	Vec3 operator-() const {
		Vec3 temp = { -x, -y, -z };
		return temp;
	}

	static Vec3 cross(const Vec3& lhs, const Vec3& rhs) {
		Vec3 temp = { lhs.y * rhs.z - lhs.z * rhs.y, lhs.z * rhs.x - lhs.x * rhs.z, lhs.x * rhs.y - lhs.y * rhs.x };
		return temp;
	}

	static float dot(const Vec3& lhs, const Vec3 rhs) {
		return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
	}

	float abs() const {
		return sqrt(x * x + y * y + z * z);
	}

};

Vec3 operator*(double scale, Vec3& rhs);
Vec3 operator/(Vec3& lhs, double scale);
Vec3& operator/=(Vec3& lhs, double scale);

struct Vec4_UByte {
	uint8_t x = 0, y = 0, z = 0, a= 0;

	uint8_t& operator[](int index) {

		switch (index) {
		case 0:
			return x;
		case 1:
			return y;
		case 2:
			return z;
		case 3:
			return a;
		default:
			throwError("Tried to access out of vector length", logLevelError);
		}
	}

	Vec4_UByte& operator+=(const Vec4_UByte& rhs) {
		x += rhs.x;
		y += rhs.y;
		z += rhs.z;
		a += rhs.a;
		return *this;
	}

	Vec4_UByte operator+(const Vec4_UByte& rhs) {
		Vec4_UByte temp = { x, y, z, a };
		temp += rhs;
		return temp;
	}

	Vec4_UByte& operator-(const Vec4_UByte& rhs) {
		Vec4_UByte temp = -rhs;
		*this += temp;
		return *this;
	}

	Vec4_UByte operator-() const {
		Vec4_UByte temp = { -x, -y, -z };
		return temp;
	}
};

Vec4_UByte operator*(double scale, Vec4_UByte& rhs);
Vec4_UByte operator/(Vec4_UByte& lhs, double scale);
Vec4_UByte& operator/=(Vec4_UByte& lhs, double scale);


struct Vertex {
	Vec3 pos;
	Vec3 normal;
	Vec4_UByte color;

	static VkVertexInputBindingDescription getBindingDescription() {
		VkVertexInputBindingDescription bindingDescription{};
		bindingDescription.binding = 0;
		bindingDescription.stride = sizeof(Vertex);
		bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

		return bindingDescription;
	}

	static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions() {
		std::array<VkVertexInputAttributeDescription, 3> attributeDescriptions{};

		attributeDescriptions[0].binding = 0;
		attributeDescriptions[0].location = 0;
		attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
		attributeDescriptions[0].offset = offsetof(Vertex, pos);

		attributeDescriptions[1].binding = 0;
		attributeDescriptions[1].location = 1;
		attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
		attributeDescriptions[1].offset = offsetof(Vertex, normal);

		attributeDescriptions[2].binding = 0;
		attributeDescriptions[2].location = 2;
		attributeDescriptions[2].format = VK_FORMAT_R32_UINT;
		attributeDescriptions[2].offset = offsetof(Vertex, color);

		return attributeDescriptions;
	}
};