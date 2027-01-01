# Joystick Doctor in Blood

[Español](README.es.md)

A Windows app that checks a game controller, corrects it, and hands games the corrected version as a virtual Xbox 360 controller. It is a port of the Python app [joystick-doctor](https://github.com/NandStudio/joystick-doctor) to [Blood](https://github.com/anomalyco/blood), window included.

![The diagnosis screen](.github/screenshot.png)

## What it does

- Shows the sticks, triggers and buttons live, read 250 times a second.
- Diagnoses a controller in 12 seconds: drift, how far the sticks reach and how far the triggers go.
- Measures its real limits in five guided steps.
- Adjusts dead zone and response curve for each stick and trigger.
- Replaces button combinations with other buttons.
- Keeps a profile for each controller model. The first time, it copies the profiles and settings of the Python app, which stay as they were.
- English and Spanish, with light, dark and high contrast themes. Everything works from the keyboard.

## What it needs

- Windows 10 or 11, 64-bit, on a processor with AVX2.
- [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) for the virtual controller. Everything else works without it.

## Known limits

- It reads Xbox controllers and others that use XInput. The PlayStation, Switch and generic ones that the Python app supports are not ported yet.
- It does not hide the real controller, so some games see two.
- With several controllers connected it reads the first one Windows lists, and you cannot choose another yet.
- Two controllers of the same model share a profile.
- So far it has been tested with a virtual controller, not with a real one.

## Compared with the Python app

Each cell is the median of 5 runs, 10 for the start, with the lowest and highest in brackets. CPU is a percentage of one core.

| | Python 0.2.3 | Blood 0.1.0 |
|---|---|---|
| Start to window | 1.95 s (1.88 to 2.17) | 0.58 s (0.56 to 0.87) |
| RAM, waiting for a controller | 90.8 MB (90.6 to 91.2) | 99.7 MB (99.6 to 99.7) |
| RAM, showing a controller | 79.9 MB (79.4 to 80.7) | 100.6 MB (100.5 to 100.7) |
| RAM, virtual controller on | 87.7 MB (87.0 to 89.0) | 101.2 MB (100.9 to 101.4) |
| Memory reserved, virtual controller on | 279.7 MB (279.4 to 280.8) | 240.5 MB (239.5 to 241.5) |
| CPU, waiting for a controller | 1.6 % (1.2 to 2.2) | 3.4 % (2.2 to 4.4) |
| CPU, showing a controller | 108.2 % (106.0 to 110.8) | 5.0 % (4.1 to 5.3) |
| CPU, virtual controller on | 111.2 % (111.0 to 113.6) | 4.4 % (3.4 to 6.5) |
| Delay added to a button, median | 2.9 ms (2.6 to 3.1) | 2.0 ms (1.9 to 2.1) |
| Delay added to a button, 95th percentile | 5.0 ms (4.9 to 5.1) | 3.9 ms (3.7 to 3.9) |
| Updates per second | 210 (209 to 210) | 250 (250 to 250) |
| Disk, without the installer | 653.4 MB, 3,977 files | 2.4 MB, 1 file |

The Python app uses less RAM and less CPU while it waits. Its high CPU use with a controller comes from reading Xbox controllers without a pause.

Measured on 2027-01-01 with `tools/measure.ps1`: Ryzen 7 5700X3D, GTX 1660 SUPER, Windows 11 build 26300. `tools/latency` creates a virtual controller, changes a button 200 times per run and waits to see it in the one the app creates, so the delay of a USB controller or a screen is not included. The method itself adds 0.04 ms. The virtual controller rows run the Python app from source, without hiding the real controller. With the virtual controller on for 10 minutes, the memory of neither app grew. Start after a reboot and memory after hours of use: not measured.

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
