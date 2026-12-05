# Windows 构建与测试

## 工具链与依赖

需要 Windows 11 x64 开发机、Git、PowerShell 7.4 或更新版本、Visual Studio 2022 或 Build Tools 2022（含 **使用 C++ 的桌面开发**、MSVC v143 x64 编译器和 Windows SDK）、CMake 3.27 或更新版本，以及可从 PATH 调用的 Python 3.12 和 `clang-format`。CI 使用 `windows-2022` 镜像，记录实际 CMake 编译器、Qt 和 `clang-format` 版本。镜像内维护版本随 GitHub 更新。

| 依赖 | 固定版本 | 用途、许可证和维护风险 |
| --- | --- | --- |
| Qt Widgets / Qt Test（`qtbase`） | `6.8.3`、`win64_msvc2022_64` | 界面与 UI 测试，来自同一套 Qt。开源许可选项含 LGPL-3.0，另有商业许可。升级时核对 Qt 插件、MSVC ABI 和部署清单。外部分发前需审查 Qt 及其随附组件的许可义务。 [Qt 许可说明](https://doc.qt.io/qt-6.8/licensing.html) |
| vcpkg | `ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0`（`2025.06.13`），引导程序版本 `2025-06-02` | MIT，使用同一个提交作为 checkout 和 manifest baseline。升级时核对 port 版本、编译器兼容性和公开下载。 [vcpkg 版本策略](https://learn.microsoft.com/en-us/vcpkg/users/versioning) |
| Catch2 | `3.8.1`，由 manifest baseline 解析 | BSL-1.0，单元测试框架，在 Windows 构建为静态库，仅链接测试程序。 [锁定的 port](https://github.com/microsoft/vcpkg/blob/ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0/ports/catch2/vcpkg.json) |
| aqtinstall | `3.3.0` | MIT，安装官方 Qt 档案，仅用于构建环境。Python 传递依赖和 Qt 下载镜像会维护更新。 [aqtinstall 发行信息](https://pypi.org/project/aqtinstall/3.3.0/) |
| Actions | `checkout v5.0.0`、`upload-artifact v6.0.0` | MIT，分别检出代码和保存产物，工作流固定完整提交 SHA。使用 Node.js 24，升级时核对托管 Runner 与制品服务兼容性。 |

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

在同一终端中使用仓库预设。CI 运行相同的格式、配置、构建和测试命令，并关闭 vcpkg 二进制缓存以验证冷构建。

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

CTest 应报告 `unit.build_contract` 和 `ui.main_window` 两项通过。UI 测试使用原生 Windows 平台插件。验证空测试筛选时，以下命令应输出 `No tests were found` 并返回非零退出码。

```powershell
ctest --preset windows-x64-release -R '^__no_world_architect_tests__$' --no-tests=error
```

从开发机直接启动时，在当前终端加入 Qt DLL 和 Windows 平台插件路径。

```powershell
$env:PATH = "$env:WA_QT_ROOT/bin;$env:PATH"
$env:QT_QPA_PLATFORM_PLUGIN_PATH = "$env:WA_QT_ROOT/plugins/platforms"
& './out/build/windows-x64/src/app/Release/WorldArchitect.exe'
```

## GitHub Actions 产物与分支保护

Windows CI 对目标分支为 `main` 的 PR 和 `main` 上的 push 执行。工作流依赖公开的依赖源和 `contents: read`，无需自定义 Secrets。打开对应 PR 最新提交的 Actions 运行，在 **Artifacts** 中下载 `windows-x64-test-reports`，其中包含 CTest 日志、JUnit XML 和零测试验证日志。测试失败时仍上传已生成的报告。成功运行提供 `windows-x64-release`，可按 [README](../../README.md) 启动。

首轮基线的 `main` 未启用分支保护，GitHub Rulesets API 对该私有仓库返回套餐限制。所有改动走 PR，由 B 核对结论和 PR 最新提交的 CI，用户决定合并。仓库设置支持时，配置 PR 审查、Windows CI 必须通过和禁止强推。
