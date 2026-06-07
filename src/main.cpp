// =============================================================================
// 人脸 BlendShape 表情混合系统
// 加载 Neutral.obj + 51 个 ARKit 表情 .obj | GPU SSBO 端计算
// =============================================================================

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Shader.h"
#include "VertexArray.h"
#include "SSBO.h"
#include "Camera.h"
#include "ModelLoader.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#endif
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <unordered_map>

// =============================================================================
// 英文 OBJ 名 → 中文显示名 映射
// =============================================================================
static const std::unordered_map<std::string, const char*> kChineseName = {
    // 眼睛
    {"eyeBlinkLeft",      "左眼眨眼"},    {"eyeBlinkRight",      "右眼眨眼"},
    {"eyeLookDownLeft",   "左眼向下看"},  {"eyeLookDownRight",   "右眼向下看"},
    {"eyeLookInLeft",     "左眼向内看"},  {"eyeLookInRight",     "右眼向内看"},
    {"eyeLookOutLeft",    "左眼向外看"},  {"eyeLookOutRight",    "右眼向外看"},
    {"eyeLookUpLeft",     "左眼向上看"},  {"eyeLookUpRight",     "右眼向上看"},
    {"eyeSquintLeft",     "左眼眯眼"},    {"eyeSquintRight",     "右眼眯眼"},
    {"eyeWideLeft",       "左眼张大"},    {"eyeWideRight",       "右眼张大"},
    // 眉毛
    {"browDownLeft",      "左眉下沉"},    {"browDownRight",      "右眉下沉"},
    {"browInnerUp",       "眉心抬起"},
    {"browOuterUpLeft",   "左眉尾挑高"},  {"browOuterUpRight",   "右眉尾挑高"},
    // 嘴部
    {"jawForward",        "下颚前伸"},    {"jawLeft",            "下颚左移"},
    {"jawOpen",           "下颚张开"},    {"jawRight",           "下颚右移"},
    {"mouthClose",        "嘴唇闭合"},
    {"mouthDimpleLeft",   "左酒窝"},      {"mouthDimpleRight",   "右酒窝"},
    {"mouthFrownLeft",    "左嘴角下垂"},  {"mouthFrownRight",    "右嘴角下垂"},
    {"mouthFunnel",       "圆唇前噘"},
    {"mouthLeft",         "嘴唇左移"},    {"mouthRight",         "嘴唇右移"},
    {"mouthLowerDownLeft","左下唇下拉"},  {"mouthLowerDownRight","右下唇下拉"},
    {"mouthPressLeft",    "左唇压扁"},    {"mouthPressRight",    "右唇压扁"},
    {"mouthPucker",       "嘴唇收紧"},
    {"mouthRollLower",    "下唇内卷"},    {"mouthRollUpper",     "上唇内卷"},
    {"mouthShrugLower",   "下唇耸肩"},    {"mouthShrugUpper",    "上唇耸肩"},
    {"mouthSmileLeft",    "左嘴角微笑"},  {"mouthSmileRight",    "右嘴角微笑"},
    {"mouthStretchLeft",  "左嘴角拉伸"},  {"mouthStretchRight",  "右嘴角拉伸"},
    {"mouthUpperUpLeft",  "左上唇抬起"},  {"mouthUpperUpRight",  "右上唇抬起"},
    // 脸颊
    {"cheekPuff",         "脸颊鼓气"},
    {"cheekSquintLeft",   "左脸颊上提"},  {"cheekSquintRight",   "右脸颊上提"},
    // 鼻子
    {"noseSneerLeft",     "左鼻翼上提"},  {"noseSneerRight",     "右鼻翼上提"},
};

static const char* getChineseName(const std::string& eng) {
    auto it = kChineseName.find(eng);
    return it != kChineseName.end() ? it->second : eng.c_str();
}

// =============================================================================
// 全局变量
// =============================================================================
static GLFWwindow* g_window = nullptr;
static int g_width  = 1600;
static int g_height = 1000;

static Camera g_camera;
static bool   g_leftMouseDown  = false;
static bool   g_rightMouseDown = false;
static double g_lastMouseX = 0.0, g_lastMouseY = 0.0;

