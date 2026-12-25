# Platform status / 平台状态

## English

- **Windows x64:** runnable portable release. The program uses Win32, Direct2D/DirectWrite, DWM, C++/WinRT and Windows-specific services.
- **Linux and macOS:** the Release workflow publishes source archives only (`win-island-<version>-linux-source.tar.gz` and `win-island-<version>-macos-source.tar.gz`). These archives are packaging targets, **not native ports or runnable builds**. They contain no executable, Wine, compatibility layer, or promise that the project builds on those systems.
- A genuine Linux/macOS release requires a separate port of window management, rendering, media/system APIs, settings UI, and platform-specific tests. No such port is included in v0.1.1.

The platform source archives and SHA-256 files are generated on their corresponding GitHub-hosted Linux/macOS runners. The Windows x64 ZIP remains the only runnable binary artifact in this release line.

## 简体中文

- **Windows x64：**提供可运行的便携版。程序依赖 Win32、Direct2D/DirectWrite、DWM、C++/WinRT 及 Windows 专属系统服务。
- **Linux 和 macOS：**Release 工作流只发布源码归档（`win-island-<版本>-linux-source.tar.gz`、`win-island-<版本>-macos-source.tar.gz`）。它们只是对应平台 runner 上生成的源码包，**不是原生移植版，也不是可运行的程序**；不含可执行文件、Wine 或兼容层，也不承诺可在这些系统编译运行。
- 真正提供 Linux/macOS 版本，需要分别移植窗口管理、渲染、媒体/系统 API、设置 UI，并建立对应平台测试。v0.1.1 不包含此类移植。

该发布线中，Windows x64 ZIP 是唯一可运行的二进制产物。Linux/macOS 源码包及其 SHA-256 校验文件由对应的 GitHub Actions runner 生成。
