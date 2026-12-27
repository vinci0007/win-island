// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "WinIsland",
    platforms: [.macOS(.v13)],
    products: [
        .executable(name: "WinIsland", targets: ["WinIsland"])
    ],
    targets: [
        .executableTarget(name: "WinIsland", path: "Sources/WinIsland")
    ],
    swiftLanguageVersions: [.v5]
)