static MeshData                g_baseMesh;
static std::vector<MeshData>   g_exprMeshes;
static std::vector<std::string> g_exprNames;

static std::unique_ptr<Shader>      g_shader;
static std::unique_ptr<VertexArray> g_vao;
static std::unique_ptr<SSBO>        g_ssboBase;
static std::unique_ptr<SSBO>        g_ssboDeltas;
static std::unique_ptr<SSBO>        g_ssboNormals;

static std::vector<float> g_weights;

static int   g_renderMode = 0;
static bool  g_wireframe  = false;
static float g_ambient    = 0.55f;
static float g_specular   = 0.25f;
static float g_shininess  = 64.0f;
static float g_modelScale = 20.0f;
static glm::vec3 g_lightPos   = glm::vec3(2.0f, 2.0f, 4.0f);
static glm::vec3 g_lightColor = glm::vec3(1.0f, 1.0f, 1.0f);

// =============================================================================
// 辅助: 重置所有参数到初始值
// =============================================================================
static void resetAll() {
    g_camera.reset();
    std::fill(g_weights.begin(), g_weights.end(), 0.0f);
    g_renderMode = 0;
    g_wireframe  = false;
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    g_ambient    = 0.55f;
    g_specular   = 0.25f;
    g_shininess  = 64.0f;
    g_modelScale = 20.0f;
    g_lightPos   = glm::vec3(2.0f, 2.0f, 4.0f);
    g_lightColor = glm::vec3(1.0f, 1.0f, 1.0f);
}

// =============================================================================
// 辅助: 按子串匹配设权重
// =============================================================================
static void setWeightsBySubstr(const std::vector<std::string>& names,
                                const std::vector<std::pair<std::string, float>>& pairs) {
    std::fill(g_weights.begin(), g_weights.end(), 0.0f);
    for (size_t i = 0; i < names.size(); ++i)
        for (const auto& [substr, val] : pairs)
            if (names[i].find(substr) != std::string::npos) { g_weights[i] = val; break; }
}

// =============================================================================
// GLFW 回调
// =============================================================================
static void framebufferSizeCallback(GLFWwindow*, int w, int h) {
    g_width = w; g_height = h;
    glViewport(0, 0, w, h);
    g_camera.setPerspective((float)w, (float)h);
}
static void mouseButtonCallback(GLFWwindow* win, int btn, int act, int) {
    if (ImGui::GetIO().WantCaptureMouse) return;
    if (btn == GLFW_MOUSE_BUTTON_LEFT)  g_leftMouseDown  = (act == GLFW_PRESS);
    if (btn == GLFW_MOUSE_BUTTON_RIGHT) g_rightMouseDown = (act == GLFW_PRESS);
    glfwGetCursorPos(win, &g_lastMouseX, &g_lastMouseY);
}
static void cursorPosCallback(GLFWwindow* win, double x, double y) {
    if (ImGui::GetIO().WantCaptureMouse) return;
    double dx = x - g_lastMouseX, dy = y - g_lastMouseY;
    if (g_leftMouseDown)  g_camera.orbit((float)dx, (float)dy);
    if (g_rightMouseDown) g_camera.zoom((float)dy);
    g_lastMouseX = x; g_lastMouseY = y;
}
static void scrollCallback(GLFWwindow*, double, double yoff) {
    if (ImGui::GetIO().WantCaptureMouse) return;
    g_camera.zoom((float)yoff);
}
static void keyCallback(GLFWwindow* win, int key, int, int act, int) {
    if (ImGui::GetIO().WantCaptureKeyboard) return;
    if (act != GLFW_PRESS) return;
    switch (key) {
    case GLFW_KEY_R:      resetAll(); break;
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(win, GLFW_TRUE); break;
    case GLFW_KEY_1:      g_renderMode = 0; break;
    case GLFW_KEY_2:      g_renderMode = 1; break;
    case GLFW_KEY_3:      g_renderMode = 2; break;
    case GLFW_KEY_TAB:    g_wireframe = !g_wireframe;
        glPolygonMode(GL_FRONT_AND_BACK, g_wireframe ? GL_LINE : GL_FILL); break;
    }
}

