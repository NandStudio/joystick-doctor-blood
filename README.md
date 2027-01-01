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
- English and Spanish, with light, dark and high contrast themes. Everything works from the keyboard.

## What it needs

- Windows 10 or 11, 64-bit, on a processor with AVX2.
- [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) for the virtual controller. Everything else works without it.
- [HidHide](https://github.com/nefarius/HidHide/releases), optional, so games do not see two controllers. This app adds itself to the list of programs that can see hidden devices, and stays there. Started with `--no-hide`, it never uses HidHide.

## Known limits

- It reads Xbox controllers and others that use XInput, the DualShock 3, the DualShock 4, the DualSense, the Switch Pro Controller and generic USB controllers.
- The PlayStation, Switch and generic controllers were tested with generated reports, a virtual DualShock 4 and reports captured from two generic controllers. None was tried connected yet.
- Hiding with HidHide was tested with a virtual DualShock 4, not yet with a real controller or an Xbox one.
- Two controllers of the same model share a profile.
- The title bar is the one of Windows, painted like the app on Windows 11. The Python app draws its own.
- So far it has been tested with a virtual controller, not with a real one.

## Compared with the Python app

Each cell is the median of 3 runs, 6 for the start, with the lowest and highest in brackets. CPU is a percentage of one core. The first column was measured separately the same day: 5 runs, 10 for the start, and 4 with the window minimised, shown as lowest to highest.

| | Python 0.2.3 | Python with the fixes | Blood |
|---|---|---|---|
| Start to window | 1.95 s | 1.95 s (1.89 to 2.21) | 0.59 s (0.56 to 0.88) |
| RAM, waiting for a controller | 90.8 MB | 90.0 MB (90.0 to 91.3) | 67.6 MB (67.6 to 67.8) |
| RAM, showing a controller | 79.9 MB | 79.6 MB (79.2 to 79.7) | 68.6 MB (68.6 to 68.8) |
| RAM, virtual controller on | 87.7 MB | 87.5 MB (86.4 to 87.7) | 68.9 MB (68.8 to 69.3) |
| Memory reserved, virtual controller on | 279.7 MB | 279.8 MB (279.7 to 281.0) | 190.9 MB (189.9 to 191.3) |
| CPU, waiting for a controller | 1.6 % | 1.9 % (1.6 to 2.5) | 0.3 % (0.3 to 0.6) |
| CPU, showing a controller | 108.2 % | 9.7 % (8.7 to 10.9) | 5.0 % (5.0 to 6.2) |
| CPU, virtual controller on | 111.2 % | 14.3 % (10.6 to 18.7) | 8.1 % (5.9 to 8.7) |
| Delay added to a button, median | 2.9 ms | 3.0 ms (3.0 to 3.1) | 0.5 ms (0.5 to 0.6) |
| Delay added to a button, 95th percentile | 5.0 ms | 5.5 ms (5.4 to 5.6) | 1.1 ms (1.1 to 1.1) |
| Same with the window minimised, median | 2.8 to 6.7 ms | 3.2 ms (3.1 to 3.3) | 0.6 ms (0.5 to 0.6) |
| Updates per second | 210 | 240 (239 to 240) | 985 (967 to 989) |
| Updates per second, window minimised | 65 to 211 | 240 (239 to 240) | 976 (916 to 990) |
| Disk, without the installer | 653.4 MB | 659.9 MB | 2.4 MB, 1 file |

Version 0.2.3 of the Python app reads Xbox controllers without a pause, which takes a whole core. In 2 of its 4 runs with the window minimised it also dropped to 65 updates a second. The second column has both corrected, in a branch that is not published yet.

Part of the shorter delay is a choice: with its virtual controller on, this app copies the real one 1000 times a second, and the Python app 250. Set to 1000, the corrected Python app reached 645 updates a second, with 2.0 ms of delay and 23 to 27 % of a core (2 runs).

Measured on 2027-01-01 with `tools/measure.ps1`: Ryzen 7 5700X3D, GTX 1660 SUPER, Windows 11 build 26300. `tools/latency` creates a virtual controller, changes a button 120 times per run (200 in the first column) and waits to see it in the one the app creates, so the delay of a USB controller or a screen is not included. The method itself adds 0.04 ms. The virtual controller rows run the Python app from source, without hiding the real controller. Not measured: a start after a reboot, and memory after hours of use.

## Build it

You need Blood 0.0.30, LLVM 23 (`clang` and `lld-link`), and the Visual Studio C++ tools with a Windows SDK. `.github/setup.ps1` downloads the exact Blood and LLVM that the checks use:

```powershell
.github\setup.ps1 -Root C:\toolchain
$env:PATH = "C:\toolchain\blood\bin;C:\toolchain\llvm\bin;$env:PATH"
$env:BLOOD_CC = "C:\toolchain\llvm\bin\clang.exe"
blood build joystick_doctor.main -o joystick-doctor.exe
```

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
| `tools` | The comparison with the Python app. |

## License

[GPL-3.0](LICENSE). The code and fonts of others are listed in [THIRD-PARTY.md](THIRD-PARTY.md) and [BLOOD-NOTICES.md](BLOOD-NOTICES.md).
