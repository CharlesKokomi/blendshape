# 人脸 BlendShape 表情混合系统

基于 **OpenGL 4.3 + GPU SSBO** 的实时 3D 人脸表情线性混合系统。加载 52 个 ARKit 标准人脸模型，在 GPU 端并行完成顶点形变叠加，通过 Dear ImGui 面板实现交互式表情混合。

---

## 快速开始

### 环境要求

- Windows 10/11
- [MSYS2](https://www.msys2.org/) (UCRT64 环境)
- GCC 15+ / MSVC 2022+
- CMake 3.20+
- Python 3（仅首次生成 GLAD 时需要）

### 1. 克隆仓库

```bash
git clone https://github.com/CharlesKokomi/blendshape.git
cd blendshape
```

### 2. 安装依赖 (MSYS2 UCRT64 终端)

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc \
          mingw-w64-ucrt-x86_64-cmake \
          mingw-w64-ucrt-x86_64-ninja \
          mingw-w64-ucrt-x86_64-glfw \
          mingw-w64-ucrt-x86_64-glm \
          mingw-w64-ucrt-x86_64-assimp \
          mingw-w64-ucrt-x86_64-python
```

### 3. 生成 GLAD (OpenGL 加载器，仅首次)

```bash
pip install glad
python -m glad --generator=c --spec=gl --api="gl=4.3" --profile=core \
               --out-path=src/glad --reproducible --omit-khrplatform
```

> `src/glad/include/KHR/khrplatform.h` 已包含在仓库中，无需额外操作。

### 4. 编译

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release -j$(nproc)
```

### 5. 运行

```bash
cd build && ./BlendShapeFaceSystem.exe
```

---

## 操作说明

| 操作 | 效果 |
|------|------|
| 鼠标左键拖拽 | 绕人脸旋转 |
| 鼠标右键拖拽 / 滚轮 | 拉近 / 拉远 |
| `1` `2` `3` | 切换渲染模式（着色 / 法线 / 线框） |
| `Tab` | 线框叠加开关 |
| `R` | 重置相机视角 |
| ImGui 面板 | 拖动滑块调节表情、点击预设按钮 |

---

## 预设表情

| 按钮 | 效果 | 涉及的主要通道 |
|------|------|---------------|
| 重置 | 回到中性脸 | — |
| 微笑 | 双嘴角上扬 | mouthSmile + cheekSquint |
| 大笑 | 张嘴笑 | 微笑 + jawOpen |
| 悲伤 | 嘴角下垂 + 眉心抬起 | mouthFrown + browInnerUp |
| 愤怒 | 眉沉 + 嘴撇 + 鼻翼上提 | browDown + mouthFrown + noseSneer |
| 惊讶 | 眉挑 + 嘴张 + 眼大 | browUp + jawOpen + eyeWide |
| 恐惧 | 眼大 + 圆唇 + 张嘴 | eyeWide + browInnerUp + mouthFunnel |
| 厌恶 | 鼻翼上提 + 眉沉 + 上唇抬 | noseSneer + browDown + mouthUpperUp |
| 眨眼 | 单眼眨 + 微翘嘴角 | eyeBlink + mouthSmile |
| 亲吻 | 嘴唇收缩 + 前噘 | mouthPucker + mouthFunnel |
| 思考 | 眉抬 + 向上看 + 唇耸 | browInnerUp + eyeLookUp + mouthShrug |
| **!?强强!?** | 极限夸张惊讶 | mouthClose(-1) + jawOpen(1) + mouthPucker(-1) + eyeWide(2) + brow(2) |

---

## 模型资产

本项目使用的 52 个 ARKit 人脸 BlendShape OBJ 模型来自开源仓库：

**[suchipi/arkit-face-blendshapes](https://github.com/suchipi/arkit-face-blendshapes)**

位于仓库 `src/models/` 目录下，包含：

- `Neutral.obj` — 基础中性脸（1220 顶点，2304 三角面）
- 51 个表情目标 OBJ — 涵盖眼睛、眉毛、嘴部、脸颊、鼻子、下颚共 6 个区域

所有模型共享完全一致的拓扑结构，符合 ARKit 标准 52 通道 BlendShape 规范。

---

## 核心原理

### 渲染公式

```
P_final = P_base + Σ(W_i × ΔP_i)

P_base = Neutral.obj 顶点坐标
ΔP_i   = 表情 i 与基础脸的顶点偏移 (Target_i − Base)
W_i    = 用户通过滑块控制的混合权重 (-1.0 ~ 2.0)
```

### 数据流

```
52 OBJ ──Assimp──→ MeshData(CPU) ──Delta预计算──→ SSBO(GPU) ──→ Vertex Shader ──→ Fragment Shader ──→ 屏幕
                                                                       ↑
                                                              uniform 权重 (ImGui)
```

- **CPU 端**：启动时加载所有 OBJ 一次，预计算 51×1220=62220 个 Delta 向量，转 vec4 上传 GPU
- **GPU 端**：顶点着色器对 1220 个顶点并行执行 `P_base + Σ(W_i × ΔP_i)`，每帧自动完成
- **ImGui**：滑块/按钮修改权重 → `uniform float uWeights[64]` → 着色器实时生效

---

## 项目结构

```
blendshape/
├── CMakeLists.txt              # CMake 构建配置
├── README.md
├── assets/                     # 52 个 ARKit .obj 模型
│   ├── Neutral.obj             # 基础脸 (1220顶点, 2304三角面)
│   └── *.obj                   # 51 个表情目标
├── shaders/
│   ├── blendshape.vert         # 顶点着色器 — GPU SSBO BlendShape
│   └── blendshape.frag         # 片元着色器 — Blinn-Phong 光照
├── src/
│   ├── main.cpp                # 主入口 + ImGui 面板 + 渲染循环
│   ├── Shader.h / .cpp         # RAII 着色器封装 (编译/链接/Uniform)
│   ├── VertexArray.h / .cpp    # RAII VAO/VBO/EBO 封装
│   ├── SSBO.h                  # GPU 着色器存储缓冲区 RAII 封装
│   ├── Camera.h                # 轨道相机 (鼠标交互)
│   ├── ModelLoader.h / .cpp    # Assimp 加载 + 拓扑校验 + Delta 计算
│   └── glad/                   # OpenGL 4.3 Core 函数加载器
└── .vscode/                    # VS Code 配置
    ├── settings.json            # CMake Tools 设置
    └── c_cpp_properties.json    # IntelliSense 头文件路径
```

---

## 技术栈

| 组件 | 说明 |
|------|------|
| OpenGL 4.3 Core | 渲染管线 + SSBO 着色器存储缓冲区 |
| GLFW 3.4 | 跨平台窗口 + OpenGL 上下文 + 输入 |
| GLAD | OpenGL 4.3 函数指针自动生成器 |
| GLM 1.0 | 矩阵/向量运算 (MVP 变换、法线矩阵) |
| Assimp 6.0 | OBJ 文件解析 (顶点/法线/索引) |
| Dear ImGui 1.91 | 实时 UI 调试面板 |
| CMake 3.20+ | 跨平台构建系统 |
| C++20 | RAII、智能指针、结构化绑定 |

---

## 关键技术点

1. **GPU 端并行混合** — 顶点着色器中完成 BlendShape 公式，GPU 并行处理全部 1220 个顶点
2. **SSBO 大容量传输** — 使用着色器存储缓冲区承载 ~1MB Delta 数据（远超 Uniform Buffer 64KB 上限）
3. **std430 对齐修复** — GLSL `vec3` 在 std430 布局中按 16 字节对齐，C++ 端统一用 `vec4`(w=0) 匹配
4. **严格拓扑校验** — 每个表情加载时比对顶点/索引数量，打印前 5 顶点 Delta 供人工审核
5. **RAII 资源管理** — Shader / VertexArray / SSBO 均构造时申请、析构时自动释放 GPU 资源

---

## VS Code 开发

安装 [CMake Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools) 插件后：

| 快捷键 | 功能 |
|--------|------|
| `F7` | 编译 |
| `Shift+F5` | 运行 |

首次打开需执行 `Ctrl+Shift+P` → `CMake: Delete Cache and Reconfigure`。

---

## 许可

MIT License
