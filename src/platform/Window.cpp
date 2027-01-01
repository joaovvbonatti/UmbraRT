#include "platform/Window.h"

#include <cstdlib>

#include "glad/gl.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

Window::Window(int width, int height) : width(width), height(height) {
    if (!glfwInit())
        std::exit(1);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // On Wayland the window icon comes from the .desktop entry matching this id;
    // glfwSetWindowIcon below is a no-op there (X11/Windows/macOS only).
    glfwWindowHintString(GLFW_WAYLAND_APP_ID, "UmbraRT");
    glfwWindowHintString(GLFW_X11_CLASS_NAME, "UmbraRT");

    handle = glfwCreateWindow(width, height, "UmbraRT", nullptr, nullptr);
    if (handle == nullptr)
        std::exit(1);

    int iconWidth = 0, iconHeight = 0, iconChannels = 0;
    if (auto* iconPixels = stbi_load("assets/umbrart-icon.png", &iconWidth, &iconHeight, &iconChannels, 4)) {
        GLFWimage icon{iconWidth, iconHeight, iconPixels};
        glfwSetWindowIcon(handle, 1, &icon);
        stbi_image_free(iconPixels);
    }

    glfwMakeContextCurrent(handle);
    glfwSwapInterval(0);
    glfwSetFramebufferSizeCallback(handle, framebufferSizeCallback);

    if (!gladLoadGL(glfwGetProcAddress))
        std::exit(1);

    glfwGetFramebufferSize(handle, &width, &height);
    glViewport(0, 0, width, height);
}

GLFWwindow* Window::getHandle() const {
    return handle;
}

void Window::pollEvents() const {
    glfwPollEvents();
}

void Window::swapBuffers() {
    glfwSwapBuffers(handle);
}

void Window::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(handle);
}

int Window::getWidth() {
    glfwGetFramebufferSize(handle, &width, &height);
    return width;
}

int Window::getHeight() {
    glfwGetFramebufferSize(handle, &width, &height);
    return height;
}

Window::~Window() {
    if (handle != nullptr) {
        glfwDestroyWindow(handle);
        handle = nullptr;
    }
    glfwTerminate();
}
