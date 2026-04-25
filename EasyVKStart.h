#pragma once

// GLM
// #define GLM_FORCE_RADIANS
// GLM 本为是 OpenGL设计的，深度范围为 [-1, 1]，而 Vulkan中这个范围为 [0, 1]
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

// Vulkan SDK
#include <vulkan/vulkan.h>
#include <vulkan/vk_enum_string_helper.h>
