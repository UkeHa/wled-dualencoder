# Project Halo 2 – WLED Edition

A modern **400 mm 3D-printable LED ring lamp** (optimized for the **Bambu Lab X1C**) featuring a **3D-printed clip-in diffuser**, an angled **desk console base**, and **two KY-040 rotary encoders** for direct on-device control – powered by a custom **WLED (`v16.1.0`)** dual-encoder usermod firmware.

![Project Halo 2 – Hero View](images/halo2_render_front_34_1798655399911.jpg)

> **Onshape Model:** [Project Halo 2 – WLED Edition](https://cad.onshape.com/documents/595b12763e6ed8e6757b15b4/w/8e2ebb2bb18da48813a1ae05/e/b43d78e44993fa146247c4d2)

## Views

![Project Halo 2 – 2×2 Overview](images/halo2_overview_grid.jpg)

## Repository Structure

```text
halo2/
├── cad/        # All 20 STEP files (latest export from Onshape Part Studio 1)
├── firmware/   # Prebuilt OTA firmware (.bin), usermod header, PlatformIO config & notes
└── images/     # Photorealistic studio renders from multiple angles
```

## Features & Controls

| Knob | Action | Function |
| :--- | :--- | :--- |
| **Left** (`Enc1`, `GPIO 21/23/22`) | **Rotate** | Smooth brightness dimming / increase |
| | **Short press** | Power on / off |
| | **Long press** | Toggle effect mode on / off |
| **Right** (`Enc2`, `GPIO 26/17/25`) | **Short press** | Toggle between **White mode** and **Color mode** |
| | **Rotate (White mode)** | Adjust color temperature warmer / cooler (approx. `2000–6500 K`) |
| | **Rotate (Color mode)** | Cycle through the HSV color wheel |
| | **Rotate (Effect mode)** | Cycle through WLED effects |
| | **Long press** | Next saved preset |

*Note: White mode generates white tones via RGB mixing for addressable RGB LEDs (no dedicated CCT/warm-white channel is driven).*

## Required Hardware (Non-Printed Parts)

* **1×** ABC! WLED Controller V43 (5–24 V, ESP32-WROOM-32E, Wi-Fi version)
* **1×** WS2812E LED strip (`10 mm` wide, approx. `1.15 m` long)
* **2×** KY-040 rotary encoders (M7 thread)
* **1×** `5.5 × 2.1 mm` panel-mount DC barrel jack
* **1×** Matching power supply with a `5.5 × 2.1 mm` barrel plug (matched to your LED strip voltage, typically `5 V` for WS2812E)
* **1× set** Male–Female Dupont jumper wires for wiring the rotary encoders (no soldering required)
* **M3 screws** (optional **M3 heat-set inserts** for the bottom cover / controller mount)
* **Filament:** Color of your choice for the ring & base, plus white/translucent filament for the clip-in diffuser

## 3D-Printed Parts (`cad/`)

All **20 STEP files** are exported and ready in [`cad/`](cad/):

* **Base & ring cradle:** `01_Basis_Pultdeckel_mit_Ringsockel.step`, `01b_Ringsockel_60deg_Vorne.step`, `01c_Ringsockel_60deg_Hinten.step`, `02_Basis_Bodenwanne_mit_WLED_Halter.step`
* **Light ring (400 mm outer / 356 mm inner diameter, 22 mm depth):** `2×` each of `03_Ring_Segment_Rechts_100deg`, `04_Ring_Segment_Oben_100deg`, `05_Ring_Segment_Links_100deg`
* **Rotary knobs:** `06_KY040_Drehknopf_Links_Helligkeit.step`, `07_KY040_Drehknopf_Rechts_Farbtemp.step`
* **Diffuser (clip-in, `0.6 mm` wall thickness = 3 layers at `0.2 mm`):** `08`–`11_Diffusor_Segment_1–4_90deg.step`
* **Connectors:** `12`–`15_Steckverbinder_Pin_1–4.step`

## Wiring (ABC! WLED Controller V43)

> **Important:** Connect both KY-040 encoders to **`3V3`** (not `5V`!) and **`GND`**. ESP32 GPIOs are not 5 V tolerant.

| KY-040 Pin | Knob 1 (Left – `Enc1`) | Knob 2 (Right – `Enc2`) |
| :--- | :--- | :--- |
| `GND` | `GND` | `GND` |
| `+` | `3V3` | `3V3` |
| `CLK` | **`GPIO 21`** | **`GPIO 26`** |
| `DT` | **`GPIO 23`** | **`GPIO 17`** |
| `SW` | **`GPIO 22`** | **`GPIO 25`** |

## Flashing Firmware (OTA)

The prebuilt firmware binary is located at [`firmware/WLED_16.1.0_ABC_Halo2_DualEncoder.bin`](firmware/WLED_16.1.0_ABC_Halo2_DualEncoder.bin) (target: classic ESP32, 4 MB flash, Wi-Fi without Ethernet adapter). Additional notes are in [`firmware/README_Firmware.txt`](firmware/README_Firmware.txt).

1. Before updating, create a config backup under **Config → Security & Updates**.
2. Open **Config → Security & Updates → Manual OTA Update**.
3. Select `WLED_16.1.0_ABC_Halo2_DualEncoder.bin` and start the update.
4. After rebooting, verify the pin mapping under **Config → Usermods → Halo2DualEncoder** (`Enc1: CLK 21, DT 23, SW 22` / `Enc2: CLK 26, DT 17, SW 25`).
5. If either knob rotates in the opposite direction, enable `enc1-invert` or `enc2-invert` in the usermod settings.

## Building from Source

The usermod source files are included in [`firmware/`](firmware/):

* [`firmware/usermod_halo2_dual_encoder.h`](firmware/usermod_halo2_dual_encoder.h)
* [`firmware/platformio_override.ini`](firmware/platformio_override.ini)

To build it yourself, clone WLED (`v16.1.0` / `v16.0.1` per `README_Firmware.txt`), copy the usermod header into `usermods/halo2_dual_encoder/` (with a `halo2_dual_encoder.cpp` calling `REGISTER_USERMOD(halo2_dual_encoder);`), place `platformio_override.ini` in the WLED root, and compile with PlatformIO:

```bash
pio run -e halo2_abc_v43_wifi
```
