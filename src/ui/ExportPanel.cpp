#include "ui/ExportPanel.h"

#include "imgui.h"

#include <chrono>
#include <cmath>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace {
std::string defaultExportPath() {
    const std::time_t now = std::time(nullptr);
    const long long milliseconds =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count() % 1000;
    std::ostringstream stream;
    stream << "screenshots/umbra-"
           << std::put_time(std::localtime(&now), "%Y%m%d-%H%M%S") << '-'
           << std::setw(3) << std::setfill('0') << milliseconds << ".png";
    return stream.str();
}
} // namespace

ExportPanel::ExportPanel() {
    resetDefaultPath();
}

void ExportPanel::resetDefaultPath() {
    const std::string candidate = defaultExportPath();
    std::strncpy(path, candidate.c_str(), sizeof(path) - 1);
}

void ExportPanel::draw(Renderer& renderer) {
    ImGui::Begin("Export");

    const int exportWidth = std::max(
        1, static_cast<int>(std::lround(renderer.viewportWidth * renderer.getRenderScale())));
    const int exportHeight = std::max(
        1, static_cast<int>(std::lround(renderer.viewportHeight * renderer.getRenderScale())));
    const char* viewModes[] = {"Final", "Radiance", "Depth", "Normal"};
    const int viewMode = static_cast<int>(renderer.getViewMode());

    ImGui::Text("Content: current view (%s)", viewModes[viewMode]);
    ImGui::Text("Resolution: %d x %d", exportWidth, exportHeight);
    ImGui::Text("Accumulated samples: %d spp", renderer.getSampleCount());
    ImGui::Spacing();

    ImGui::InputText("PNG path", path, sizeof(path));
    if (ImGui::Button("Export PNG")) {
        std::string error;
        if (renderer.exportRenderPNG(path, error)) {
            feedback = "Saved to " + std::string(path);
            feedbackSuccess = true;
            resetDefaultPath();
        } else {
            feedback = error;
            feedbackSuccess = false;
        }
    }

    if (!feedback.empty()) {
        const ImVec4 color = feedbackSuccess ? ImVec4(0.4f, 1.0f, 0.5f, 1.0f)
                                             : ImVec4(1.0f, 0.5f, 0.4f, 1.0f);
        ImGui::TextColored(color, "%s", feedback.c_str());
    }

    ImGui::End();
}
