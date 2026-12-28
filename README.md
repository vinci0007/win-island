# Win Island

**Windows 灵动岛独立版** · Windows x64 · `0.1.4` · MIT

Win Island 是对 [Dynamic Island for Windows](https://github.com/devcode90/Dynamic-Island-for-Windows) 的独立二次开发。上游由 **Himanshu（devcode90）** 创作，原始 MIT 许可证、版权声明及项目文件保存在 [`LICENSE`](LICENSE)、[`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md) 和 [`upstream/`](upstream/) 中。Win Island 不是原作者发布的版本，也不代表其背书。

[English](README.en.md) · [发布与下载](https://github.com/vinci0007/win-island/releases) · [问题反馈](https://github.com/vinci0007/win-island/issues)

![Win Island logo](assets/win-island-logo.png)

> **Windows x64** 是完整功能桌面目标。**macOS** 在 0.1.3 增加了原生 SwiftUI/AppKit 应用；Linux 及 Windows 专属系统提供者仍是独立工作。macOS 版本不是 Wine 兼容层；自动回归仍不等同于真实桌面交互或 RustyFiles 宿主验收。

## 功能

Win Island 从独立 Windows 桌面程序运行，不需要 Windhawk 注入、RustyFiles、原项目模组或额外启动器。基于上游功能并持续整理独立版：

- Windows 灵动岛悬浮胶囊、媒体状态、歌词、频谱、通知与交互设置。
- 时间、日期、农历与中国节日信息，包括独立展开节日卡片及自定义日期。
- 系统概览、天气、传输和剪贴板等模块（受 Windows 能力、权限和设置影响）。
- 中英文界面，支持已安装字体下拉选择及可配置的外观和布局。
- 窗口层级可选自动、始终置顶或窗口重叠时隐藏；可选“锁定点击穿透”，把鼠标点击交给下层窗口，并设置停留 250–5000 ms 后临时解除锁定；主胶囊透明度独立于层级模式，数字越大越透明；隐藏模式可选隐藏整岛、主胶囊信息或媒体信息。
- 可选的 RustyFiles 本地插件清单条目；此功能需用户显式配置，不是程序启动条件。

## 下载与运行

1. 从 [Releases](https://github.com/vinci0007/win-island/releases) 下载 Windows 的 `win-island-0.1.4-x64.zip`。
2. 将 ZIP **完整解压到可写目录**，不要从压缩包预览中启动。
3. 运行 `win-island.exe`。普通便携启动会在 EXE 同一目录创建 `settings.json`、`runtime-values.json` 和日志等运行数据；由 RustyFiles AddOns 启动的版本会把跨版本配置放在 `%APPDATA%\\WinIsland`，避免宿主升级删除配置。不要把个人运行数据提交到仓库。若普通便携目录已有旧版 `data/`，启动时只复制缺少的文件，不覆盖同名配置，旧目录保留作为备份。设置页可选择当前 Windows 用户是否登录后自动启动。
4. 更新前退出程序，并备份便携版 EXE 旁的 `settings.json`、运行数据和个人配置。RustyFiles AddOn 的版本目录可由宿主替换；其设置存放在 `%APPDATA%\\WinIsland`，不会随插件版本目录删除。程序没有独立安装器。

macOS Release 还包含 `win-island-0.1.4-macos.zip`，内含最低 macOS 13 的 arm64 原生 `WinIsland.app`。它带有原型级媒体状态显示；系统级“正在播放”读取尚未验证，按钮只更改 Win Island 自身状态，不控制外部播放器。另提供共享 look 跟随、设置保存和原型级点击穿透锁。DirectWrite、WinRT、DWM、Windows 注册表启动项和 Windows 硬件提供者不属于 macOS 后端。Linux Release 仍是源码归档，不包含可执行程序。

Release 包含 SHA-256 文件。PowerShell 可通过 `Get-FileHash .\win-island-0.1.4-x64.zip -Algorithm SHA256` 核对下载值。Windows 发行包未签名，首次运行可能出现 SmartScreen 提示；只从本仓库 Releases 获取并先核对校验值。

## Linux 后续支持计划

目前只有 Windows x64 提供可运行程序；Release 中的 Linux 包是源码归档，不是 Linux 构建。Linux 原生支持尚未开始，也没有承诺版本或日期。后续计划分阶段评估和实现：

1. **拆分平台边界**：把窗口创建、层级/输入、Direct2D、媒体和系统信息等 Win32 专属部分与节日/日期等可复用逻辑分开。
2. **实现 Linux 桌面后端**：确定 Wayland / X11 支持范围，移植窗口定位、合成渲染、悬停/点击交互和设置界面。
3. **接入 Linux 系统能力**：评估 MPRIS 媒体、通知、剪贴板和硬件信息接口，并明确各桌面环境的权限和差异。
4. **建立原生验证与发行**：增加 Linux CI 和合成/桌面测试，再决定 AppImage、Flatpak 或发行版包等形式；不把 Wine 兼容层当作原生支持。

完成这些阶段前不会把源码归档称为 Linux 版本。macOS 原生版本见 [`macos/README.md`](macos/README.md)，其 Windows 专属模块保持明确未实现，避免静默伪装成跨平台功能。

## 可选：RustyFiles 插件清单

Win Island 带有一个可选的**本地清单**集成：用户明确确认后，它可以在 RustyFiles AddOns 页面追加本地条目；这不是官方插件市场上架，也不会自动安装程序。它不修改 RustyFiles 主程序，不需要 `Open-RustyFiles.cmd`；账户级 `RUSTYFILES_ADDONS_MANIFEST` 只会在用户确认后设置。启用后会将内置官方清单作为离线种子，并从 `raw.githubusercontent.com/gelenmedya/rustyfiles/main/addons.json` 刷新；成功后约每 6 小时刷新一次，失败时保留缓存并稍后重试。

### 官方插件市场的上架流程

RustyFiles 当前通过主仓库 [`addons.json`](https://github.com/gelenmedya/rustyfiles/blob/main/addons.json) 管理插件列表，而不是在 Win Island 仓库自行登记。官方要求和提交流程以 [Making a rustyfiles add-on](https://github.com/gelenmedya/rustyfiles/blob/main/docs/addons.md) 与 [Contributing](https://github.com/gelenmedya/rustyfiles/blob/main/CONTRIBUTING.md) 为准，大致需要：

1. 保持独立公开源码仓库和许可证；插件 ZIP 必须由该仓库的 GitHub Actions 从 `vX.Y.Z` 标签构建并由 Actions bot 附加到 Release，不接受手工上传的替代包。
2. 提供 ZIP：可执行文件位于压缩包根目录，名称为插件 ID（Win Island 当前 ID / EXE 为 `win-island` / `win-island.exe`）；列表记录精确版本、下载 URL、SHA-256 和字节数。现有 Release 只有 x64 包，暂时只能登记 x64。
3. 向 RustyFiles 主仓库的 `addons.json` 提交 PR，新增 `by: community`、作者、源码、许可证、英文简介/说明/用法、HTTPS 图标和截图等字段；社区新条目按指南标为 experimental。若插件会改动其安装目录/设置之外的内容，还需声明并验证 `--uninstall` 清理参数。
4. 按插件指南接入并实时跟随 `RUSTYFILES_LOOK` 指向的 `look.json`。当前 main 映射主题（包括不透明 black）、单一胶囊的 `window` / `content`（后者优先）、card/text/tertiary/border/divider/hover/pressed/selection/danger 调色板值、强调色、字体、字号和已识别语言标签到渲染器 token；`accent_text` 可读取，但当前没有专门的纯强调色文字表面，`sidebar` 也没有独立表面。支持的 Windows 版本使用原生 Mica / Mica Alt，不支持时回退 Acrylic。`theme_setting` 和 HyperGlass `glass` 参数不用于当前原生渲染器，`glass` 仍因未内置 HyperGlass 而回退 Acrylic。设置界面现有显式跟随开关；坏文件保留最后有效值，文件删除回退本地设置，这些路径有离线回归覆盖。完整宿主视觉一致性和所有真实设置表面仍待审查，不能仅凭离线回归宣称完整 look 合规。
5. 在隔离副本中验证 Add-ons 页面中的 Install、Open、Remove 和升级流程。指南给出的预检包括 `cargo test -p rf-app --lib addons_page`，以及用 `RUSTYFILES_ADDONS_MANIFEST` 指向测试清单、同时设置独立的 `RUSTYFILES_CONFIG_DIR` 和 `RUSTYFILES_MULTI_INSTANCE=1`。PR 还应说明 CI、网络行为、外部改动/卸载、测试过和未测试的 Windows 版本，并附界面截图；新条目的标题可按指南写成 `Win Island joins the add-on list`。维护者会审阅标签源码和 CI 构建包、核对 SHA-256，并进行 VirusTotal 扫描。

### Win Island 当前状态

已具备公开源码、MIT 许可、v0.1.3 标签 Release、CI 构建的 x64 ZIP 和单独 arm64 原生 macOS 包；`win-island.exe` 位于 Windows ZIP 根目录。包含 SVG/PNG/ICO 品牌资源和合成截图。`RUSTYFILES_LOOK` 启动及运行时跟随、调色板字段、不透明 black、原生 Mica/Mica Alt 回退、Settings opt-out 和置顶点击穿透锁均已实现，具体视觉限制见 [RustyFiles PR 说明](docs/RUSTYFILES-PR.md)。正式 v0.1.3 包已在干净隔离宿主完成 Install/Open/`--uninstall`/Remove，但未完成升级或完整真实输入/compositor 矩阵。精确正式包也已并排部署到现用 portable RustyFiles 的 data 树，并创建关闭网络/媒体/通知功能的独立 `%APPDATA%\\WinIsland` profile；直接启动成功，但现有宿主尚未通过管理界面刷新新清单。最新公开二进制仍为 v0.1.3；v0.1.4 是等待新 CI 和 tag Release 的源码热修候选：新 profile 清空天气城市，并默认关闭天气、同步歌词和通知横幅。v0.1.3 标签与资产保持不变。维护者验收、VirusTotal 和上游 pinned test 仍待完成。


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
