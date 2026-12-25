# Win Island

**Windows 灵动岛独立版** · Windows x64 · `0.1.1` · MIT

Win Island 是对 [Dynamic Island for Windows](https://github.com/devcode90/Dynamic-Island-for-Windows) 的独立二次开发。上游由 **Himanshu（devcode90）** 创作，原始 MIT 许可证、版权声明及项目文件保存在 [`LICENSE`](LICENSE)、[`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md) 和 [`upstream/`](upstream/) 中。Win Island 不是原作者发布的版本，也不代表其背书。

[English](README.en.md) · [发布与下载](https://github.com/vinci0007/win-island/releases) · [问题反馈](https://github.com/vinci0007/win-island/issues)

> Windows x64 是目前唯一提供可运行二进制的目标平台。Linux / macOS Release 会附带源码归档，**不是**可执行版本；两个平台的原生移植尚未完成。自动回归与隔离 UI 测试也不等同于真实桌面交互或 RustyFiles 宿主验收。

## 功能

Win Island 从独立 Windows 桌面程序运行，不需要 Windhawk 注入、RustyFiles、原项目模组或额外启动器。基于上游功能并持续整理独立版：

- Windows 灵动岛悬浮胶囊、媒体状态、歌词、频谱、通知与交互设置。
- 时间、日期、农历与中国节日信息，包括独立展开节日卡片及自定义日期。
- 系统概览、天气、传输和剪贴板等模块（受 Windows 能力、权限和设置影响）。
- 中英文界面及可配置的外观和布局。
- 窗口层级可选自动、始终置顶或窗口重叠时隐藏；置顶模式可选透明度，隐藏模式可选隐藏整岛、主胶囊信息或媒体信息。
- 可选的 RustyFiles 本地插件清单条目；此功能需用户显式配置，不是程序启动条件。

## 下载与运行

1. 从 [Releases](https://github.com/vinci0007/win-island/releases) 下载 Windows 的 `win-island-版本号-x64.zip`。
2. 将 ZIP **完整解压到可写目录**，不要从压缩包预览中启动。
3. 运行 `win-island.exe`。首次启动会在程序目录旁创建 `data/settings.json` 等用户运行数据；请勿将运行数据或个人配置提交到仓库。
4. 更新前退出程序并备份自己的 `data` 目录。程序没有安装器；删除程序目录前请先另行备份需要保留的数据。

Linux / macOS Release 附带 `*-linux-source.tar.gz` 和 `*-macos-source.tar.gz` 源码归档。它们不包含可执行程序或兼容层，不能当成 Linux/macOS 版本启动；原生移植状态见 [`docs/PLATFORM-STATUS.md`](docs/PLATFORM-STATUS.md)。

Release 包含 SHA-256 文件。PowerShell 可通过 `Get-FileHash .\win-island-0.1.1-x64.zip -Algorithm SHA256` 核对下载值。Windows 发行包未签名，首次运行可能出现 SmartScreen 提示；只从本仓库 Releases 获取并先核对校验值。

## 可选：RustyFiles 插件清单

Win Island 可以将本地卡片作为清单条目合并到 RustyFiles 的 AddOns 页面。它不会修改 RustyFiles 主程序，也不需要 `Open-RustyFiles.cmd`。官方目录缓存随发布包提供；`--prepare-catalog` 使用本地缓存/种子，`--refresh-catalog` 尝试联网刷新。设置页中的“启用本地卡片…”仅在用户确认后才配置账户级 `RUSTYFILES_ADDONS_MANIFEST`；请勿覆盖自己已有的其他清单。具体支持范围、启用和恢复步骤将在 RustyFiles 宿主版本实测后补充。此功能并非已经完成商店审核或宿主验收。

## 构建与测试

需要 Windows、Python 3、Windows SDK 资源编译器 `rc.exe`，以及包含 Windows/C++/WinRT 头文件的兼容 Clang 工具链。受支持的 CI 构建由 GitHub Actions 在 Windows runner 上执行。拥有等效工具链的开发者可尝试：

```powershell
python scripts/build.py --compiler "C:\path\to\Compiler" --cycles 100
```

脚本从 `VERSION` 生成版本资源和默认设置代码，构建发布程序与回归程序，在临时隔离 profile 中验证首次启动、配置保留、清单合并与渲染回归，并检查压力测试后的内存、GDI/USER 对象和句柄边界。测试需要可用的 Windows 交互桌面和系统字体。压力测试只在合成测试数据及隔离临时目录中运行，不播放媒体，也不读取或覆盖个人运行配置。若需要运行原生设置 UI 测试，可添加 `--ui`；该项需要交互式桌面。

```powershell
python scripts/build.py --compiler "C:\path\to\Compiler" --cycles 100 --ui
```

`--test-only` 和 `--compile-only` 仅供开发排障。自动测试通过不等于真实用户桌面、RustyFiles 页面或所有 Windows 设备均已验收；发布状态以对应 [Actions 运行记录](https://github.com/vinci0007/win-island/actions) 和 Release 产物为准。

## 目录

- `upstream/`：保存的上游项目文件及预览图。
- `src/`：Win Island 独立实现和资源。
- `assets/`：默认设置与 RustyFiles 官方目录种子数据。
- `tests/`：回归与隔离压力测试。
- `scripts/build.py`：构建、测试和打包入口。
- `VERSION`：唯一的发行版本号来源。

## 致谢与许可证

感谢 Himanshu（devcode90）创作并以 MIT 协议发布 Dynamic Island for Windows。Win Island 继承并修改了该项目。版权归属及相关许可证见 [`LICENSE`](LICENSE) 和 [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md)。除另有说明的第三方内容外，Win Island 按 MIT 协议提供。
