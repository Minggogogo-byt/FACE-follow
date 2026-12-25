# 云台人脸跟踪（EchoEye）

C++ 视觉跟踪学习项目，目前支持点击选定人脸、相邻帧位置匹配、中心偏移和死区显示。匹配不明确时显示 TARGET LOST。当前尚未接入舵机，也不具备身份识别能力。

## 项目结构

- `src/main.cpp` 保存当前版本源码，后续功能持续修改这个文件。
- `models/` 保存人脸检测模型，文件内保留原始授权说明。
- `CMakeLists.txt` 提供通用的 CMake 构建入口。
- `build.ps1` 提供当前 Windows 电脑的编译和自测入口。
- `start.cmd` 启动编译后的程序。

## 本机编译和运行

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
.\start.cmd
```

`build.ps1` 默认使用原项目 work 文件夹中的 OpenCV/编译运行库，以及 D 盘的 MinGW 编译器。移动依赖后通过 `-DependencyRoot` 和 `-Compiler` 指定新路径。换电脑也可以使用 CMake，并通过 OpenCV_DIR 指定匹配编译器的 OpenCV 开发包。

编译产物位于 build 文件夹，不提交到 GitHub。当前编译自测检查目标匹配逻辑，摄像头表现需要实际操作验收。

## 使用方法

点击人脸框选择目标，R 释放目标，Q 或 Esc 退出，方括号调整死区宽度。多人交叉或遮挡仍可能导致丢失或错误匹配。

## 版本管理

每个版本修改固定路径中的源码，完成测试后提交到 main，使用版本标签记录已完成版本。旧代码通过 Git 历史查阅，无需为每版新建源码文件夹。

历史 v0.1 提交为 e68d6eb，历史 v0.2 提交为 96a40c8。这些提交中的目录保留原始布局。当前整理不会改写已发布的历史。

后续在 GitHub 的提交详情中查看同一文件的逐行差异，或在本地运行 `git diff HEAD~1 HEAD -- src/main.cpp`。本次目录迁移还包含路径调整和旧重复文件清理。
