# Platform status / 平台状态

## English

- **Windows x64:** the full-featured standalone target. It uses Win32, Direct2D/DirectWrite, DWM, C++/WinRT and Windows-specific system services.
- **macOS:** v0.1.3 includes a native SwiftUI/AppKit `WinIsland.app`, built only on a macOS runner or Mac. It provides the floating island, time/date, now-playing media controls, shared `RUSTYFILES_LOOK` palette following, settings persistence and the topmost click-through hover-unlock policy. It does not pretend that DirectWrite, WinRT notifications, DWM materials, the Windows startup registry or Windows hardware providers work on macOS; those require separate native adapters.
- **Linux:** the Release workflow still publishes a source archive only. It is not a native runnable build and contains no Wine or compatibility layer.

The macOS app is packaged separately from the Windows RustyFiles add-on. A real Linux release still requires native window management, rendering, media/system APIs, settings UI and platform tests.

## 简体中文

- **Windows x64：**完整功能的独立桌面目标。使用 Win32、Direct2D/DirectWrite、DWM、C++/WinRT 及 Windows 专属系统服务。
- **macOS：**v0.1.3 含原生 SwiftUI/AppKit `WinIsland.app`，只能在 macOS runner 或 Mac 上构建。它提供浮动岛、时间/日期、系统正在播放媒体控制、共享 `RUSTYFILES_LOOK` 调色板跟随、设置保存以及置顶点击穿透/停留解锁策略。DirectWrite、WinRT 通知、DWM 材质、Windows 注册表启动项和 Windows 硬件提供者没有被伪装成 macOS 功能；这些都需要独立的原生适配器。
- **Linux：**Release 仍只发布源码归档，不是原生可运行构建，不含 Wine 或兼容层。

macOS 应用与 Windows RustyFiles 插件分开打包。真正的 Linux 版本仍需要原生窗口管理、渲染、媒体/系统 API、设置 UI 和平台测试。
