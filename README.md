# CapsLight

Windows 任务栏大小写指示器。托盘图标用绿色 **A** 表示 Caps Lock 已开启，用 **a** 表示已关闭。切换时显示一个短暂的圆角浮窗，键盘焦点仍留在当前应用中。

## 下载与使用

1. 在本仓库的 **Releases** 中下载 `CapsLight.exe`，适用于 Windows 10 1703 及以上版本和 Windows 11（x64）。
2. 将文件放在固定目录后双击运行。图标若在隐藏区域，可将它拖到任务栏通知区域。
3. 单击图标切换大小写，右键打开设置或退出。再次运行程序也会打开设置。

程序检测 Caps Lock 锁定状态。临时按住 Shift 或切换输入法不会触发提示。浮窗默认在前台窗口所在屏幕下方居中显示 1 秒，可调整位置、大小、时长、不透明度和动画。

## 设置与卸载

配置保存在当前用户的 `HKCU\Software\CapsLight`。开机自启默认关闭，启用后使用当前用户的 Run 启动项。卸载前请关闭自启，从托盘菜单退出，然后删除 EXE。

## 从源码构建

在 Windows x64 上，将 Zig 0.13.0 Windows x64 发行包解压到项目下的 `ziglang` 文件夹，确保存在 `ziglang\zig.exe` 和 `ziglang\lib`。在项目根目录运行 PowerShell 命令：

```powershell
.\build.ps1
Start-Process .\CapsLight.exe -ArgumentList '--test' -PassThru -Wait | Select-Object ExitCode
```

构建使用 C++17 和 Win32 API，输出为项目根目录的 CapsLight.exe。自测前先退出已有实例。退出码 0 表示自测通过，9 表示已有实例运行。
