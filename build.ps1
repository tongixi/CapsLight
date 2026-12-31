$env:ZIG_GLOBAL_CACHE_DIR="$env:TEMP\CapsLightCache"; .\ziglang\zig.exe cc CapsLight.cpp -nostdlib++ -std=c++17 -Os -s "-Wl,--subsystem,windows" -luser32 -lgdi32 -lshell32 -ladvapi32 -lshcore -o CapsLight.exe



