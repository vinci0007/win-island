import AppKit
import Foundation
import MediaPlayer
import SwiftUI

private let quitNotification = Notification.Name("WinIsland.Quit")

private struct LookDocument: Decodable {
    var theme: String?
    var language: String?
    var accent: String?
    var font: String?
    var textPercent: Int?
    var material: String?
    var colors: [String: String]?

    enum CodingKeys: String, CodingKey {
        case theme, language, accent, font, material, colors
        case textPercent = "text_percent"
    }
}

private struct IslandLook: Equatable {
    var dark = true
    var accent = Color(red: 0.16, green: 0.84, blue: 0.95)
    var background = Color.black
    var text = Color.white
    var secondary = Color.white.opacity(0.7)
    var font = "SF Pro Display"
    var textScale = 1.0
    var material = "acrylic"

    static let local = IslandLook()

    init(document: LookDocument? = nil) {
        guard let document else { return }
        dark = document.theme != "light"
        if let value = document.accent.flatMap(Color.init(hex:)) { accent = value }
        if let value = document.font, !value.isEmpty { font = value }
        if let value = document.textPercent { textScale = min(1.6, max(0.7, Double(value) / 100.0)) }
        material = document.material ?? "acrylic"
        if let colors = document.colors {
            if let value = colors["window"].flatMap(Color.init(hex:)) { background = value }
            if let value = colors["content"].flatMap(Color.init(hex:)) { background = value }
            if let value = colors["text"].flatMap(Color.init(hex:)) { text = value }
            if let value = colors["text_secondary"].flatMap(Color.init(hex:)) { secondary = value }
        }
        if material == "solid" || document.theme == "black" { background = dark ? .black : .white }
    }
}

private extension Color {
    init?(hex: String) {
        var value = hex.trimmingCharacters(in: .whitespacesAndNewlines)
        if value.hasPrefix("#") { value.removeFirst() }
        guard value.count == 6 || value.count == 8, let number = UInt64(value, radix: 16) else { return nil }
        let red = Double((number >> (value.count == 8 ? 24 : 16)) & 0xff) / 255
        let green = Double((number >> (value.count == 8 ? 16 : 8)) & 0xff) / 255
        let blue = Double((number >> (value.count == 8 ? 8 : 0)) & 0xff) / 255
        let alpha = value.count == 8 ? Double(number & 0xff) / 255 : 1
        self.init(.sRGB, red: red, green: green, blue: blue, opacity: alpha)
    }
}

private struct IslandSettings: Codable {
    var interactionLock = false
    var interactionUnlockDelayMs = 1000
    var followRustyFilesLook = true
    var showDate = true
    var showBattery = true
}

@MainActor
private final class IslandModel: ObservableObject {
    @Published var now = Date()
    @Published var title = "Win Island"
    @Published var subtitle = "Ready"
    @Published var artist = ""
    @Published var progress = 0.0
    @Published var isPlaying = false
    @Published var expanded = false
    @Published var look = IslandLook.local
    @Published var settings = IslandSettings()
    @Published var temporarilyUnlocked = false

    private var timer: Timer?
    private var lookTimer: Timer?
    private var lookURL: URL?
    private var lastLookData: Data?
    private let settingsURL: URL
    private let formatter = DateFormatter()
    private let dayFormatter = DateFormatter()

