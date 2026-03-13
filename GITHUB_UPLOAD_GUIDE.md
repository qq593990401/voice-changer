# GitHub 上传指南

## 第一步：在 GitHub 网页创建仓库

1. 打开 https://github.com/new
2. 填写仓库名称（如 `voice-changer`）
3. 选择 "Public" 或 "Private"
4. **不要勾选** "Add a README file"
5. **不要勾选** "Add .gitignore"
6. 点击 "Create repository"

创建成功后，页面会显示仓库地址，类似于：
```
https://github.com/你的用户名/voice-changer.git
```

---

## 第二步：在本地上传代码

打开 PowerShell 或命令提示符，运行以下命令：

```powershell
# 1. 进入项目目录
cd "你的项目路径\voicechanger"

# 2. 初始化 Git（如果还没有初始化）
git init

# 3. 添加所有文件
git add .

# 4. 提交代码
git commit -m "Initial commit: Voice Changer with WASAPI audio engine"

# 5. 关联 GitHub 仓库（替换为你的仓库地址）
git remote add origin https://github.com/你的用户名/voice-changer.git

# 6. 推送到 GitHub
git push -u origin main
```

---

## 第三步：在 Windows 上下载并编译

### 1. 克隆仓库
```powershell
git clone https://github.com/你的用户名/voice-changer.git
cd voice-changer
```

### 2. 安装 Python 依赖
```powershell
pip install -r requirements.txt
```

### 3. 安装 Build Tools
需要安装：
- [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/)（勾选 "Desktop development with C++"）
- [CMake](https://cmake.org/download/)

### 4. 编译 C++ 核心
```powershell
# 创建 build 目录
mkdir build
cd build

# 配置（使用 Visual Studio）
cmake .. -G "Visual Studio 17 2022" -A x64

# 编译
cmake --build . --config Release
```

### 5. 复制生成的模块
编译完成后，将以下文件复制到 `python` 目录：
- `build/Release/voice_engine.pyd`（如果是 Python 3.9+）

### 6. 运行应用
```powershell
cd python
python app.py
```

---

## 第四步：配合虚拟声卡使用

1. 下载安装 [VB-Audio Virtual Cable](https://vb-audio.com/Cable/)
2. 在 Windows 声音设置中：
   - 将 "VB-Audio Virtual Cable" 设为默认输出设备
3. 在变声器中设置输出设备为 "VB-Audio Virtual Cable"
4. 在游戏/微信等应用中，将麦克风改为 "CABLE Input"

---

## 文件结构说明

```
voice-changer/
├── core/                    # C++ 核心代码
│   ├── audio_engine.h/cpp  # WASAPI 音频引擎
│   ├── voice_processor.h/cpp # 变声处理
│   ├── pitch_shift.h/cpp    # WSOLA 变调
│   ├── noise_reduction.h/cpp # 降噪
│   └── pybind_module.cpp    # Python 绑定
├── python/
│   ├── ui/main_window.py    # 主界面
│   ├── voice_manager.py     # 音色管理
│   └── app.py               # 入口
├── voices/                  # 音色包
├── CMakeLists.txt           # 构建配置
├── requirements.txt         # Python 依赖
└── README.md               # 说明文档
```
