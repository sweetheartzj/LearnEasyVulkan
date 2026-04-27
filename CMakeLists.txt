cmake_minimum_required(VERSION 4.2)
project(EasyVulkan)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(Stb REQUIRED)

add_executable(
        EasyVulkan main.cpp
        EasyVkStart.h
        VkBase.h
        GlfwGeneral.hpp
)
target_link_libraries(
        EasyVulkan PRIVATE
        Vulkan::Vulkan
        glm::glm
        glfw
)