    init() {
        let support = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0]
            .appendingPathComponent("WinIsland", isDirectory: true)
        settingsURL = support.appendingPathComponent("settings.json")
        try? FileManager.default.createDirectory(at: support, withIntermediateDirectories: true)
        loadSettings()
        formatter.dateFormat = "HH:mm"
        dayFormatter.dateFormat = "EEE, MMM d"
        reloadLook(force: true)
        refreshNowPlaying()
        timer = Timer.scheduledTimer(withTimeInterval: 0.5, repeats: true) { [weak self] _ in
            Task { @MainActor in self?.tick() }
        }
        lookTimer = Timer.scheduledTimer(withTimeInterval: 1.0, repeats: true) { [weak self] _ in
            Task { @MainActor in self?.reloadLook() }
        }
        NotificationCenter.default.addObserver(forName: NSApplication.didBecomeActiveNotification, object: nil, queue: .main) { [weak self] _ in
            Task { @MainActor in self?.refreshNowPlaying() }
        }
    }

    deinit {
        timer?.invalidate()
        lookTimer?.invalidate()
    }

    var timeText: String { formatter.string(from: now) }
    var dateText: String { dayFormatter.string(from: now) }
    var batteryText: String? {
        guard settings.showBattery else { return nil }
        let device = ProcessInfo.processInfo
        guard device.isLowPowerModeEnabled else { return nil }
        return "Low Power"
    }

    func tick() {
        now = Date()
        refreshNowPlaying()
    }

    func toggleExpanded() { expanded.toggle() }

    func setLock(_ enabled: Bool) {
        settings.interactionLock = enabled
        temporarilyUnlocked = false
        saveSettings()
    }

    func setUnlockDelay(_ value: Double) {
        settings.interactionUnlockDelayMs = min(5000, max(250, Int(value.rounded())))
        saveSettings()
    }

    func saveSettings() {
        guard let data = try? JSONEncoder.pretty.encode(settings) else { return }
        try? data.write(to: settingsURL, options: .atomic)
    }

    func restoreLocalLook() {
        settings.followRustyFilesLook = false
        look = IslandLook.local
        saveSettings()
    }

    func refreshNowPlaying() {
        guard let info = MPNowPlayingInfoCenter.default().nowPlayingInfo else {
            if title.isEmpty || title == "Win Island" { title = "Win Island"; subtitle = "Ready" }
            return
        }
        if let value = info[MPMediaItemPropertyTitle] as? String, !value.isEmpty { title = value }
        if let value = info[MPMediaItemPropertyArtist] as? String { artist = value; subtitle = value }
        if let duration = info[MPMediaItemPropertyPlaybackDuration] as? Double,
           let position = info[MPNowPlayingInfoPropertyElapsedPlaybackTime] as? Double, duration > 0 {
            progress = min(1, max(0, position / duration))
        }
        if let rate = info[MPNowPlayingInfoPropertyPlaybackRate] as? NSNumber { isPlaying = rate.doubleValue > 0.01 }
    }

    private func loadSettings() {
        if let data = try? Data(contentsOf: settingsURL), let value = try? JSONDecoder().decode(IslandSettings.self, from: data) {
            settings = value
            settings.interactionUnlockDelayMs = min(5000, max(250, settings.interactionUnlockDelayMs))
        }
    }

    private func lookPath() -> URL? {
        if let raw = ProcessInfo.processInfo.environment["RUSTYFILES_LOOK"], !raw.isEmpty { return URL(fileURLWithPath: raw) }
        return Bundle.main.bundleURL.deletingLastPathComponent().deletingLastPathComponent().appendingPathComponent("look.json")
    }

    private func reloadLook(force: Bool = false) {
        guard settings.followRustyFilesLook else {
            if look != IslandLook.local { look = IslandLook.local }
            return
        }
        let path = lookPath()
        if !force, path == lookURL, let data = try? path?.resourceValues(forKeys: [.contentModificationDateKey]).contentModificationDate?.description.data(using: .utf8), data == lastLookData { return }
        lookURL = path
        guard let path, let data = try? Data(contentsOf: path) else {
            if lookURL != nil { look = IslandLook.local }
            return
        }
        if !force, data == lastLookData { return }
        guard let document = try? JSONDecoder().decode(LookDocument.self, from: data) else { return }
        lastLookData = data
        look = IslandLook(document: document)
    }
}

private extension JSONEncoder {
    static var pretty: JSONEncoder {
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.prettyPrinted, .sortedKeys]
        return encoder
    }
}

private struct IslandView: View {
    @ObservedObject var model: IslandModel
    let controller: IslandController

