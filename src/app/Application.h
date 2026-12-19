#pragma once

#include "scene/Camera.h"
#include "platform/Input.h"
#include "platform/Window.h"
#include "renderer/Renderer.h"
#include "scene/Scene.h"
#include "ui/DebugUI.h"

class Application {
public:
    Application();

    int run();

private:
    Window window;
    Scene scene;
    Input input;
    DebugUI ui;
    float lastFrame;
    Renderer renderer;
};
