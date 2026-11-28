#include <GLES3/gl3.h>
#include <emscripten.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imnodes.h"

#include <cmath>

namespace {

GLFWwindow* gWindow = nullptr;
int gRunCount = 0;

void applyCvHubTheme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 3.0f;
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.TabRounding = 3.0f;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.13f, 0.13f, 0.14f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.16f, 0.16f, 0.17f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.82f, 0.36f, 0.10f, 0.70f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.92f, 0.45f, 0.15f, 0.85f);
    colors[ImGuiCol_HeaderActive] = ImVec4(1.00f, 0.50f, 0.18f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.82f, 0.36f, 0.10f, 0.85f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.92f, 0.45f, 0.15f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(1.00f, 0.50f, 0.18f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(1.00f, 0.50f, 0.18f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.92f, 0.45f, 0.15f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.22f, 0.22f, 0.24f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.82f, 0.36f, 0.10f, 0.80f);
    colors[ImGuiCol_TabActive] = ImVec4(0.32f, 0.25f, 0.21f, 1.00f);
}

void drawPreview(const ImVec2& size, bool gray, bool blur) {
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 p1(p0.x + size.x, p0.y + size.y);
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImU32 c0 = gray ? IM_COL32(32, 32, 32, 255) : IM_COL32(246, 91, 51, 255);
    const ImU32 c1 = gray ? IM_COL32(120, 120, 120, 255) : IM_COL32(255, 202, 58, 255);
    const ImU32 c2 = gray ? IM_COL32(190, 190, 190, 255) : IM_COL32(73, 194, 255, 255);
    const ImU32 c3 = gray ? IM_COL32(244, 244, 244, 255) : IM_COL32(92, 219, 101, 255);
    drawList->AddRectFilledMultiColor(p0, p1, c0, c1, c3, c2);
    if (blur) {
        for (int i = 0; i < 10; ++i) {
            const float x = p0.x + static_cast<float>(i) * size.x / 10.0f;
            drawList->AddRectFilled(ImVec2(x, p0.y), ImVec2(x + size.x / 18.0f, p1.y),
                                    IM_COL32(255, 255, 255, 44));
        }
    }
    drawList->AddRect(p0, p1, IM_COL32(255, 255, 255, 42), 2.0f);
    ImGui::Dummy(size);
}

void drawGraphNode(int id, const char* title, const char* params, bool gray, bool blur,
                   bool hasInput) {
    ImNodes::BeginNode(id);
    ImNodes::BeginNodeTitleBar();
    ImGui::TextUnformatted(title);
    ImNodes::EndNodeTitleBar();

    drawPreview(ImVec2(200.0f, 112.0f), gray, blur);
    if (gRunCount > 0) {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.55f, 1.0f), "preview #%d", gRunCount);
    }

    if (hasInput) {
        ImNodes::BeginInputAttribute(id * 10 + 1);
        ImGui::TextUnformatted("image");
        ImNodes::EndInputAttribute();
        ImGui::SameLine(150.0f);
    }
    ImNodes::BeginOutputAttribute(id * 10 + 2);
    ImGui::TextUnformatted("image");
    ImNodes::EndOutputAttribute();

    ImGui::Separator();
    ImGui::TextDisabled("%s", params);
    ImNodes::EndNode();
}

