# OpenBCI Cyton – Simulink S-Function

A real-time Simulink S-Function that streams EEG data from an **OpenBCI Cyton** board over a serial (COM) port directly into a Simulink model.

![OpenBCI Simulink Block](docs/OpenBCI.png)

---

## Overview

The block reads the 33-byte binary packets produced by the Cyton board, decodes all 8 EEG channels, and outputs them as a `1×8` double vector (µV) at each simulation time step. Dropped or malformed packets are filled with `NaN` so downstream blocks can detect gaps without crashing the simulation.

| Property | Value |
|---|---|
| Channels | 8 (EEG) |
| Output unit | µV |
| Baud rate | 115 200 |
| Packet size | 33 bytes |
| Scale factor | ≈ 0.02235 µV / LSB |

---

## Prerequisites

### Hardware
- OpenBCI Cyton board (8-channel)
- USB dongle connected and recognised as a COM port on Windows

### Software
- **MATLAB / Simulink** (tested on R2023a+)
- The [**NeuroScope**](https://github.com/neural-bit/NeuroScope) project — clone or download it first, as the Simulink model and compiled MEX files live there

---

## Getting Started

### 1 — Clone NeuroScope

```bash
git clone https://github.com/neural-bit/NeuroScope.git
```

### 2 — Add the MEX files to your MATLAB path

The two compiled S-Function binaries must be on the MATLAB path before you open the model:

```matlab
addpath('path\to\NeuroScope');   % adjust to where you cloned the repo
```

Make sure both of the following files are resolvable:

| File | Purpose |
|---|---|
| `sfun_openbci.mexw64` | OpenBCI serial reader (this S-Function) |
| `sfun_time.mexw64` | Timing / sample-rate helper |

You can also add the path permanently via **Home → Set Path → Add Folder**.

### 3 — Open the Simulink model

```matlab
open('path\to\NeuroScope\OpenBCI.slx')
```

### 4 — Set the COM port

Double-click the **OpenBCI** block and enter the COM port your dongle is assigned to, e.g. `COM3`. Ports above COM9 are handled automatically.

### 5 — Run

Press **Run** (or `Ctrl+T`). The board will begin streaming and the output port will carry live µV values for all 8 channels.

---

## Block Parameters

| Parameter | Type | Example | Description |
|---|---|---|---|
| COM Port | string | `'COM3'` | Windows serial port name |

---

## Source Files

| File | Description |
|---|---|
| `OpenBCIReader.h` | Class declaration, protocol constants |
| `OpenBCIReader.cpp` | Serial I/O, packet decoding |
| `main.cpp` | Simulink S-Function callbacks (`mdlStart`, `mdlOutputs`, `mdlTerminate`) |

---

## Protocol Reference

The Cyton board streams 33-byte packets at 250 Hz (default):

```
Byte  0      : 0xA0          – start byte
Byte  1      : sample index  – 0–255, wraps
Bytes 2–25   : 8 × 3 bytes   – EEG channels, 24-bit signed big-endian
Bytes 26–31  : 6 bytes       – AUX / accelerometer
Byte  32     : 0xC0 / 0xC1  – stop byte
```

Full specification: <https://docs.openbci.com/Cyton/CytonDataFormat/>

---

## Rebuilding the MEX (optional)

If you need to recompile from source:

```matlab
mex -O OpenBCIReader.cpp main.cpp -output sfun_openbci
```

Run this from the directory containing `simstruc.h`, or ensure MATLAB's MEX include path is configured (`mex -setup`).

---

## Troubleshooting

| Symptom | Fix |
|---|---|
| `Cannot open port COMx` | Check Device Manager — the dongle port may differ. Try unplugging and re-plugging the dongle. |
| Output is all `NaN` | Board may not be streaming. Confirm the dongle LED is solid and no other application (e.g. OpenBCI GUI) has the port open. |
| `sfun_openbci` not found | The MEX file is not on the MATLAB path — repeat step 2. |
| Bad stop byte warnings in console | Normal during initial sync; if persistent, check USB cable and dongle firmware. |

---

## License

See [NeuroScope](https://github.com/neural-bit/NeuroScope) for licensing information.