// =============================================================================
// 初始化
// =============================================================================
static bool initGLFW() {
    if (!glfwInit()) { fprintf(stderr, "错误: GLFW 初始化失败\n"); return false; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    g_window = glfwCreateWindow(g_width, g_height,
        "人脸 BlendShape 表情混合系统 | OpenGL 4.3",
        nullptr, nullptr);
    if (!g_window) { fprintf(stderr, "错误: 窗口创建失败\n"); return false; }
    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(g_window, framebufferSizeCallback);
    glfwSetMouseButtonCallback(g_window, mouseButtonCallback);
    glfwSetCursorPosCallback(g_window, cursorPosCallback);
    glfwSetScrollCallback(g_window, scrollCallback);
    glfwSetKeyCallback(g_window, keyCallback);
    return true;
}

static bool initGL() {
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        fprintf(stderr, "错误: OpenGL 函数加载失败\n"); return false;
    }
    printf("图形驱动: %s | %s | %s\n",
           glGetString(GL_VERSION), glGetString(GL_SHADING_LANGUAGE_VERSION),
           glGetString(GL_RENDERER));
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_MULTISAMPLE);
    glClearColor(0.12f, 0.12f, 0.15f, 1.0f);
    return true;
}

static bool initImGui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGui::GetStyle().ScaleAllSizes(1.2f);

    // 加载中文字体 — 使用完整 CJK 字符范围
    const char* fontPaths[] = {
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/simsun.ttc",
    };
    bool ok = false;
    for (auto fp : fontPaths) {
        FILE* f = fopen(fp, "rb");
        if (f) { fclose(f);
            io.Fonts->AddFontFromFileTTF(fp, 18.0f, nullptr,
                io.Fonts->GetGlyphRangesChineseFull());
            ok = true;
            printf("中文字体加载成功: %s\n", fp);
            break;
        }
    }
    if (!ok) {
        io.Fonts->AddFontDefault();
        io.Fonts->Build();
        printf("警告: 未找到中文字体文件，使用默认字体 (中文可能显示为?)\n");
    }

    ImGui_ImplGlfw_InitForOpenGL(g_window, true);
    ImGui_ImplOpenGL3_Init("#version 430");
    return true;
}

// =============================================================================
// 模型加载
// =============================================================================
static bool loadAllModels() {
    using namespace fs;
    path assetsDir = "assets";
    if (!exists(assetsDir)) assetsDir = "../assets";
    if (!exists(assetsDir)) {
        fprintf(stderr, "致命错误: 找不到 assets/ 目录\n"); return false;
    }
    path basePath = assetsDir / "Neutral.obj";
    if (!exists(basePath)) {
        fprintf(stderr, "致命错误: 基础模型不存在\n"); return false;
    }
    printf("\n══════════ 加载基础模型 ══════════\n");
    g_baseMesh = ModelLoader::load(basePath.string());
    printf("基础脸: %zu 顶点, %zu 索引\n",
           g_baseMesh.vertices.size(), g_baseMesh.indices.size());

    std::vector<path> exprFiles;
    for (const auto& e : directory_iterator(assetsDir))
        if (e.is_regular_file() && e.path().extension() == ".obj")
            if (e.path().stem() != "Neutral") exprFiles.push_back(e.path());
    std::sort(exprFiles.begin(), exprFiles.end());

    printf("\n══════════ 加载 %zu 个表情模型 ══════════\n", exprFiles.size());
    for (const auto& p : exprFiles) {
        std::string name = p.stem().string();
        try {
            MeshData expr = ModelLoader::load(p.string());
            if (!ModelLoader::verifyTopology(g_baseMesh, expr, name)) {
                fprintf(stderr, "跳过 %s: 拓扑不匹配\n", name.c_str()); continue;
            }
            ModelLoader::compareVertices(g_baseMesh, expr, name, 5);
            g_exprMeshes.push_back(std::move(expr));
            g_exprNames.push_back(name);
        } catch (const std::exception& e) {
            fprintf(stderr, "加载失败 %s: %s\n", name.c_str(), e.what());
        }
    }
    printf("\n══════════ 加载完成: %zu 个表情 ══════════\n\n", g_exprNames.size());
    g_weights.resize(g_exprNames.size(), 0.0f);
    return !g_exprNames.empty();
}