void frame() {
    int width = 1280;
    int height = 800;
    glfwGetFramebufferSize(gWindow, &width, &height);

    glfwPollEvents();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    if (ImGui::BeginMainMenuBar()) {
        ImGui::TextUnformatted("CV_HUB");
        if (ImGui::BeginMenu("File")) {
            ImGui::MenuItem("Load Graph...", nullptr, false, false);
            ImGui::MenuItem("Save Graph...", nullptr, false, false);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Nodes", nullptr, true, false);
            ImGui::MenuItem("Properties", nullptr, true, false);
            ImGui::MenuItem("Log", nullptr, true, false);
            ImGui::EndMenu();
        }
        ImGui::TextDisabled("Dear ImGui + imnodes WebAssembly sample");
        ImGui::EndMainMenuBar();
    }

    constexpr float menuH = 22.0f;
    constexpr float leftW = 250.0f;
    constexpr float rightW = 310.0f;
    constexpr float logH = 132.0f;

    ImGui::SetNextWindowPos(ImVec2(0.0f, menuH));
    ImGui::SetNextWindowSize(ImVec2(leftW, static_cast<float>(height) - menuH));
    ImGui::Begin("Nodes", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    ImGui::Button("Common: test_image()", ImVec2(-1, 0));
    ImGui::Button("OpenCV: resize()", ImVec2(-1, 0));
    ImGui::Button("OpenCV: cvtColor()", ImVec2(-1, 0));
    ImGui::Button("OpenCV: GaussianBlur()", ImVec2(-1, 0));
    ImGui::Separator();
    ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.55f, 1.0f), "Sample graph");
    ImGui::TextWrapped("test_image -> resize -> gray -> gaussian_blur");
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(leftW, menuH));
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(width) - leftW - rightW,
                                    static_cast<float>(height) - menuH - logH));
    ImGui::Begin("Graph", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    if (ImGui::Button("Run")) {
        ++gRunCount;
    }
    ImGui::SameLine();
    ImGui::Button("Stop");
    ImGui::SameLine();
    ImGui::TextDisabled("test_image -> resize -> gray -> gaussian_blur");
    ImGui::Separator();

    ImNodes::BeginNodeEditor();
    drawGraphNode(1, "Common: test_image()", "width: 640 / height: 360", false, false, false);
    drawGraphNode(2, "OpenCV: resize()", "fx: 0.5 / fy: 0.5", false, false, true);
    drawGraphNode(3, "OpenCV: cvtColor()", "code: COLOR_BGR2GRAY", true, false, true);
    drawGraphNode(4, "OpenCV: GaussianBlur()", "ksize: 9", true, true, true);

    static bool positionsSet = false;
    if (!positionsSet) {
        ImNodes::SetNodeGridSpacePos(1, ImVec2(40.0f, 80.0f));
        ImNodes::SetNodeGridSpacePos(2, ImVec2(310.0f, 80.0f));
        ImNodes::SetNodeGridSpacePos(3, ImVec2(580.0f, 80.0f));
        ImNodes::SetNodeGridSpacePos(4, ImVec2(850.0f, 80.0f));
        positionsSet = true;
    }

    ImNodes::Link(100, 12, 21);
    ImNodes::Link(101, 22, 31);
    ImNodes::Link(102, 32, 41);
    ImNodes::EndNodeEditor();
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(static_cast<float>(width) - rightW, menuH));
    ImGui::SetNextWindowSize(ImVec2(rightW, static_cast<float>(height) - menuH - logH));
    ImGui::Begin("Properties", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    ImGui::TextUnformatted("Selected sample graph");
    ImGui::Separator();
    ImGui::BulletText("common.test_image");
    ImGui::BulletText("opencv.resize");
    ImGui::BulletText("opencv.cvt_color");
    ImGui::BulletText("opencv.gaussian_blur");
    ImGui::Separator();
    ImGui::TextWrapped("This page is a real Dear ImGui + imnodes application running in the browser through WebAssembly.");
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(leftW, static_cast<float>(height) - logH));
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(width) - leftW, logH));
    ImGui::Begin("Log", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    ImGui::TextUnformatted("CV_HUB ImGui sample opened");
    ImGui::Text("Loaded sample graph: 4 nodes / 3 edges");
    ImGui::Text("Run count: %d", gRunCount);
    ImGui::End();

    ImGui::Render();
    glViewport(0, 0, width, height);
    glClearColor(0.13f, 0.13f, 0.14f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

} // namespace

int main() {
    if (!glfwInit()) {
        return 1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    gWindow = glfwCreateWindow(1280, 800, "CV_HUB ImGui Sample", nullptr, nullptr);
    if (gWindow == nullptr) {
        return 1;
    }
    glfwMakeContextCurrent(gWindow);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImNodes::CreateContext();
    applyCvHubTheme();
    ImNodes::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(gWindow, true);
    ImGui_ImplOpenGL3_Init("#version 300 es");

    emscripten_set_main_loop(frame, 0, true);
    return 0;
}
