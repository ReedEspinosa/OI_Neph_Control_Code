# OI-Neph Instrument Control Code

Control software for the **OI-Neph** (Optical-Instrument Nephelometer), a laser-based aerosol scattering instrument developed at the **UMBC Laboratory for Aerosols, Clouds, and Optics (LACO)**.

Principal Investigator: Reed Espinosa (NASA / UMBC LACO)
Original development: Jitin Krishnan, Daniel Christner (UMBC LACO, 2013–2014)

---

## System Overview

The OI-Neph uses a pulsed laser, galvanometer-steered beam, Andor ICCD camera, and liquid crystal retarders to measure the full scattering matrix of aerosol samples. The control system integrates:

| Component | Interface | Role |
|---|---|---|
| Andor ICCD Camera | Andor SDK (ATMCD) | Image acquisition |
| LabJack U3/UE9 | LabJack UD driver | Digital I/O, analog monitoring |
| Coherent Laser | RS-232 (COM1) | Laser power / pulse control |
| Galvanometer Controller | Arduino Mega + DAC | Beam scanning & tracking |
| Environmental Monitor | Arduino Uno | Temperature, pressure, safety interlock |
| Meadowlark LC | USB (USBDRVD) | Liquid crystal retarder control |

---

## Repository Structure

```
OI_Neph_Control_Code/
├── OI_Neph_Main.cpp                  # Main entry point; reads task file, runs all threads
├── OI_Neph_Galv_Thread.cpp           # Galvanometer Arduino thread; laser/beam sync
├── OI_Neph_Serial_Stream.cpp         # Environmental Arduino serial stream
├── OI_Neph_AndorCam.cpp              # Andor ICCD camera control
├── OI_Neph_LabJack.cpp               # LabJack digital I/O and streaming
├── OI_Neph_LaserControl.cpp          # Laser serial communication
├── OI_Neph_LaserExecute.cpp          # Laser command execution
├── OI_NEPH_meadowlarkControl.cpp     # Meadowlark LC control
├── commonFunctions.cpp               # Shared utility functions
├── folders.cpp                       # Run-folder creation
├── OI_Neph_Header.h                  # Global constants and port assignments
├── ATMCD32D.H                        # Andor SDK header
├── LJUD_DynamicLinking.h             # LabJack UD SDK header
├── USBDRVD.H                         # Meadowlark USB SDK header
├── ATMCD32M.LIB / ATMCD32CS.dll / ATMCD32D.dll   # Andor SDK binaries
├── usbdrvd.lib / usbdrvd.dll         # Meadowlark SDK binaries
├── OI_Neph_Main.vcxproj              # Visual Studio 2012 project file
├── OI_Neph_arduino/
│   └── OI_Neph_arduino.ino           # Environmental monitor Arduino sketch
├── Galvanometer_Integrated_Functionality_Final/
│   └── Galvanometer_Integrated_Functionality_Final.ino  # Galvanometer Arduino sketch
├── TASKFILE_EXAMPLE.txt              # Example task file
├── TASKFILE_INFO.txt                 # Task file command reference
└── TASK_INFO.txt                     # Task file rules and key bindings
```

---

## Building the C++ Code

**Requirements:**
- Windows (code uses Win32 API, MFC, COM ports)
- Visual Studio 2012 or compatible
- Andor SDK installed (provides `ATMCD32D.dll`, `ATMCD32M.LIB`)
- LabJack UD driver installed
- Meadowlark USB driver installed

**Steps:**
1. Open `OI_Neph_Main.vcxproj` in Visual Studio.
2. Set configuration to **Release | Win32**.
3. Verify **Additional Dependencies** under `Linker → Input` includes `usbdrvd.lib` and `atmcd32m.lib`.
4. Build solution (`Ctrl+Shift+B`).
5. Copy the SDK DLLs (`ATMCD32CS.dll`, `ATMCD32D.dll`, `usbdrvd.dll`) into the `Release/` output folder alongside the compiled `.exe`.

**Key port/hardware constants** (edit in `OI_Neph_Header.h` before building):
```cpp
#define LASER_PORT       "COM1"
#define ENV_ARDUINO_PORT "COM6"
#define GAL_ARDUINO_PORT "COM4"
```

