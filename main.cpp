#include "GlfwGeneral.hpp"

void KeyCallback(GLFWwindow* window, const int key, int scancode, const int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    if (key == GLFW_KEY_F11 && action == GLFW_PRESS) {
        if (glfwGetWindowAttrib(window, GLFW_MAXIMIZED)) {
            glfwRestoreWindow(pWindow);
        } else {
            glfwMaximizeWindow(pWindow);
        }
    }
}

int main() {
    if (!InitWindow({.width = 1280, .height = 720}, false)) {
        return -1;
    }
    glfwSetKeyCallback(pWindow, KeyCallback);
    while (!glfwWindowShouldClose(pWindow)) {
        TitleFps();
        glfwPollEvents();
    }
    TerminateWindow();
    return 0;
}