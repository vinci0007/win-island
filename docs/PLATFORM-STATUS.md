# Platform status / 平台状态

## English

- **Windows x64:** the full-featured standalone target. It uses Win32, Direct2D/DirectWrite, DWM, C++/WinRT and Windows-specific system services.
- **macOS:** v0.1.5 fixes native app bundle version metadata so `CFBundleShortVersionString` and `CFBundleVersion` come from `VERSION`; the v0.1.4 package had retained 0.1.3 in those fields and remains immutable. The native SwiftUI/AppKit `WinIsland.app` provides a floating island, time/date, settings persistence, shared `RUSTYFILES_LOOK` following and a prototype topmost click-through/hover-unlock policy. The MediaPlayer-framework display is not validated as system-wide now-playing access; its buttons only change Win Island's local display state and do not control external players. The current release package is arm64-only (minimum macOS 13), not Intel/universal, and has not had real Mac GUI/input/compositor acceptance. It is not feature parity with Windows.
- **Linux:** the Release workflow still publishes a source archive only. It is not a native runnable build and contains no Wine or compatibility layer.

The macOS app is packaged separately from the Windows RustyFiles add-on. A real Linux release still requires native window management, rendering, media/system APIs, settings UI and platform tests.

## 简体中文

- **Windows x64：**完整功能的独立桌面目标。使用 Win32、Direct2D/DirectWrite、DWM、C++/WinRT 及 Windows 专属系统服务。
- **macOS：**v0.1.5 修复原生应用 bundle 版本元数据，使 `CFBundleShortVersionString` 和 `CFBundleVersion` 均由 `VERSION` 生成；v0.1.4 包内字段仍为 0.1.3，且标签/资产保持不可变。原生 SwiftUI/AppKit `WinIsland.app` 提供浮动岛、时间/日期、设置保存、共享 `RUSTYFILES_LOOK` 跟随，以及原型级置顶点击穿透/悬停解锁策略。MediaPlayer 显示路径未验证为系统级“正在播放”读取；按钮只更改 Win Island 自身显示状态，不能控制外部播放器。当前 release 包仅 arm64（最低 macOS 13），不是 Intel/universal，且没有真实 Mac GUI/输入/compositor 验收；功能也不等同于 Windows 版。
- **Linux：**Release 仍只发布源码归档，不是原生可运行构建，不含 Wine 或兼容层。

macOS 应用与 Windows RustyFiles 插件分开打包。真正的 Linux 版本仍需要原生窗口管理、渲染、媒体/系统 API、设置 UI 和平台测试。
