#include "app.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "spatial_defaults.h"

#include <GLFW/glfw3.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

const char* kSourceNames[] = {"Source A", "Source B"};
const ImU32 kSourceColors[] = {
    IM_COL32(96, 196, 255, 255),
    IM_COL32(255, 148, 96, 255),
};

struct Preset {
    const char* label;
    Vec3 pos;
};

const Preset kPresets[] = {
    {"Front", {0.f, 0.f, 3.5f}},
    {"Behind", {0.f, 0.f, -3.5f}},
    {"Left", {-3.5f, 0.f, 1.5f}},
    {"Right", {3.5f, 0.f, 1.5f}},
    {"Above", {0.f, -2.5f, 2.f}},
    {"Below", {0.f, 1.2f, 2.f}},
};

} // namespace

App::App() {
    sources_[0] = spatial_defaults::makeSourceA();
    sources_[1] = spatial_defaults::makeSourceB();
    std::snprintf(wavPathInput_[0], sizeof(wavPathInput_[0]), "%s", sources_[0].wavPath);
    std::snprintf(wavPathInput_[1], sizeof(wavPathInput_[1]), "%s", sources_[1].wavPath);
}

App::~App() {
    shutdown();
}

void App::pushSource(int index, bool snap) {
    audio_.setSource(index, sources_[index]);
    if (snap) audio_.snapSource(index);
}

void App::pushListener() {
    audio_.setListener(listener_);
}

bool App::init() {
    if (!glfwInit()) return false;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    window_ = glfwCreateWindow(kWindowW, kWindowH, "3D Audio", nullptr, nullptr);
    if (!window_) {
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    applyTheme();

    ImGui_ImplGlfw_InitForOpenGL(window_, true);
    ImGui_ImplOpenGL3_Init("#version 150");

    if (!audio_.start()) return false;

    pushSource(0, true);
    pushSource(1, true);
    pushListener();
    return true;
}

void App::applyTheme() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 8.f;
    s.FrameRounding = 6.f;
    s.GrabRounding = 6.f;
    s.WindowPadding = {14.f, 14.f};
    s.ItemSpacing = {8.f, 8.f};

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = {0.07f, 0.07f, 0.09f, 1.f};
    c[ImGuiCol_ChildBg] = {0.09f, 0.09f, 0.11f, 1.f};
    c[ImGuiCol_Border] = {0.18f, 0.18f, 0.22f, 1.f};
    c[ImGuiCol_FrameBg] = {0.13f, 0.13f, 0.16f, 1.f};
    c[ImGuiCol_SliderGrab] = {0.38f, 0.62f, 0.95f, 1.f};
    c[ImGuiCol_Text] = {0.92f, 0.92f, 0.94f, 1.f};
    c[ImGuiCol_TextDisabled] = {0.45f, 0.45f, 0.50f, 1.f};
}

void App::shutdown() {
    audio_.stop();
    if (window_) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window_);
        window_ = nullptr;
        glfwTerminate();
    }
}

bool App::projectToScreen(const Vec3& world, float canvasX, float canvasY, float canvasW, float canvasH,
                          float& outX, float& outY, float& outDepth) const {
    const float isoX = (world.x - world.z) * 0.866f;
    const float isoY = (world.x + world.z) * 0.5f + world.y;
    const float scale = canvasW * 0.105f;
    const float cx = canvasX + canvasW * 0.5f;
    const float cy = canvasY + canvasH * 0.54f;
    outX = cx + isoX * scale;
    outY = cy - isoY * scale;
    outDepth = world.z;
    return true;
}

bool App::projectSideView(const Vec3& world, float canvasX, float canvasY, float canvasW, float canvasH,
                          float& outX, float& outY) const {
    const float cx = canvasX + canvasW * 0.5f;
    const float cy = canvasY + canvasH * 0.82f;
    const float scaleX = canvasW * 0.105f;
    const float scaleY = canvasH * 0.22f;
    outX = cx + world.z * scaleX;
    outY = cy + world.y * scaleY;
    return true;
}

bool App::screenToWorldOnPlane(float screenX, float screenY, float canvasX, float canvasY, float canvasW,
                               float canvasH, float planeY, Vec3& outWorld) const {
    const float scale = canvasW * 0.105f;
    const float cx = canvasX + canvasW * 0.5f;
    const float cy = canvasY + canvasH * 0.54f;
    const float isoX = (screenX - cx) / scale;
    const float isoY = -(screenY - cy) / scale;
    const float xPlusZ = 2.f * (isoY - planeY);
    const float xMinusZ = isoX / 0.866f;
    outWorld.x = 0.5f * (xPlusZ + xMinusZ);
    outWorld.z = 0.5f * (xPlusZ - xMinusZ);
    outWorld.y = planeY;
    outWorld.x = clampf(outWorld.x, -4.5f, 4.5f);
    outWorld.z = clampf(outWorld.z, -4.5f, 4.5f);
    return true;
}

