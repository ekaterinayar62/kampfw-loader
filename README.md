# KAMPFW Loader UI

A standalone C++17 desktop interface showcase built with Dear ImGui, Win32 and Direct3D 11.

**If you liked this, pls give it a STAR!**

## Video showcase

<div align="center">
  <a href="https://ekaterinayar62.github.io/kampfw-loader/"><img src="docs/videos/poster.jpg" width="100%" alt="Watch the KAMPFW loader showcase" /></a>
  <br />
  <a href="https://ekaterinayar62.github.io/kampfw-loader/"><b>Watch KAMPFW — full video review</b></a>
  <br />
  <sub>Original review · 1080p / 60 FPS · 45.5 seconds</sub>
  <br />
  <a href="https://github.com/ekaterinayar62/kampfw-loader/raw/refs/heads/main/docs/videos/kampf-review.mp4">Download original MP4</a>
</div>

## Interface preview

Actual screenshots of the local desktop UI. Product statuses and account details shown are simulated.

<div align="center">
  <img src="docs/screenshots/home.png" width="100%" alt="Home dashboard and product carousel" />
  <br />
  <sub>Home dashboard</sub>
</div>

<br />

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/screenshots/login.png" alt="Sign-in interface" width="100%" /><br /><b>Sign in</b></td>
    <td width="50%" align="center"><img src="docs/screenshots/keys.png" alt="Demo key activation" width="100%" /><br /><b>Key activation</b></td>
  </tr>
  <tr>
    <td width="50%" align="center"><img src="docs/screenshots/inject.png" alt="Simulated product launch" width="100%" /><br /><b>Launch simulation</b></td>
    <td width="50%" align="center"><img src="docs/screenshots/settings.png" alt="Appearance settings" width="100%" /><br /><b>Personalization</b></td>
  </tr>
</table>

## Features

- Rounded, draggable native window and custom dark UI.
- Animated navigation, product carousel and expandable cards.
- Local sign-in and key activation feedback.
- Simulated three-stage launch progress with cancellation.
- Adjustable theme shade, accent colors and interface scale.
- Embedded Inter and Unbounded typography, Lucide icons and reduced-motion support.
- Local appearance preferences without storing credentials.

This is a standalone visual demonstration. Login and key activation accept nonempty demo values. Launch controls simulate progress only; no real authentication, game connection, payload loading or process manipulation is implemented.

## Build

Requirements: Windows 10 or 11, Visual Studio with the Desktop development with C++ workload, and CMake 3.24 or newer.

Open a Visual Studio Developer PowerShell in the repository root:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\Release\KAMPFW.exe
```

CMake automatically downloads Dear ImGui v1.91.9b and verifies the pinned SHA-256 hash. Internet access is required on the first configuration. Assets are copied beside the executable.

To create a portable folder:

```powershell
cmake --install build --config Release --prefix out/KAMPFW
```

## Controls

Drag an empty part of the header to move the window. Select navigation icons to switch pages, product cards to preview them and Settings to adjust appearance. Interface scaling applies after restarting. Close with the window close button or Alt+F4.

## Project layout

```text
src/                 Win32 application and custom ImGui interface
assets/              Fonts, icons and game artwork
assets/licenses/     Dependency and font license texts
docs/screenshots/    Interface screenshots
docs/videos/         Original review video and cover image
CMakeLists.txt       Reproducible Windows build
```

## Media and dependencies

Dear ImGui, Inter, Unbounded and Lucide license texts are retained in [assets/licenses](assets/licenses). Visual reference: [KRAKEN V1](https://www.youtube.com/watch?v=NdquFvV0gS8). Game artwork belongs to its respective rights holders. The supplied review contains Mr.Kitty's *After Dark*; media rights are separate from the software licenses. The UI is not affiliated with the games or their publishers.
