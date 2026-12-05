# Phase 0 工程结构

当前应用采用 [开发主规格 §3–4](../MASTER_DEVELOPMENT_SPEC_V1.md) 定义的模块化单体。可执行程序链接 UI 库，UI 库链接 Qt Widgets。

| 目录 | 职责 |
| --- | --- |
| `src/app/` | 桌面应用入口。创建 `QApplication`、显示主窗口并运行事件循环。 |
| `src/ui/` | Qt Widgets 界面。首轮包含可启动、可关闭的 `MainWindow`。 |
| `tests/unit/` | 使用 Catch2 验证构建目标为 x64 且启用了 C++20。 |
| `tests/ui/` | 使用 Qt Test 创建生产代码中的 `MainWindow`，验证窗口显示、关闭和事件循环退出。 |

后续交互通过 Application 层调用用例。领域类型与规则归 Domain，投影和栅格采样等计算归 Geo Engine，项目文件、SQLite 访问与迁移归 Storage。UI 层通过这些模块的应用接口访问业务能力。地图渲染由独立 Rendering 模块负责。
