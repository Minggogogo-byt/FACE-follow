# EchoEye C++ 实验 01

这版程序用 C++ 重写了摄像头、人脸框、中心偏差和死区显示逻辑。它暂时不接舵机，也不会保存摄像头画面。

源码在 `main.cpp`。先看 `calculate_position`，它只做三件事：求人脸中心、求相对画面中心的偏差、判断是否在死区内。

## 本机启动

双击 `start.cmd`，或者在 PowerShell 中执行它的完整路径。程序已编译，运行时需要同目录中的 DLL 文件和 models 文件夹，请一起保留。

## 本机重新编译

在 PowerShell 中运行 `powershell -NoProfile -ExecutionPolicy Bypass -File`，后面接 `build.ps1` 的完整路径。此脚本只对当前进程设置编译所需环境，结束时恢复。依赖本机已有的 `D:\Dev-Cpp\MinGW64` 和项目 work 目录中的配套库。

七组坐标及边界自测已经通过。真实摄像头画面仍需交互测试。

## 其他电脑的依赖

- C++17 编译器
- OpenCV C++ 开发包，包含 `core`、`imgproc`、`highgui`、`objdetect` 和 `videoio`

## 编译示例

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## 运行示例

```powershell
.\build\Release\echoeye.exe .\models\haarcascade_frontalface_default.xml
```

按 `[`、`]` 调整死区宽度，按 `Q` 或 `Esc` 退出。

## 先做无摄像头自测

```powershell
.\build\Release\echoeye.exe --self-test
```

这一步只检查坐标和死区判断，不需要打开摄像头。
