# 实时变声器 (Voice Changer)

一个 Windows 平台超低延迟实时变声器应用。

## 功能特点

- **超低延迟**: < 20ms 延迟
- **实时变声**: 麦克风输入实时处理
- **多种音效**: 音调调节、混响、回声
- **音色包**: 预设多种音色 (机器人、卡通、低沉等)
- **系统级输出**: 可配合虚拟声卡使用

## 技术栈

- **C++ 核心**: WASAPI 音频引擎 + WSOLA 变调算法
- **Python 绑定**: PyBind11
- **UI**: PyQt6

## 项目结构

```
voicechanger/
├── core/                  # C++ 核心代码
│   ├── audio_engine.cpp  # WASAPI 音频引擎
│   ├── voice_processor.cpp # 变声处理
│   ├── pitch_shift.cpp   # WSOLA 变调
│   └── pybind_module.cpp # Python 绑定
├── python/
│   ├── ui/main_window.py # 主界面
│   ├── voice_manager.py  # 音色管理
│   └── app.py            # 入口
├── voices/               # 音色包
└── CMakeLists.txt        # 构建配置
```

## 构建方法

### 前置要求

- Windows 10/11
- Visual Studio 2022
- CMake 3.15+
- Python 3.9+

### 步骤

1. **安装 Python 依赖**:
```bash
pip install -r requirements.txt
```

2. **构建 C++ 核心**:
```bash
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

3. **复制生成的模块**:
将 `build/Release/voice_engine.pyd` 复制到 `python/` 目录

4. **运行应用**:
```bash
cd python
python app.py
```

## 使用方法

### 基本使用

1. 运行应用
2. 选择一个音色（如"机器人"）
3. 调整音调滑块
4. 点击"开始"按钮

### 配合虚拟声卡使用

推荐使用 VB-Audio Virtual Cable：

1. 下载安装 [VB-Audio Virtual Cable](https://vb-audio.com/Cable/)
2. 在变声器设置中将输出设备改为 "VB-Audio Virtual Cable"
3. 在需要使用的应用（如游戏、微信）中，将麦克风输入改为 "VB-Audio Virtual Cable Input"

## 延迟优化

- 缓冲区大小: 256 samples (约 5.3ms @ 48kHz)
- 处理延迟: ~5ms
- 总延迟: ~15ms

## 扩展开发

### 添加新的音色

在 `voices/` 目录添加 JSON 文件：

```json
{
  "name": "我的音色",
  "pitch_offset": 3,
  "formant_shift": 1,
  "volume": 1.0,
  "enable_reverb": true,
  "enable_echo": false
}
```

### 添加 AI 音色模型

可以在 `voice_processor.cpp` 中集成 RVC 或其他 AI 模型。

## 许可证

MIT License
