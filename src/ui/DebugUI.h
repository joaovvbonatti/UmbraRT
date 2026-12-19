#pragma once
#include "scene/Camera.h"
#include "renderer/Renderer.h"
#include "ui/SceneEditorPanel.h"
#include "scene/Scene.h"
#include "GLFW/glfw3.h"

class DebugUI {
public:
    DebugUI(GLFWwindow* window);
    ~DebugUI();

    void beginFrame();
    void render(Camera& camera);
    void endFrame();

    bool drawSceneEditorPanel(Scene& scene);
    bool drawCameraPanel(Camera& camera);
    bool drawRenderPanel(Renderer& renderer);
    void drawViewport(Renderer& renderer);
private:
    SceneEditorPanel sceneEditorPanel;
};
