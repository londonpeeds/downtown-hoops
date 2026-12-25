# Downtown Hoops

A 2D street basketball game written in C++17 with SDL2.

## Desktop build

```bash
sudo apt-get install libsdl2-dev libsdl2-ttf-dev
cmake -S . -B build
cmake --build build
./build/DowntownHoops
```

## Controls

- Move: Arrow keys or W/A/S/D
- Shoot: Hold and release Space
- Mobile: Use the on-screen directional pad and hold/release the SHOOT button

## Android

The Android scaffold uses the SDL2 Android activity and a C++ shared library.
To complete an APK build:

1. Download SDL2 and SDL2_ttf Android source packages into `android/SDL`.
2. Replace `/path/to/SDL` in `android/build.gradle` with the SDL2 source path.
3. Open `android/` in Android Studio with the Android NDK and SDK installed.
4. Build a Gradle APK for `arm64-v8a`.
