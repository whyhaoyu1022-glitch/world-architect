# Phase 0 工程结构

当前应用采用 [开发主规格 §3–4](../MASTER_DEVELOPMENT_SPEC_V1.md) 定义的模块化单体。应用入口组合 UI 和日志组件，两个组件各自独立。

| 目录 | 职责 |
| --- | --- |
| `src/app/` | 创建 `QApplication` 并确定本地日志目录。协调启动、退出、日志生命周期和可恢复错误的统一处理。 |
| `src/ui/` | Qt Widgets 界面。负责主窗口和中文错误提示的显示。 |
| `src/infrastructure/logging/` | 使用 spdlog 记录受控的应用事件与错误。文件和 Windows 调试输出共享格式。 |
| `tests/unit/` | 使用 Catch2 验证构建目标为 x64 且启用了 C++20。 |
| `tests/ui/` | 使用 Qt Test 创建生产代码中的 `MainWindow`，验证窗口显示、关闭和事件循环退出。 |
| `tests/integration/` | 运行生产启动与关闭流程及统一错误入口，在独立临时目录核对文件、调试消息和提示。 |

日志组件向应用入口返回可枚举的日志文件错误。应用在窗口显示后调用同一错误入口，将操作代码写入诊断并将对应中文消息交给 UI。路径仅用于打开日志文件，日志组件的记录方法接收固定事件或错误枚举。

后续交互通过 Application 层调用用例。领域类型与规则归 Domain，投影和栅格采样等计算归 Geo Engine，项目文件、SQLite 访问与迁移归 Storage。UI 层通过这些模块的应用接口访问业务能力。地图渲染由独立 Rendering 模块负责。
