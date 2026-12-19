# FPS Engine Prototype

A C++17 first-person movement prototype with a Windows desktop build and an Android touch build.

## Current gameplay
- WASD movement relative to camera yaw on desktop
- Mouse look on desktop
- Space jumps once per press; holding Space does not auto-jump
- Ctrl smoothly crouches to 50% player height
- Shift slows walking
- Gravity and basic platform collision
- One large flat platform

## Android controls
- Left virtual joystick: move
- Drag on the right side: look around
- Jump button: jump once per touch
- Crouch button: hold to crouch
- Slow button: hold to walk slowly

## Releases
Builds are triggered only when `version.txt` changes on `main`.
Each release contains:
- Windows x64 executable (`.exe`)
- Universal Android APK (`.apk`, includes armeabi-v7a, arm64-v8a, x86 and x86_64)

No Actions build artifacts are published; files are attached directly to GitHub Releases.

## Versioning
Set `version.txt` to a semantic version in `MAJOR.MINOR.PATCH` format, for example `0.1.2`, then commit that file to `main`.

## Desktop build
Requirements: CMake 3.20+, a C++17 compiler, and OpenGL development libraries. GLFW is fetched automatically.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Android build
The Android project is in `android/` and uses the Android NDK, CMake and Gradle. The release workflow builds one APK containing all four configured ABIs.

The release signing keystore is generated on the first successful workflow run and restored from the Actions cache on later runs. **Do not clear that cache:** losing the keystore means future APKs will have a different signing identity and cannot update existing installs in place. For a public repository, storing a private signing key in Actions cache also has access-control risks; a private, access-restricted signing secret is safer.

This is an early movement foundation, not yet a complete game or networked build.
