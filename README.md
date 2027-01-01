# Joystick Doctor in Blood

[Español](README.es.md)

A Windows app that checks a game controller, corrects it, and hands games the corrected version as a virtual Xbox 360 controller. It is a port of the Python app [joystick-doctor](https://github.com/NandStudio/joystick-doctor) to [Blood](https://github.com/anomalyco/blood), window included.

![The diagnosis screen](.github/screenshot.png)

## What it does

- Shows the sticks, triggers and buttons live, read 250 times a second, or 1000 while the virtual controller is on.
- Diagnoses a controller in 12 seconds: drift, how far the sticks reach and how far the triggers go.
- Measures its real limits in five guided steps.
- Adjusts dead zone and response curve for each stick and trigger.
- Replaces button combinations with other buttons.
- Keeps a profile for each controller model. The first time, it copies the profiles and settings of the Python app, which stay as they were.
- Downloads and opens the installers of ViGEmBus, HidHide and DsHidMini when you ask, after checking who signed them, and changes the DsHidMini mode of a DualShock 3.
- Keeps a log you can copy, and can record the reports of a generic controller to help add its map. If the app fails, it leaves a file with the error in its folder.
- English and Spanish, with light, dark and high contrast themes. Everything works from the keyboard.
- Asks GitHub for the latest version each time it opens, and tells you when there is a newer one.

## What it needs

- Windows 10 or 11, 64-bit, on a processor with AVX2.
- [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) for the virtual controller. Everything else works without it.
- [HidHide](https://github.com/nefarius/HidHide/releases), optional, so games do not see two controllers. This app adds itself to the list of programs that can see hidden devices, and stays there. Started with `--no-hide`, it never uses HidHide.

## Known limits

- It reads Xbox controllers and others that use XInput, the DualShock 3, the DualShock 4, the DualSense, the Switch Pro Controller and generic USB controllers.
- The PlayStation, Switch and generic controllers were tested with generated reports, a virtual DualShock 4 and reports captured from two generic controllers. None was tried connected yet.
- The vibration of a game does not reach the controller while the virtual one is on.
- Installing a driver from the app was tested up to opening the official installer, and changing the DsHidMini mode only with stand-ins.
- Hiding with HidHide was tested with a virtual DualShock 4, not yet with a real controller or an Xbox one.
- Two controllers of the same model share a profile.
- The title bar is the one of Windows, painted like the app on Windows 11. The Python app draws its own.
- So far it has been tested with a virtual controller, not with a real one, and on a screen at 100 % scale.

## Compared with the Python app

Version 0.2.3 of the Python app against version 0.2.0 of this one. Each cell is the median of 5 runs, 10 for the start, with the lowest and highest in brackets. Cells without brackets come from one reading, or from one session of 10 minutes. CPU is a percentage of one core.

<!-- results -->
| | Python 0.2.3 | Blood |
|---|---|---|
| Start to window | 1.86 s (1.83 to 2.12) | 0.37 s (0.36 to 0.63) |
| RAM, waiting for a controller | 90.7 MB (90.1 to 90.9) | 68.5 MB (68.2 to 68.6) |
| RAM, showing a controller | 79.1 MB (78.9 to 80.7) | 70.2 MB (69.9 to 70.4) |
| RAM, virtual controller on | 87.8 MB (86.3 to 88.2) | 70.6 MB (70.5 to 70.6) |
| Memory reserved, virtual controller on | 279.6 MB (277.1 to 280.8) | 195.8 MB (194.6 to 196.0) |
| CPU, waiting for a controller | 1.8 % (1.1 to 2.5) | 0.7 % (0.5 to 0.9) |
| CPU, showing a controller | 107.6 % (107.0 to 109.7) | 4.9 % (4.2 to 5.2) |
| CPU, virtual controller on | 109.3 % (106.5 to 109.4) | 11.5 % (8.8 to 11.9) |
| CPU, the same with the window minimised | 110.0 % (108.9 to 110.9) | 10.3 % (9.6 to 10.7) |
| Delay added to a button, median | 2.4 ms (2.3 to 2.7) | 0.6 ms (0.5 to 0.6) |
| Delay added to a button, 95th percentile | 4.8 ms (4.6 to 5.1) | 1.1 ms (1.0 to 1.1) |
| Delay minimised, median | 7.3 ms (6.9 to 7.9) | 0.5 ms (0.5 to 0.6) |
| Delay minimised, 95th percentile | 14.9 ms (14.7 to 15.4) | 1.1 ms (1.0 to 1.1) |
| Updates per second | 209 (206 to 209) | 946 (916 to 990) |
| Updates per second, window minimised | 63 (63 to 63) | 948 (928 to 967) |
| RAM gained in 10 minutes, virtual controller on | 1.2 MB | 0.2 MB |
| Installer | 162.9 MB | 3.3 MB |
| Disk once installed | 653.4 MB | 3.6 MB |
| Files | 3979 | 11 |
| Start after a reboot | not measured | not measured |
<!-- /results -->

The Python app reads Xbox controllers without a pause, which takes a whole core, and Windows slows it to 63 updates a second when its window is minimised or covered by another. Both are corrected in [a branch](https://github.com/NandStudio/joystick-doctor/tree/fix/calibracion-remap-cpu) that is not in a release yet. In an earlier comparison of 3 runs, that branch used 9.7 % of a core showing a controller and 14.3 % with the virtual one, and kept 240 updates a second minimised.

Part of the shorter delay is a choice: with its virtual controller on, this app copies the real one 1000 times a second, and the Python app 250. Set to 1000, the corrected Python app reached 645 updates a second, with 2.0 ms of delay and 23 to 27 % of a core (2 runs).

Measured on 2027-01-01 with `tools/measure.ps1`, which writes every reading in [bench/results.csv](bench/results.csv): Ryzen 7 5700X3D, GTX 1660 SUPER, Windows 11 build 26300, both windows at 1280 by 800. `tools/latency` creates a virtual controller, changes a button 200 times per run (1000 for each app) and waits to see it in the one the app creates, so the delay of a USB controller or a screen is not included. No change was lost. The method itself adds 0.04 ms. The installed Python app was used for the start and the rows without a virtual controller. The rows with one run it from source, without hiding the real controller, and this app ran with `--no-hide`. Memory after hours of use was not measured.

## Build it

You need Blood 0.0.30, LLVM 23 (`clang` and `lld-link`), and the Visual Studio C++ tools with a Windows SDK. `.github/setup.ps1` downloads the exact Blood and LLVM that the checks use:

```powershell
.github\setup.ps1 -Root C:\toolchain
$env:PATH = "C:\toolchain\blood\bin;C:\toolchain\llvm\bin;$env:PATH"
$env:BLOOD_CC = "C:\toolchain\llvm\bin\clang.exe"
blood build joystick_doctor.main -o joystick-doctor.exe
```

`tools/package.ps1` makes the installer and the zip. It needs Inno Setup 6.

Tests that need the driver or a controller are tagged:

```powershell
blood test --skip-tag driver,pad
$env:BLOOD_JOBS = 1; blood test --tag driver
```

## How it is organised

| Folder | Contents |
|---|---|
| `pad_core` | Calibration, curves, diagnosis and button rules. No access to the system. |
| `pad_io` | XInput, ViGEmBus, the timer and the other calls to Windows. |
| `joystick_doctor` | The window, the reading loop and the files. |
| `fixtures` | Results of the Python code that the tests compare against. `tools/export_fixtures.py` writes them. |
| `tools` | The comparison with the Python app and the packaging. |
| `bench` | Every reading of that comparison. |

## License

[GPL-3.0](LICENSE). The code and fonts of others are listed in [THIRD-PARTY.md](THIRD-PARTY.md) and [BLOOD-NOTICES.md](BLOOD-NOTICES.md).