// =============================================================================
// GPU 上传
// =============================================================================
static void uploadToGPU() {
    int N = (int)g_baseMesh.vertices.size(), E = (int)g_exprNames.size();

    auto bv = ModelLoader::toVec4(g_baseMesh.vertices);
    g_ssboBase = std::make_unique<SSBO>();
    g_ssboBase->upload(bv, GL_STATIC_DRAW);
    g_ssboBase->bindBase(0);
    printf("[SSBO 0] 基础位置: %zu vec4\n", bv.size());

    std::vector<glm::vec4> allDeltas; allDeltas.reserve(N * E);
    for (int e = 0; e < E; ++e) {
        auto d = ModelLoader::computeDeltasVec4(g_baseMesh, g_exprMeshes[e]);
        allDeltas.insert(allDeltas.end(), d.begin(), d.end());
    }
    g_ssboDeltas = std::make_unique<SSBO>();
    g_ssboDeltas->upload(allDeltas, GL_STATIC_DRAW);
    g_ssboDeltas->bindBase(1);
    printf("[SSBO 1] Delta: %d x %d = %zu vec4\n", E, N, allDeltas.size());

    auto nv = ModelLoader::toVec4(g_baseMesh.normals);
    g_ssboNormals = std::make_unique<SSBO>();
    g_ssboNormals->upload(nv, GL_STATIC_DRAW);
    g_ssboNormals->bindBase(2);
    printf("[SSBO 2] 基础法线: %zu vec4\n", nv.size());

    g_vao = std::make_unique<VertexArray>();
    g_vao->setIndexData(g_baseMesh.indices.data(),
                        g_baseMesh.indices.size() * sizeof(GLuint), GL_STATIC_DRAW);
    printf("[GPU] 上传完成: %d 顶点, %d 索引, %d 表情\n",
           N, (int)g_baseMesh.indices.size(), E);
}