int App::hitTestSource(float mx, float my, float canvasX, float canvasY, float canvasW, float canvasH) const {
    int best = -1;
    float bestDist = 28.f;
    for (int i = 0; i < 2; ++i) {
        float sx, sy, d;
        projectToScreen(sources_[i].position, canvasX, canvasY, canvasW, canvasH, sx, sy, d);
        const float radius = 13.f + sources_[i].position.y * 1.8f;
        const float dx = mx - sx;
        const float dy = my - sy;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < bestDist && dist <= radius + 6.f) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

bool App::screenToSideWorld(float screenX, float screenY, float canvasX, float canvasY, float canvasW, float canvasH,
                            float planeX, Vec3& outWorld) const {
    const float cx = canvasX + canvasW * 0.5f;
    const float cy = canvasY + canvasH * 0.82f;
    const float scaleX = canvasW * 0.105f;
    const float scaleY = canvasH * 0.22f;
    outWorld.z = (screenX - cx) / scaleX;
    outWorld.y = (screenY - cy) / scaleY;
    outWorld.x = planeX;
    outWorld.y = clampf(outWorld.y, -3.f, 2.f);
    outWorld.z = clampf(outWorld.z, -4.5f, 4.5f);
    return true;
}

int App::hitTestSideSource(float mx, float my, float canvasX, float canvasY, float canvasW, float canvasH) const {
    int best = -1;
    float bestDist = 24.f;
    for (int i = 0; i < 2; ++i) {
        float sx, sy;
        projectSideView(sources_[i].position, canvasX, canvasY, canvasW, canvasH, sx, sy);
        const float dx = mx - sx;
        const float dy = my - sy;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < bestDist && dist <= 16.f) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

void App::drawTopView(float ox, float oy, float canvasW, float canvasH) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 c0 = {ox, oy};
    const ImVec2 c1 = {ox + canvasW, oy + canvasH};
    dl->AddRectFilled(c0, c1, IM_COL32(12, 12, 16, 255), 6.f);

    for (int i = -4; i <= 4; ++i) {
        float ax, ay, ad, bx, by, bd, cx, cy, cd, dx, dy, dd;
        projectToScreen({-4.f, 0.f, static_cast<float>(i)}, ox, oy, canvasW, canvasH, ax, ay, ad);
        projectToScreen({4.f, 0.f, static_cast<float>(i)}, ox, oy, canvasW, canvasH, bx, by, bd);
        projectToScreen({static_cast<float>(i), 0.f, -4.f}, ox, oy, canvasW, canvasH, cx, cy, cd);
        projectToScreen({static_cast<float>(i), 0.f, 4.f}, ox, oy, canvasW, canvasH, dx, dy, dd);
        dl->AddLine({ax, ay}, {bx, by}, IM_COL32(30, 32, 40, 255));
        dl->AddLine({cx, cy}, {dx, dy}, IM_COL32(30, 32, 40, 255));
    }

    auto drawZRing = [&](float z, const char* label, ImU32 col) {
        float lx, ly, ld, rx, ry, rd;
        projectToScreen({-4.f, 0.f, z}, ox, oy, canvasW, canvasH, lx, ly, ld);
        projectToScreen({4.f, 0.f, z}, ox, oy, canvasW, canvasH, rx, ry, rd);
        dl->AddLine({lx, ly}, {rx, ry}, col, 1.2f);
        dl->AddText({rx + 4.f, ry - 6.f}, col, label);
    };
    drawZRing(3.5f, "front", IM_COL32(70, 120, 90, 140));
    drawZRing(0.f, "centre", IM_COL32(50, 50, 60, 100));
    drawZRing(-3.5f, "back", IM_COL32(120, 70, 70, 140));

    float lx, ly, ld;
    projectToScreen({0.f, 0.f, 0.f}, ox, oy, canvasW, canvasH, lx, ly, ld);
    dl->AddCircleFilled({lx, ly}, 7.f, IM_COL32(240, 240, 245, 255));
    dl->AddText({lx - 14.f, ly + 12.f}, IM_COL32(130, 130, 140, 255), "You");

    int order[2] = {0, 1};
    if (sources_[0].position.z > sources_[1].position.z) {
        order[0] = 1;
        order[1] = 0;
    }

    for (int oi = 0; oi < 2; ++oi) {
        const int i = order[oi];
        float sx, sy, sd;
        projectToScreen(sources_[i].position, ox, oy, canvasW, canvasH, sx, sy, sd);
        const float radius = 13.f + sources_[i].position.y * 1.8f;
        const ImU32 fill = kSourceColors[i];
        const bool active = (i == activeSource_ || dragging_ == i);
        const ImU32 ring = active ? IM_COL32(255, 255, 255, 230) : IM_COL32(255, 255, 255, 70);

        float shx, shy, shd;
        Vec3 shadow = sources_[i].position;
        shadow.y = 0.f;
        projectToScreen(shadow, ox, oy, canvasW, canvasH, shx, shy, shd);
        dl->AddCircleFilled({shx, shy}, radius * 0.5f, IM_COL32(0, 0, 0, 45));
        if (std::fabs(sources_[i].position.y) > 0.05f) {
            dl->AddLine({shx, shy}, {sx, sy}, IM_COL32(255, 255, 255, 55), 1.5f);
        }

        dl->AddCircleFilled({sx, sy}, radius, fill);
        dl->AddCircle({sx, sy}, radius, ring, 0, active ? 2.5f : 1.5f);
        char label[4] = {'A', 0};
        label[0] = static_cast<char>('A' + i);
        const ImVec2 ts = ImGui::CalcTextSize(label);
        dl->AddText({sx - ts.x * 0.5f, sy - ts.y * 0.5f}, IM_COL32(8, 8, 12, 255), label);
    }

    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const bool hovered = mouse.x >= c0.x && mouse.x <= c1.x && mouse.y >= c0.y && mouse.y <= c1.y;

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        dragging_ = hitTestSource(mouse.x, mouse.y, ox, oy, canvasW, canvasH);
        if (dragging_ >= 0) {
            activeSource_ = dragging_;
            draggingView_ = 1;
        }
        dragHeight_ = ImGui::GetIO().KeyShift;
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        dragging_ = -1;
        draggingView_ = 0;
    }

    if (hovered && ImGui::GetIO().MouseWheel != 0.f && dragging_ < 0) {
        activeSource_ = hitTestSource(mouse.x, mouse.y, ox, oy, canvasW, canvasH);
        if (activeSource_ >= 0) {
            sources_[activeSource_].position.y =
                clampf(sources_[activeSource_].position.y - ImGui::GetIO().MouseWheel * 0.15f, -3.f, 2.f);
            pushSource(activeSource_, false);
        }
    }

    if (dragging_ >= 0 && draggingView_ == 1 && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        if (dragHeight_ || ImGui::GetIO().KeyShift) {
            sources_[dragging_].position.y =
                clampf(sources_[dragging_].position.y + ImGui::GetIO().MouseDelta.y * 0.02f, -3.f, 2.f);
        } else {
            Vec3 world;
            screenToWorldOnPlane(mouse.x, mouse.y, ox, oy, canvasW, canvasH, sources_[dragging_].position.y, world);
            sources_[dragging_].position.x = world.x;
            sources_[dragging_].position.z = world.z;
        }
        pushSource(dragging_, false);
    }

    dl->AddText({ox + 8.f, oy + 6.f}, IM_COL32(110, 110, 120, 255), "Top view  (drag XZ, scroll height)");
}

