# World Architect

面向 Windows 11 x64 的本地静态虚构世界编辑器。Phase 0 提供最小 Qt 主窗口、本地应用日志，以及可重复执行的 Windows 构建与测试流程。

- [构建、测试与格式检查](docs/development/build-and-test.md)
- [应用日志位置与查看方法](docs/development/build-and-test.md#应用日志)
- [当前模块结构](docs/architecture/architecture.md)
- [开发主规格 V1.0](docs/MASTER_DEVELOPMENT_SPEC_V1.md)

在 GitHub Actions 中打开对应提交的 **Windows CI** 成功运行，从 **Artifacts** 下载 `windows-x64-release`。解压整个目录，安装 [Microsoft Visual C++ v14 Redistributable x64](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/) 后双击 `WorldArchitect.exe`。运行时保留同目录下的 Qt DLL 和 `platforms` 子目录。该产物用于本轮验收。
