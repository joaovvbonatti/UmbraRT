#pragma once
#include "scene/Camera.h"
#include "renderer/Renderer.h"
#include "ui/ExportPanel.h"
#include "ui/PostProcessPanel.h"
#include "ui/SceneEditorPanel.h"
#include "ui/SceneSelectorPanel.h"
#include "scene/Scene.h"
#include "GLFW/glfw3.h"

class DebugUI {
public:
    DebugUI(GLFWwindow* window);
    ~DebugUI();

    void beginFrame();
    void render(Camera& camera);
    void endFrame();

    void drawSceneSelectorPanel(Scene& scene);
    bool drawSceneEditorPanel(Scene& scene);
    bool drawCameraPanel(Camera& camera);
    void drawRenderPanel(Renderer& renderer);
    void drawPostProcessPanel(Renderer& renderer);
    void drawExportPanel(Renderer& renderer);
    void drawViewport(Renderer& renderer);
private:
    SceneSelectorPanel sceneSelectorPanel;
    SceneEditorPanel sceneEditorPanel;
    PostProcessPanel postProcessPanel;
    ExportPanel exportPanel;
};