---

## Arduino Setup

### Environmental Monitor (`OI_Neph_arduino/`)
Upload to a standard **Arduino Uno** via the Arduino IDE.
Monitors temperature (3×) and pressure; controls the power relay and laser safety interlock.

| Pin | Signal |
|---|---|
| A0–A2 | Temperature sensors (TMP36) |
| A7 | Pressure sensor |
| D3 | Interlock relay output |
| D10 | Power relay output |
| D12 | Computer power switch |

Safety thresholds (modify in sketch):
- Temp start/warn/shutdown: 40 / 45 / 50 °C
- Pressure start/warn/shutdown: 12 / 10 / 7 PSI

### Galvanometer Controller (`Galvanometer_Integrated_Functionality_Final/`)
Upload to an **Arduino Mega 2560**. Controls the galvanometer DAC for beam scanning and tracking.

Key parameters (modify in sketch before uploading):
```cpp
int threshold = 440;   // Position sensor signal threshold (beam found vs. lost)
int centerX   = 509;   // Position sensor X center (no-beam baseline)
int centerY   = 509;   // Position sensor Y center (no-beam baseline)
unsigned int Initial_X = 32400;  // Beam start position X
unsigned int Initial_Y = 14000;  // Beam start position Y
```

**Galvanometer ↔ LabJack signal mapping:**

| Arduino Pin | Direction | LabJack Pin | Meaning |
|---|---|---|---|
| A6 (PINF bit 6) | IN | FiO6 | Clear-to-scan from PC |
| 5 (PORTE bit 3) | OUT | FiO5 | Clear-to-fire laser |
| 6 (PORTH bit 3) | OUT | — | Interlock relay |
| 7 (PORTH bit 4) | OUT | FiO7 | Beam-found OK |
| 4 (PORTG bit 5) | OUT | — | Shutter open |

---

## Running the Instrument

1. Power on all hardware (laser, camera, LabJack, Arduinos).
2. Upload Arduino sketches if needed (see above).
3. Create a **task file** named `taskfile.txt` in the same directory as the `.exe` (see `TASKFILE_EXAMPLE.txt`).
4. Run `OI_Neph_Main.exe`.

**Key runtime controls (keyboard):**

| Key | Action |
|---|---|
| `Q` / `q` | Quit task file loop |
| `1` | Enable scan mode |
| `0` | Disable scan mode |
| `W` / `w` | Skip current WAIT command |
| `S` / `s` | Break from environmental Arduino stream |

---

## Task File Reference

Task files are plain text. Lines starting with `#` are comments.
Full command list: see `TASKFILE_INFO.txt` and `TASK_INFO.txt`.

| Command | Argument | Description |
|---|---|---|
| `LASER_ON` | — | Start laser + galvanometer thread |
| `LASER_OFF` | — | Stop laser |
| `LASER_SETCURR` | `<float>` (A) | Set laser diode current |
| `LASER_SET_PRF` | `<double>` (Hz) | Set pulse repetition frequency |
| `SET_EXPOSURE` | `<float>` (ms) | Set camera exposure time |
| `ACQUIRE_IMAGE` | — | Wait for galvanometer lock, then acquire |
| `GAIN` | `<int>` | Set camera gain |
| `GATE_WIDTH` | `<double>` (ps) | Set camera gate width |
| `A_DELAY` | `<double>` (ps) | Set camera A delay |
| `REP_RATE` | `<double>` (Hz) | Set camera repetition rate |
| `CCD_TEMP` | `<int>` (°C) | Set CCD temperature |
| `LC1_ROTATION` | `<double>` (°) | Set LC1 rotation angle |
| `LC2_RETARDANCE` | `<double>` (waves) | Set LC2 retardance |
| `WAIT` | `<int>` (ms) | Pause execution |
| `LOOP_INDEF` | — | Loop remaining commands indefinitely |
| `DEBUG` | — | Run without auto-shutdown |

---

## License

Copyright 2014 Reed Espinosa / UMBC Laboratory for Aerosols, Clouds, and Optics

Licensed under the Apache License, Version 2.0. See [LICENSE](LICENSE) for details.