void App::drawSideView(float ox, float oy, float canvasW, float canvasH) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 c0 = {ox, oy};
    const ImVec2 c1 = {ox + canvasW, oy + canvasH};
    dl->AddRectFilled(c0, c1, IM_COL32(10, 10, 14, 255), 6.f);

    float blx, bly, brx, bry;
    projectSideView({0.f, 0.f, -4.f}, ox, oy, canvasW, canvasH, blx, bly);
    projectSideView({0.f, 0.f, 4.f}, ox, oy, canvasW, canvasH, brx, bry);
    dl->AddLine({blx, bly}, {brx, bry}, IM_COL32(55, 90, 70, 180), 2.f);
    dl->AddText({brx - 24.f, bry + 4.f}, IM_COL32(80, 110, 85, 200), "front ->");

    for (float y = -1.f; y <= 3.f; y += 1.f) {
        float lx, ly, rx, ry;
        projectSideView({-4.f, y, 0.f}, ox, oy, canvasW, canvasH, lx, ly);
        projectSideView({4.f, y, 0.f}, ox, oy, canvasW, canvasH, rx, ry);
        dl->AddLine({lx, ly}, {rx, ry}, IM_COL32(28, 30, 38, 255));
    }

    float earX, earY;
    projectSideView({0.f, 0.f, 0.f}, ox, oy, canvasW, canvasH, earX, earY);
    dl->AddCircleFilled({earX, earY}, 5.f, IM_COL32(230, 230, 235, 255));

    for (int i = 0; i < 2; ++i) {
        float sx, sy;
        projectSideView(sources_[i].position, ox, oy, canvasW, canvasH, sx, sy);
        const float r = (i == activeSource_) ? 9.f : 7.f;
        dl->AddCircleFilled({sx, sy}, r, kSourceColors[i]);
        dl->AddLine({earX, earY}, {sx, sy}, IM_COL32(255, 255, 255, 35));
    }

    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const bool hovered = mouse.x >= c0.x && mouse.x <= c1.x && mouse.y >= c0.y && mouse.y <= c1.y;

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        const int hit = hitTestSideSource(mouse.x, mouse.y, ox, oy, canvasW, canvasH);
        if (hit >= 0) {
            dragging_ = hit;
            activeSource_ = hit;
            draggingView_ = 2;
            dragHeight_ = ImGui::GetIO().KeyShift;
        }
    }

    if (dragging_ >= 0 && draggingView_ == 2 && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        if (dragHeight_ || ImGui::GetIO().KeyShift) {
            sources_[dragging_].position.x =
                clampf(sources_[dragging_].position.x + ImGui::GetIO().MouseDelta.x * 0.02f, -4.f, 4.f);
        } else {
            Vec3 world;
            screenToSideWorld(mouse.x, mouse.y, ox, oy, canvasW, canvasH, sources_[dragging_].position.x, world);
            sources_[dragging_].position.y = world.y;
            sources_[dragging_].position.z = world.z;
        }
        pushSource(dragging_, false);
    }

    dl->AddText({ox + 8.f, oy + 6.f}, IM_COL32(110, 110, 120, 255), "Side view  (drag YZ, Shift+drag width)");
}

