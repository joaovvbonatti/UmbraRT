cmake_minimum_required(VERSION 4.2)
project(UmbraRT)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(UmbraRT
        src/app/main.cpp
        src/app/Application.h src/app/Application.cpp
        src/scene/Camera.h src/scene/Camera.cpp
        src/platform/Input.h src/platform/Input.cpp
        src/platform/Window.h src/platform/Window.cpp
        src/scene/Scene.h src/scene/Scene.cpp
        src/scene/primitives/Transform.h
        src/scene/primitives/Primitive.h
        src/scene/primitives/Sphere.h
        src/scene/primitives/Box.h
        src/scene/primitives/Cylinder.h
        src/scene/primitives/Cone.h
        src/scene/primitives/Capsule.h
        src/scene/primitives/Torus.h
        src/scene/primitives/Paraboloid.h
        src/scene/primitives/Ellipsoid.h
        src/scene/primitives/HyperbolicParaboloid.h
        src/scene/primitives/Hyperboloid.h
        src/scene/primitives/EllipticParaboloid.h
        src/scene/primitives/HyperboloidTwoSheets.h
        src/scene/primitives/Prism.h
        src/scene/primitives/Pyramid.h
        src/scene/primitives/ConeFrustum.h
        src/scene/primitives/TruncatedPrism.h
        src/scene/primitives/RoundedBox.h
        src/scene/primitives/Disk.h
        src/scene/primitives/Rectangle.h
        src/scene/primitives/Plane.h
        src/scene/material/Material.h
        src/scene/model/Vertex.h
        src/scene/model/Mesh.h
        src/scene/model/Model.h
        src/scene/model/ModelLoader.h src/scene/model/ModelLoader.cpp
        src/scene/model/Triangle.h
        src/renderer/Renderer.h src/renderer/Renderer.cpp
        src/renderer/ComputePass.h src/renderer/ComputePass.cpp
        src/renderer/GpuScene.h src/renderer/GpuScene.cpp
        src/renderer/ShaderProgram.h src/renderer/ShaderProgram.cpp
        src/renderer/GpuTexture.h src/renderer/GpuTexture.cpp
        src/renderer/GpuBuffer.h src/renderer/GpuBuffer.cpp
        src/renderer/BloomPass.h src/renderer/BloomPass.cpp
        src/renderer/DenoiserPass.h src/renderer/DenoiserPass.cpp
        src/renderer/PostProcessPass.h src/renderer/PostProcessPass.cpp
        src/ui/DebugUI.h src/ui/DebugUI.cpp
        src/ui/SceneEditorPanel.h src/ui/SceneEditorPanel.cpp
        src/ui/SceneSelectorPanel.h src/ui/SceneSelectorPanel.cpp
        src/ui/PostProcessPanel.h src/ui/PostProcessPanel.cpp
        src/ui/ExportPanel.h src/ui/ExportPanel.cpp
        src/scene/acceleration/AABB.h
        src/scene/acceleration/BVHNode.h
        src/scene/acceleration/BVH.h
        src/scene/acceleration/BVH.cpp
)

target_include_directories(UmbraRT PRIVATE
        src
        external/glm
        external/imgui
        external/imgui/backends
        external/tinyobjloader
        external/stb
)

target_compile_definitions(UmbraRT PRIVATE GLFW_INCLUDE_NONE)

add_subdirectory(external/glfw)

add_library(glad
        external/glad/src/gl.c
)

target_include_directories(glad PUBLIC
        external/glad/include
)

target_link_libraries(UmbraRT
        glad
        glfw
)

find_package(OpenGL REQUIRED)

target_link_libraries(UmbraRT
        OpenGL::GL
)

add_custom_target(SyncRuntimeAssets ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:UmbraRT>/shaders
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:UmbraRT>/assets
        VERBATIM
)
add_dependencies(UmbraRT SyncRuntimeAssets)

# The compute shaders are loaded from disk at runtime. Re-run the post-build
# asset copy whenever they change so the executable directory stays current.
set_property(TARGET UmbraRT APPEND PROPERTY LINK_DEPENDS
        ${CMAKE_SOURCE_DIR}/shaders/compute.comp
        ${CMAKE_SOURCE_DIR}/shaders/bloom_brightpass.comp
        ${CMAKE_SOURCE_DIR}/shaders/bloom_blur.comp
        ${CMAKE_SOURCE_DIR}/shaders/bloom_downsample.comp
        ${CMAKE_SOURCE_DIR}/shaders/bloom_upsample.comp
        ${CMAKE_SOURCE_DIR}/shaders/composite.comp
        ${CMAKE_SOURCE_DIR}/shaders/denoise.comp
        ${CMAKE_SOURCE_DIR}/shaders/trace/scene_data.glsl
        ${CMAKE_SOURCE_DIR}/shaders/trace/sampler.glsl
        ${CMAKE_SOURCE_DIR}/shaders/trace/intersect_analytic.glsl
        ${CMAKE_SOURCE_DIR}/shaders/trace/intersect_parametric.glsl
        ${CMAKE_SOURCE_DIR}/shaders/trace/intersect_poly_sdf.glsl
        ${CMAKE_SOURCE_DIR}/shaders/trace/occlusion.glsl
        ${CMAKE_SOURCE_DIR}/shaders/trace/traversal.glsl
        ${CMAKE_SOURCE_DIR}/shaders/trace/emitters.glsl
        ${CMAKE_SOURCE_DIR}/shaders/trace/lighting.glsl
)

target_sources(UmbraRT PRIVATE

        external/imgui/imgui.cpp
        external/imgui/imgui_draw.cpp
        external/imgui/imgui_tables.cpp
        external/imgui/imgui_widgets.cpp

        external/imgui/backends/imgui_impl_glfw.cpp
        external/imgui/backends/imgui_impl_opengl3.cpp
)

if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(TARGETS UmbraRT RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/UmbraRT.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES assets/umbrart-icon.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps
            RENAME UmbraRT.png)
endif()