// =============================================================================
// ImGui 控制面板
// =============================================================================
static void renderUI() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(440, 750), ImGuiCond_FirstUseEver);
    ImGui::Begin("人脸表情控制面板", nullptr, ImGuiWindowFlags_NoSavedSettings);

    ImGui::Text("GPU 着色器存储缓冲区 | OpenGL 4.3 核心渲染");
    ImGui::Separator();
    ImGui::Spacing();

    // ---- 预设表情 ----
    ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "—— 预设表情 ——");
    ImGui::Spacing();

    if (ImGui::Button("重置", ImVec2(90, 32))) resetAll();
    ImGui::SameLine();
    if (ImGui::Button("微笑", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"mouthSmileLeft",1.0f},{"mouthSmileRight",1.0f},{"cheekSquintLeft",0.4f},{"cheekSquintRight",0.4f}});
    ImGui::SameLine();
    if (ImGui::Button("大笑", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"mouthSmileLeft",1.2f},{"mouthSmileRight",1.2f},{"cheekSquintLeft",0.8f},{"cheekSquintRight",0.8f},{"jawOpen",0.3f}});
    ImGui::SameLine();
    if (ImGui::Button("悲伤", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"mouthFrownLeft",1.0f},{"mouthFrownRight",1.0f},{"browInnerUp",1.0f},{"mouthShrugLower",0.5f}});

    if (ImGui::Button("愤怒", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"browDownLeft",1.0f},{"browDownRight",1.0f},{"mouthFrownLeft",0.8f},{"mouthFrownRight",0.8f},{"noseSneerLeft",0.7f},{"noseSneerRight",0.7f},{"jawForward",0.3f}});
    ImGui::SameLine();
    if (ImGui::Button("惊讶", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"browOuterUpLeft",1.0f},{"browOuterUpRight",1.0f},{"browInnerUp",1.0f},{"jawOpen",1.0f},{"eyeWideLeft",0.6f},{"eyeWideRight",0.6f}});
    ImGui::SameLine();
    if (ImGui::Button("恐惧", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"eyeWideLeft",1.0f},{"eyeWideRight",1.0f},{"browInnerUp",1.2f},{"mouthFunnel",0.7f},{"jawOpen",0.3f}});
    ImGui::SameLine();
    if (ImGui::Button("厌恶", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"noseSneerLeft",1.0f},{"noseSneerRight",1.0f},{"browDownLeft",0.6f},{"browDownRight",0.6f},{"mouthUpperUpLeft",0.5f},{"mouthUpperUpRight",0.5f}});

    if (ImGui::Button("眨眼", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"eyeBlinkLeft",0.7f},{"eyeBlinkRight",1.0f},{"mouthSmileLeft",0.3f},{"mouthSmileRight",0.3f}});
    ImGui::SameLine();
    if (ImGui::Button("亲吻", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"mouthPucker",1.0f},{"mouthFunnel",0.5f}});
    ImGui::SameLine();
    if (ImGui::Button("思考", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"browInnerUp",1.0f},{"eyeLookUpLeft",0.5f},{"eyeLookUpRight",0.5f},{"mouthShrugUpper",0.6f}});
    ImGui::SameLine();
    if (ImGui::Button("张嘴", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {{"jawOpen",1.0f}});

    // 强强: 嘴唇闭合-1 + 下颌张开+1 + 嘴唇前噘-1 + 眼眉极度夸张
    if (ImGui::Button("!?强强!?", ImVec2(90, 32)))
        setWeightsBySubstr(g_exprNames, {
            {"mouthClose",        -1.0f},
            {"jawOpen",            1.0f},
            {"mouthPucker",       -1.0f},
            {"browOuterUpLeft",    2.0f}, {"browOuterUpRight",    2.0f},
            {"browInnerUp",        2.0f},
            {"eyeWideLeft",        2.0f}, {"eyeWideRight",        2.0f}});

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "—— 表情权重 (拖拽调节, 双击归零) ——");
    ImGui::Spacing();

    auto hasPrefix = [](const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; };

    ImGui::BeginChild("滑块滚动区", ImVec2(0, 0), true);

    struct { const char* label; const char* prefix; } cats[] = {
        {"眼睛", "eye"}, {"眉毛", "brow"}, {"嘴部", "mouth"},
        {"脸颊", "cheek"}, {"鼻子", "nose"}, {"下颚", "jaw"},
    };
    for (const auto& cat : cats) {
        int cnt = 0;
        for (const auto& n : g_exprNames) if (hasPrefix(n, cat.prefix)) ++cnt;
        if (!cnt) continue;
        if (ImGui::CollapsingHeader(cat.label, ImGuiTreeNodeFlags_DefaultOpen)) {
            for (size_t i = 0; i < g_exprNames.size(); ++i) {
                if (!hasPrefix(g_exprNames[i], cat.prefix)) continue;
                ImGui::PushID((int)i);
                ImGui::SliderFloat(getChineseName(g_exprNames[i]), &g_weights[i], -1.0f, 2.0f, "%.3f");
                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) g_weights[i] = 0.0f;
                ImGui::PopID();
            }
        }
    }
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 1.0f, 1.0f), "—— 渲染设置 ——");
    const char* modes[] = {"着色模式", "法线可视化", "线框模式"};
    ImGui::Combo("渲染模式", &g_renderMode, modes, 3);
    if (ImGui::Checkbox("线框叠加", &g_wireframe))
        glPolygonMode(GL_FRONT_AND_BACK, g_wireframe ? GL_LINE : GL_FILL);
    ImGui::SliderFloat("环境光", &g_ambient, 0.0f, 1.0f);
    ImGui::SliderFloat("高光强度", &g_specular, 0.0f, 1.0f);
    ImGui::SliderFloat("高光锐度", &g_shininess, 1.0f, 256.0f, "%.0f");
    ImGui::SliderFloat("模型缩放", &g_modelScale, 1.0f, 50.0f, "%.1f");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "模型信息");
    ImGui::Text("顶点: %zu | 三角面: %zu | 表情数: %zu",
                g_baseMesh.vertices.size(), g_baseMesh.indices.size() / 3, g_exprNames.size());
    ImGui::Text("帧率: %.1f", ImGui::GetIO().Framerate);
    ImGui::TextWrapped("操作: 左键拖拽=旋转 | 右键/滚轮=缩放 | 1/2/3=渲染模式 | Tab=线框 | R=重置全部");

    ImGui::End();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// =============================================================================