    var body: some View {
        VStack(spacing: 0) {
            HStack(spacing: 9) {
                Circle().fill(model.look.accent).frame(width: 8, height: 8)
                VStack(alignment: .leading, spacing: 1) {
                    Text(model.expanded ? model.title : model.timeText)
                        .font(.custom(model.look.font, size: 15 * model.look.textScale).weight(.semibold))
                        .lineLimit(1)
                    if model.expanded {
                        Text(model.artist.isEmpty ? model.subtitle : model.artist)
                            .font(.custom(model.look.font, size: 11 * model.look.textScale))
                            .foregroundStyle(model.look.secondary)
                            .lineLimit(1)
                    }
                }
                Spacer(minLength: 3)
                if !model.expanded, model.settings.showDate { Text(model.dateText).foregroundStyle(model.look.secondary).font(.system(size: 10)) }
                if model.expanded {
                    Button { controller.mediaCommand(.previousTrack) } label: { Image(systemName: "backward.fill") }
                    Button { controller.mediaCommand(model.isPlaying ? .pause : .play) } label: { Image(systemName: model.isPlaying ? "pause.fill" : "play.fill") }
                    Button { controller.mediaCommand(.nextTrack) } label: { Image(systemName: "forward.fill") }
                    Button { controller.showSettings() } label: { Image(systemName: "gearshape.fill") }
                }
            }
            if model.expanded {
                ProgressView(value: model.progress).tint(model.look.accent).padding(.top, 8)
                HStack {
                    if let battery = model.batteryText { Label(battery, systemImage: "battery.25") }
                    Spacer()
                    Text(model.temporarilyUnlocked ? "Unlocked" : "Hover to unlock")
                }.font(.system(size: 9)).foregroundStyle(model.look.secondary).padding(.top, 5)
            }
        }
        .padding(.horizontal, 18)
        .padding(.vertical, model.expanded ? 13 : 10)
        .frame(width: model.expanded ? 390 : 260, height: model.expanded ? 104 : 48)
        .background(.black.opacity(model.look.dark ? 0.88 : 0.72), in: Capsule())
        .overlay(Capsule().stroke(model.look.accent.opacity(0.26), lineWidth: 1))
        .foregroundStyle(model.look.text)
        .contentShape(Capsule())
        .onTapGesture { model.toggleExpanded(); controller.resizePanel() }
        .contextMenu {
            Toggle("Click-through lock", isOn: Binding(get: { model.settings.interactionLock }, set: { model.setLock($0) }))
            Button("Settings") { controller.showSettings() }
            Divider()
            Button("Quit Win Island") { controller.quit() }
        }
    }
}

private struct SettingsView: View {
    @ObservedObject var model: IslandModel
    let controller: IslandController

    var body: some View {
        Form {
            Section("Interaction") {
                Toggle("Click-through lock", isOn: Binding(get: { model.settings.interactionLock }, set: { model.setLock($0) }))
                HStack {
                    Text("Hover unlock delay")
                    Spacer()
                    Text("\(model.settings.interactionUnlockDelayMs) ms")
                        .monospacedDigit()
                }
                Slider(value: Binding(get: { Double(model.settings.interactionUnlockDelayMs) }, set: { model.setUnlockDelay($0) }), in: 250...5000, step: 50)
                Text("The island is click-through while locked. Hover continuously for this delay; leaving the island locks it again.")
                    .font(.caption).foregroundStyle(.secondary)
            }
            Section("RustyFiles") {
                Toggle("Follow RUSTYFILES_LOOK", isOn: Binding(get: { model.settings.followRustyFilesLook }, set: { value in model.settings.followRustyFilesLook = value; model.saveSettings() }))
                if model.settings.followRustyFilesLook { Text("Theme, palette, font, text size and language follow the shared look when available.").font(.caption).foregroundStyle(.secondary) }
            }
            Section {
                Button("Close") { controller.closeSettings() }
            }
        }
        .padding(20)
        .frame(width: 430)
    }
}

@MainActor
private final class IslandController: NSObject, NSApplicationDelegate {
    let model = IslandModel()
    private var panel: NSPanel!
    private var settingsWindow: NSWindow?
    private var globalMonitor: Any?
    private var dwellTimer: Timer?
    private var insideSince: Date?