void App::drawUi() {
    ImGui::SetNextWindowPos({0.f, 0.f});
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("3D Audio", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar);

    ImGui::Text("3D Audio");
    ImGui::SameLine();
    ImGui::TextDisabled("VBAP spatializer");

    const float pad = 14.f;
    ImGui::SetCursorPos({pad, 40.f});
    ImGui::BeginChild("views", {kTopViewW + 8.f, kPanelH}, false);

    const ImVec2 vorigin = ImGui::GetCursorScreenPos();
    drawTopView(vorigin.x, vorigin.y, kTopViewW, kTopViewW);
    drawSideView(vorigin.x, vorigin.y + kTopViewW + 10.f, kTopViewW, kSideViewH);
    ImGui::Dummy({kTopViewW, kPanelH - 8.f});
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("controls", {0.f, kPanelH}, true);

    ImGui::TextDisabled("Active source");
    ImGui::RadioButton("A", &activeSource_, 0);
    ImGui::SameLine();
    ImGui::RadioButton("B", &activeSource_, 1);
    ImGui::Spacing();

    float yawDeg = listener_.yawRadians * 57.2958f;
    if (ImGui::SliderFloat("Head yaw", &yawDeg, -90.f, 90.f, "%.0f deg")) {
        listener_.yawRadians = yawDeg * 0.0174533f;
        pushListener();
    }
    ImGui::Spacing();

    ImGui::TextDisabled("Presets (active source)");
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {6.f, 6.f});
    for (const auto& p : kPresets) {
        if (ImGui::Button(p.label, {72.f, 0.f})) {
            sources_[activeSource_].position = p.pos;
            pushSource(activeSource_, true);
        }
        ImGui::SameLine();
    }
    ImGui::NewLine();
    ImGui::PopStyleVar();
    ImGui::Separator();

    for (int i = 0; i < 2; ++i) {
        ImGui::PushID(i);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kSourceColors[i]), "%s", kSourceNames[i]);

        bool en = sources_[i].enabled;
        if (ImGui::Checkbox("On", &en)) {
            sources_[i].enabled = en;
            pushSource(i, true);
        }

        bool spatial = sources_[i].spatialFx;
        if (ImGui::Checkbox("Spatial FX", &spatial)) {
            sources_[i].spatialFx = spatial;
            pushSource(i, true);
        }

        int inputMode = sources_[i].useWav ? 1 : 0;
        if (ImGui::RadioButton("Synth", &inputMode, 0)) {
            sources_[i].useWav = false;
            pushSource(i, true);
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("WAV", &inputMode, 1)) {
            sources_[i].useWav = true;
            pushSource(i, true);
        }

        if (sources_[i].useWav) {
            ImGui::SetNextItemWidth(-1.f);
            ImGui::InputText("##wavpath", wavPathInput_[i], sizeof(wavPathInput_[i]));
            if (ImGui::Button("Load WAV", {-1.f, 0.f})) {
                std::string err;
                if (audio_.loadWav(i, wavPathInput_[i], &err)) {
                    std::snprintf(sources_[i].wavPath, sizeof(sources_[i].wavPath), "%s", wavPathInput_[i]);
                    sources_[i].useWav = true;
                    pushSource(i, true);
                } else {
                    std::snprintf(wavLoadError_, sizeof(wavLoadError_), "%s",
                                  err.empty() ? "Could not load WAV" : err.c_str());
                    showWavLoadError_ = true;
                }
            }
            if (audio_.isWavLoaded(i)) {
                ImGui::TextColored({0.45f, 0.9f, 0.55f, 1.f}, "Loaded");
            } else {
                ImGui::TextColored({0.95f, 0.55f, 0.35f, 1.f}, "Not loaded (using synth)");
            }
        }

        float heightUp = -sources_[i].position.y;
        if (ImGui::SliderFloat("Height (up +)", &heightUp, -2.f, 3.f, "%.1f m")) {
            sources_[i].position.y = -heightUp;
            pushSource(i, false);
        }
        if (ImGui::SliderFloat("Depth (Z)", &sources_[i].position.z, -4.f, 4.f, "%.1f m")) {
            pushSource(i, false);
        }
        if (ImGui::SliderFloat("Width (X)", &sources_[i].position.x, -4.f, 4.f, "%.1f m")) {
            pushSource(i, false);
        }
        if (ImGui::SliderFloat("Volume", &sources_[i].volume, 0.f, 1.f, "%.2f")) {
            pushSource(i, false);
        }

        const Vec3 d = sources_[i].position;
        const float dist = d.length();
        if (dist > 0.01f) {
            const Vec3 dir = d * (1.f / dist);
            const float azDeg = std::atan2(dir.x, dir.z) * 57.2958f;
            const float elDeg = std::asin(clampf(-dir.y, -1.f, 1.f)) * 57.2958f;
            const char* fb = dir.z > 0.2f ? "FRONT" : (dir.z < -0.2f ? "BEHIND" : "SIDE");
            const char* ud = dir.y < -0.15f ? "ABOVE" : (dir.y > 0.15f ? "BELOW" : "LEVEL");
            ImGui::Text("%s  |  %s", fb, ud);
            ImGui::TextDisabled("%.0f° L/R   %.0f° elev", azDeg, elDeg);

            const auto g = audio_.getDisplayGains(i);
            ImGui::ProgressBar(clampf(g.left, 0.f, 1.f), {-1.f, 12.f}, "L");
            ImGui::ProgressBar(clampf(g.right, 0.f, 1.f), {-1.f, 12.f}, "R");
        }

        ImGui::Spacing();
        ImGui::PopID();
    }

    ImGui::Separator();
    ImGui::TextDisabled("Spatial FX off = dry VBAP pan only");
    ImGui::TextDisabled("Front = centred phantom image");
    ImGui::TextDisabled("Behind = quiet, mono, dark");
    ImGui::TextDisabled("Height = band pan + reflections");
    ImGui::TextDisabled("Level from horizontal distance");

    if (!audio_.isRunning()) {
        ImGui::TextColored({1.f, 0.4f, 0.4f, 1.f}, "Audio offline");
    }

    if (showWavLoadError_) {
        ImGui::OpenPopup("WavLoadError");
        showWavLoadError_ = false;
    }
    if (ImGui::BeginPopupModal("WavLoadError", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted(wavLoadError_);
        if (ImGui::Button("OK", {80.f, 0.f})) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::EndChild();
    ImGui::End();
}

void App::beginFrame() {
    glfwPollEvents();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void App::endFrame() {
    ImGui::Render();
    int w, h;
    glfwGetFramebufferSize(window_, &w, &h);
    glViewport(0, 0, w, h);
    glClearColor(0.05f, 0.05f, 0.07f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(window_);
}

void App::run() {
    while (!glfwWindowShouldClose(window_)) {
        beginFrame();
        drawUi();
        endFrame();
    }
}