// 渲染循环
// =============================================================================
static void render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    g_camera.setPerspective((float)g_width, (float)g_height);

    g_shader->use();
    glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(g_modelScale));
    glm::mat4 mvp = g_camera.viewProjMatrix() * model;
    glm::mat3 nmat = glm::transpose(glm::inverse(glm::mat3(model)));

    g_shader->setMat4("uMVP", glm::value_ptr(mvp));
    g_shader->setMat4("uModel", glm::value_ptr(model));
    g_shader->setMat3("uNormalMatrix", glm::value_ptr(nmat));
    g_shader->setFloatArray("uWeights", g_weights.data(), (int)g_weights.size());
    g_shader->setInt("uNumExpressions", (int)g_exprNames.size());
    g_shader->setInt("uNumVertices", (int)g_baseMesh.vertices.size());
    g_shader->setVec3("uLightPos", g_lightPos.x, g_lightPos.y, g_lightPos.z);
    g_shader->setVec3("uLightColor", g_lightColor.x, g_lightColor.y, g_lightColor.z);
    g_shader->setVec3("uCameraPos", g_camera.eye().x, g_camera.eye().y, g_camera.eye().z);
    g_shader->setFloat("uAmbientStrength", g_ambient);
    g_shader->setFloat("uSpecularStrength", g_specular);
    g_shader->setFloat("uShininess", g_shininess);
    g_shader->setInt("uRenderMode", g_renderMode);

    g_vao->bind();
    glDrawElements(GL_TRIANGLES, (GLsizei)g_baseMesh.indices.size(), GL_UNSIGNED_INT, nullptr);
    g_vao->unbind();
    g_shader->unbind();

    renderUI();
    glfwSwapBuffers(g_window);
}

// =============================================================================
// 主函数
// =============================================================================
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);  // 设置控制台 UTF-8 编码，防止中文乱码
#endif
    printf("══════════════════════════════════════════\n");
    printf("  人脸 BlendShape 表情混合系统\n");
    printf("  OpenGL 4.3 | GPU SSBO | Assimp\n");
    printf("══════════════════════════════════════════\n\n");

    if (!initGLFW() || !initGL() || !initImGui()) return EXIT_FAILURE;
    if (!loadAllModels()) { fprintf(stderr, "致命错误: 无模型\n"); return EXIT_FAILURE; }

    try {
        fs::path vp = "shaders/blendshape.vert", fp = "shaders/blendshape.frag";
        if (!fs::exists(vp)) { vp = "../shaders/blendshape.vert"; fp = "../shaders/blendshape.frag"; }
        g_shader = std::make_unique<Shader>(vp, fp);
    } catch (const std::exception& e) {
        fprintf(stderr, "致命错误: 着色器加载失败 — %s\n", e.what()); return EXIT_FAILURE;
    }

    uploadToGPU();
    glViewport(0, 0, g_width, g_height);
    g_camera.setPerspective((float)g_width, (float)g_height);

    printf("\n══════════ 系统就绪 ══════════\n");
    printf("  已加载 %zu 个表情\n", g_exprNames.size());
    printf("  点击预设按钮或拖动滑块开始\n");
    printf("══════════════════════════════════════════\n\n");

    while (!glfwWindowShouldClose(g_window)) { glfwPollEvents(); render(); }

    printf("\n正在退出...\n");
    ImGui_ImplOpenGL3_Shutdown(); ImGui_ImplGlfw_Shutdown(); ImGui::DestroyContext();
    g_shader.reset(); g_vao.reset();
    g_ssboBase.reset(); g_ssboDeltas.reset(); g_ssboNormals.reset();
    glfwDestroyWindow(g_window); glfwTerminate();
    printf("再见!\n");
    return EXIT_SUCCESS;
}