    func applicationDidFinishLaunching(_ notification: Notification) {
        NSApp.setActivationPolicy(.accessory)
        panel = NSPanel(contentRect: NSRect(x: 0, y: 0, width: 260, height: 48), styleMask: [.borderless, .nonactivatingPanel], backing: .buffered, defer: false)
        panel.isOpaque = false
        panel.backgroundColor = .clear
        panel.hasShadow = true
        panel.level = .statusBar
        panel.collectionBehavior = [.canJoinAllSpaces, .fullScreenAuxiliary, .stationary]
        panel.hidesOnDeactivate = false
        panel.becomesKeyOnlyIfNeeded = true
        panel.contentView = NSHostingView(rootView: IslandView(model: model, controller: self))
        positionPanel()
        panel.orderFrontRegardless()
        installInteractionMonitor()
        NotificationCenter.default.addObserver(self, selector: #selector(quit), name: quitNotification, object: nil)
        let center = MPRemoteCommandCenter.shared()
        center.playCommand.addTarget { [weak self] _ in self?.model.isPlaying = true; return .success }
        center.pauseCommand.addTarget { [weak self] _ in self?.model.isPlaying = false; return .success }
    }

    func positionPanel() {
        guard let screen = NSScreen.main else { return }
        let size = panel.frame.size
        let x = screen.frame.midX - size.width / 2
        let y = screen.frame.maxY - size.height - 8
        panel.setFrameOrigin(NSPoint(x: x, y: y))
    }

    func resizePanel() {
        let size = model.expanded ? NSSize(width: 390, height: 104) : NSSize(width: 260, height: 48)
        let old = panel.frame
        panel.setFrame(NSRect(x: old.midX - size.width / 2, y: old.maxY - size.height, width: size.width, height: size.height), display: true, animate: true)
    }

    func showSettings() {
        if let settingsWindow { settingsWindow.makeKeyAndOrderFront(nil); NSApp.activate(ignoringOtherApps: true); return }
        let window = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 430, height: 370), styleMask: [.titled, .closable], backing: .buffered, defer: false)
        window.title = "Win Island Settings"
        window.isReleasedWhenClosed = false
        window.contentView = NSHostingView(rootView: SettingsView(model: model, controller: self))
        window.center()
        settingsWindow = window
        window.makeKeyAndOrderFront(nil)
        NSApp.activate(ignoringOtherApps: true)
    }

    func closeSettings() { settingsWindow?.close() }

    func mediaCommand(_ command: MPRemoteCommand) {
        let center = MPRemoteCommandCenter.shared()
        let event = MPRemoteCommandEvent(command: command)
        if command === center.previousTrackCommand { _ = center.previousTrackCommand.perform(event) }
        else if command === center.nextTrackCommand { _ = center.nextTrackCommand.perform(event) }
        else if command === center.playCommand { _ = center.playCommand.perform(event) }
        else if command === center.pauseCommand { _ = center.pauseCommand.perform(event) }
        model.refreshNowPlaying()
    }

    func installInteractionMonitor() {
        globalMonitor = NSEvent.addGlobalMonitorForEvents(matching: [.mouseMoved, .leftMouseDown, .rightMouseDown]) { [weak self] _ in
            Task { @MainActor in self?.updateInteraction() }
        }
        dwellTimer = Timer.scheduledTimer(withTimeInterval: 0.05, repeats: true) { [weak self] _ in
            Task { @MainActor in self?.updateInteraction() }
        }
    }

    func updateInteraction() {
        guard model.settings.interactionLock else {
            panel.ignoresMouseEvents = false
            model.temporarilyUnlocked = false
            insideSince = nil
            return
        }
        let inside = panel.frame.insetBy(dx: -4, dy: -4).contains(NSEvent.mouseLocation)
        if !inside {
            insideSince = nil
            model.temporarilyUnlocked = false
            panel.ignoresMouseEvents = true
            return
        }
        if insideSince == nil { insideSince = Date() }
        let elapsed = Date().timeIntervalSince(insideSince!) * 1000
        if elapsed >= Double(model.settings.interactionUnlockDelayMs) {
            model.temporarilyUnlocked = true
            panel.ignoresMouseEvents = false
        } else {
            panel.ignoresMouseEvents = true
        }
    }

    @objc func quit() {
        panel?.orderOut(nil)
        NSApp.terminate(nil)
    }

    func applicationWillTerminate(_ notification: Notification) {
        if let globalMonitor { NSEvent.removeMonitor(globalMonitor) }
        dwellTimer?.invalidate()
    }
}

@main
struct WinIslandMain {
    static func main() {
        if CommandLine.arguments.contains("--uninstall") {
            DistributedNotificationCenter.default().post(name: quitNotification, object: nil)
            return
        }
        let app = NSApplication.shared
        let delegate = IslandController()
        app.delegate = delegate
        app.run()
    }
}
