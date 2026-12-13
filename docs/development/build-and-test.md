# Windows 构建与测试

## 工具链与依赖

需要 Windows 11 x64 开发机、Git、PowerShell 7.4 或更新版本、Visual Studio 2022 或 Build Tools 2022（含 **使用 C++ 的桌面开发**、MSVC v143 x64 编译器和 Windows SDK）、CMake 3.27 或更新版本，以及可从 PATH 调用的 Python 3.12 和 `clang-format`。CI 使用 `windows-2022` 镜像，记录实际 CMake 编译器、Qt 和 `clang-format` 版本。镜像内维护版本随 GitHub 更新。

| 依赖 | 固定版本 | 用途、许可证和维护风险 |
| --- | --- | --- |
| Qt Widgets / Qt Test（`qtbase`） | `6.8.3`、`win64_msvc2022_64` | 界面与 UI 测试，来自同一套 Qt。开源许可选项含 LGPL-3.0，另有商业许可。升级时核对 Qt 插件、MSVC ABI 和部署清单。外部分发前需审查 Qt 及其随附组件的许可义务。 [Qt 许可说明](https://doc.qt.io/qt-6.8/licensing.html) |
| vcpkg | `ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0`（`2025.06.13`），引导程序版本 `2025-06-02` | MIT，使用同一个提交作为 checkout 和 manifest baseline。升级时核对 port 版本、编译器兼容性和公开下载。 [vcpkg 版本策略](https://learn.microsoft.com/en-us/vcpkg/users/versioning) |
| Catch2 | `3.8.1`，由 manifest baseline 解析 | BSL-1.0，单元测试框架，在 Windows 构建为静态库，仅链接测试程序。 [锁定的 port](https://github.com/microsoft/vcpkg/blob/ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0/ports/catch2/vcpkg.json) |
| spdlog / fmt | `1.15.3` / `11.0.2#1`，沿用 manifest baseline | MIT，分别负责诊断记录和格式化。日志模块通过头文件目标编译这两个库，Release 产物无需部署它们的 DLL。升级时核对 vcpkg 导出的 CMake 目标、宽字符路径与格式化行为。 [spdlog port](https://github.com/microsoft/vcpkg/blob/ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0/ports/spdlog/vcpkg.json) · [fmt port](https://github.com/microsoft/vcpkg/blob/ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0/ports/fmt/vcpkg.json) |
| PROJ | `9.6.2`，沿用 manifest baseline | MIT，提供离线 CRS 数据库和解析能力。SQLite 3.49.2（公有领域）提供数据库访问，nlohmann-json 3.12.0（MIT）是构建依赖。更新时需将库和 `proj.db` 一起升级。 [锁定的 port](https://github.com/microsoft/vcpkg/blob/ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0/ports/proj/vcpkg.json) |
| aqtinstall | `3.3.0` | MIT，安装官方 Qt 档案，仅用于构建环境。Python 传递依赖和 Qt 下载镜像会维护更新。 [aqtinstall 发行信息](https://pypi.org/project/aqtinstall/3.3.0/) |
| Actions | `checkout v5.0.0`、`upload-artifact v6.0.0`、`cache v6.1.0` | MIT，分别检出代码、保存产物和缓存 vcpkg 二进制包，工作流固定完整提交 SHA。使用 Node.js 24，升级时核对托管 Runner 与制品服务兼容性。 |

## 准备依赖

在仓库根目录运行以下 PowerShell 命令。在已有依赖的开发机上，可将 `WA_VCPKG_ROOT` 和 `WA_QT_ROOT` 指向对应的固定版本目录。

```powershell
$PSNativeCommandUseErrorActionPreference = $true
$dependencyRoot = Join-Path (Get-Location) 'out/dependencies'
$env:WA_VCPKG_ROOT = Join-Path $dependencyRoot 'vcpkg'
$qtInstall = Join-Path $dependencyRoot 'qt'
$env:WA_QT_ROOT = Join-Path $qtInstall '6.8.3/msvc2022_64'
$manifest = Get-Content vcpkg.json -Raw | ConvertFrom-Json
$revision = $manifest.'builtin-baseline'

git init $env:WA_VCPKG_ROOT
git -C $env:WA_VCPKG_ROOT remote add origin https://github.com/microsoft/vcpkg.git
git -C $env:WA_VCPKG_ROOT fetch --depth 1 origin $revision
git -C $env:WA_VCPKG_ROOT checkout --detach FETCH_HEAD
git -C $env:WA_VCPKG_ROOT rev-parse HEAD
& "$env:WA_VCPKG_ROOT/bootstrap-vcpkg.bat" -disableMetrics
& "$env:WA_VCPKG_ROOT/vcpkg.exe" version

python -m pip install 'aqtinstall==3.3.0'
python -m aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 --outputdir $qtInstall --archives qtbase
& "$env:WA_QT_ROOT/bin/qmake.exe" -query QT_VERSION
```

## 格式、构建与测试

在同一终端中使用仓库预设。CI 运行相同的格式、配置、构建和测试命令，每次在全新的构建目录中运行。

```powershell
$sources = git ls-files -- '*.cpp' '*.h'
clang-format --version
clang-format --dry-run --Werror $sources

cmake --preset windows-x64
cmake --build --preset windows-x64-release

$reportDirectory = Join-Path (Get-Location) 'out/build/windows-x64/reports'
New-Item -ItemType Directory -Force $reportDirectory | Out-Null
ctest --preset windows-x64-release --output-on-failure --no-tests=error `
  --output-junit "$reportDirectory/ctest-junit.xml" --output-log "$reportDirectory/ctest.log"
```

全量 CTest 包含 `unit.build_contract`、`ui.main_window`、三项 `integration.app_logging.*`、`unit.planet_definition` 和四项 `integration.project_manifest.*`。Qt Widgets 用例通过原生 Windows 平台插件运行。清单测试使用独立临时目录和手写 JSON 样例，并在 Windows 上拒绝目标文件的删除共享以验证提交失败。验证空测试筛选时，以下命令应输出 `No tests were found` 并返回非零退出码。

```powershell
ctest --preset windows-x64-release -R '^__no_world_architect_tests__$' --no-tests=error
```

单独运行项目清单相关测试时使用同一 Release 预设。字段和错误语义见 [项目清单格式](../data/project-format.md)。

```powershell
ctest --preset windows-x64-release --output-on-failure --no-tests=error -R '^(unit\.planet_definition|integration\.project_manifest\.)'
```

从开发机直接启动时，在当前终端加入 Qt DLL 和 Windows 平台插件路径。

```powershell
$env:PATH = "$env:WA_QT_ROOT/bin;$env:PATH"
$env:QT_QPA_PLATFORM_PLUGIN_PATH = "$env:WA_QT_ROOT/plugins/platforms"
& './out/build/windows-x64/src/app/Release/WorldArchitect.exe'
```

## 应用日志

在文件资源管理器地址栏输入 `%LOCALAPPDATA%\WorldArchitect\logs`，用文本编辑器打开 `WorldArchitect.log`。应用追加写入日志，正常退出时刷新。每行包含本地时间及 UTC 偏移、级别、模块和消息。附加 Visual Studio 调试器时，可在“输出”窗口查看同格式的 Windows 调试消息。

应用启动时若无法定位或创建日志目录，或无法打开日志文件，窗口显示后会出现一次中文提示。关闭提示后可继续使用并退出应用，诊断仍发送到可用的 Windows 调试输出。错误记录和提示使用受控的操作与结果，完整文件路径、原始异常和凭据不进入日志。日志保存在本机。

## 离线 PROJ 验证

Windows Release 目录随包包含 PROJ、SQLite DLL、`share/proj/proj.db` 和 `proj.ini`。PROJ 构建关闭可选网络与 TIFF 功能。Geo Engine 按发布目录设置数据库的绝对路径，并禁用该上下文的网络。发布核对会将工作目录移至 Runner 临时目录、将 PATH 限定为系统目录，并将 PROJ 环境变量指向不可用的数据目录。从待发布目录完成 EPSG:4326 解析后，核对用的程序会从归档中移除。

```powershell
ctest --preset windows-x64-release --output-on-failure --no-tests=error -R '^integration\.proj\.offline_runtime$'
```

## Windows 依赖缓存

普通 PR 和 main 推送使用 GitHub Actions Cache。缓存路径仅含当前作业的 vcpkg 文件提供程序生成的二进制包。清单、预设、辅助 CMake 文件、叠加端口和 triplet 参与哈希。键还包含 Windows 镜像系列、架构、宿主和目标 triplet、MSVC 工具集和编译器文件摘要、Qt 版本与 vcpkg baseline。普通源码变动不清空依赖缓存。变更缓存格式时递增键前缀中的版本。

只按完整键恢复，vcpkg 仍逐包校验 ABI。缺包时从源码编译。全部验证和上传成功后，main 写入默认分支作用域，同仓 PR 仅写自己的合并引用，外部 PR 不执行保存步骤。main 无法读取 PR 的缓存。保留 `pull_request` 事件及只读仓库权限。严禁缓存工作区、下载目录、凭据、用户目录或项目数据。Qt 安装在基线仅耗时 27 秒，暂不缓存。

## 冷构建与耗时核对

在 Actions → Windows CI → Run workflow 手动运行，或等待每月 1 日 03:17 UTC（北京时间 11:17） 的定时验证。两者均保留 `VCPKG_BINARY_SOURCES=clear`，不读写 Actions 缓存。合并前可在 PR 标题开头加 `[cold]` 再开 PR 或推送，走同一路径。仅编辑标题不会触发运行。普通 PR 新提交会取消该 PR 的旧常规验证，转为可审阅时也运行。每次冷构建和 main 推送独立运行，预算 90 分钟。

核对相同提交的无缓存、首次填充及两次独立命中作业。先看 Restore / Save 步骤的键，再看 Configure 的 vcpkg 恢复包数、GDAL 和 PROJ 的安装记录及是否出现源码构建。不能将外层命中直接当成 ABI 命中。记录作业起止、配置、Release 编译与 CTest 时长，核对完整 JUnit、空选集退出 8、离线 PROJ、发布目录 GeoTIFF 样例读取日志和两个下载产物。热作业目标为各 10 分钟以内。

## GitHub Actions 产物与分支保护

Windows CI 对目标分支为 `main` 的 PR 和 `main` 上的 push 执行。工作流依赖公开的依赖源和 `contents: read`，无需自定义 Secrets。打开对应 PR 最新提交的 Actions 运行，在 **Artifacts** 中下载 `windows-x64-test-reports`，其中包含 CTest 日志、JUnit XML、零测试验证日志和发布探针的 geotiff-release-probe.log。测试失败时仍上传已生成的报告。成功运行提供 `windows-x64-release`，可按 [README](../../README.md) 启动。

首轮基线的 `main` 未启用分支保护，GitHub Rulesets API 对该私有仓库返回套餐限制。所有改动走 PR，由 B 核对结论和 PR 最新提交的 CI，用户决定合并。仓库设置支持时，配置 PR 审查、Windows CI 必须通过和禁止强推。
