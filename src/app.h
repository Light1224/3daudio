#pragma once

#include "audio_engine.h"
#include "spatial_types.h"

struct GLFWwindow;

class App {
public:
    App();
    ~App();

    bool init();
    void run();
    void shutdown();

private:
    void beginFrame();
    void endFrame();
    void drawUi();
    void drawTopView(float x, float y, float w, float h);
    void drawSideView(float x, float y, float w, float h);
    void applyTheme();

    bool projectToScreen(const Vec3& world, float canvasX, float canvasY, float canvasW, float canvasH,
                         float& outX, float& outY, float& outDepth) const;
    bool projectSideView(const Vec3& world, float canvasX, float canvasY, float canvasW, float canvasH,
                         float& outX, float& outY) const;
    bool screenToWorldOnPlane(float screenX, float screenY, float canvasX, float canvasY, float canvasW,
                              float canvasH, float planeY, Vec3& outWorld) const;
    bool screenToSideWorld(float screenX, float screenY, float canvasX, float canvasY, float canvasW, float canvasH,
                           float planeX, Vec3& outWorld) const;
    int hitTestSource(float mx, float my, float canvasX, float canvasY, float canvasW, float canvasH) const;
    int hitTestSideSource(float mx, float my, float canvasX, float canvasY, float canvasW, float canvasH) const;
    void pushSource(int index, bool snap = false);
    void pushListener();

    GLFWwindow* window_ = nullptr;
    AudioEngine audio_;

    SpatialSourceState sources_[2]{};
    SpatialListener listener_{};
    int dragging_ = -1;
    int draggingView_ = 0;
    int activeSource_ = 0;
    bool dragHeight_ = false;

    char wavPathInput_[2][384]{};
    char wavLoadError_[256]{};
    bool showWavLoadError_ = false;

    static constexpr float kTopViewW = 500.f;
    static constexpr float kSideViewH = 188.f;
    static constexpr float kPanelH = 920.f;
    static constexpr int kWindowW = 1380;
    static constexpr int kWindowH = 1000;
};
