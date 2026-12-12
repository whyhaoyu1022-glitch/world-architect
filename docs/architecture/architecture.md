# 工程结构

当前应用采用 [开发主规格 §3–4](../MASTER_DEVELOPMENT_SPEC_V1.md) 定义的模块化单体。应用入口组合 UI 和日志组件，两个组件各自独立。

| 目录 | 职责 |
| --- | --- |
| `src/app/` | 创建 `QApplication` 并确定本地日志目录。协调启动、退出、日志生命周期和可恢复错误的统一处理。 |
| `src/ui/` | Qt Widgets 界面。负责主窗口和中文错误提示的显示。 |
| `src/infrastructure/logging/` | 使用 spdlog 记录受控的应用事件与错误。文件和 Windows 调试输出共享格式。 |
| `src/domain/` | 定义项目清单、星球模型、类地默认模板和字段校验，只依赖 Qt Core 值类型。 |
| `src/storage/` | 将领域模型与 v1 `project.json` 映射，处理校验错误、写入锁和原子提交。存储层依赖 Domain 与 Qt Core 文件接口。 |
| `src/geo/` | 提供双精度地理坐标和角度校验。规则见 [经纬度约定](geographic-coordinates.md)。 |
| `tests/unit/` | 使用 Catch2 验证 x64/C++20 构建契约和星球参数校验。 |
| `tests/ui/` | 使用 Qt Test 创建生产代码中的 `MainWindow`，验证窗口显示、关闭和事件循环退出。 |
| `tests/integration/` | 验证生产启动与关闭、统一错误入口、项目清单读写和失败保护。 |

日志组件向应用入口返回可枚举的日志文件错误。应用在窗口显示后调用同一错误入口，将操作代码写入诊断并将对应中文消息交给 UI。路径仅用于打开日志文件，日志组件的记录方法接收固定事件或错误枚举。

项目清单库由存储调用方使用。当前版本通过存储接口验证项目清单创建、重开和更新。字段与错误契约见 [项目清单格式](../data/project-format.md)。

后续交互通过 Application 层调用用例。领域类型与规则归 Domain，投影和栅格采样等计算归 Geo Engine，项目文件、SQLite 访问与迁移归 Storage。UI 层通过这些模块的应用接口访问业务能力。地图渲染由独立 Rendering 模块负责。
