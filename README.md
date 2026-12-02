> 🇧🇷 **[Leia em Português](README.pt-BR.md)**

# Xbox 360 Native USB Bluetooth (`xbox360-bluetooth`)

[![Platform](https://img.shields.io/badge/Platform-Xbox%20360%20(PowerPC)-107C10?logo=xbox)](docs/xbox360-usb.md)
[![Language](https://img.shields.io/badge/Language-C11%20(zero--alloc%2C%20zero--FPU)-00599C?logo=c)](src/README.md)
[![Controllers](https://img.shields.io/badge/Controllers-PS4%20%7C%20PS5%20%7C%20Xbox%20BT-blue)](#controller-compatibility)
[![Community Testers Welcome](https://img.shields.io/badge/Testers-Welcome!-orange)](https://github.com/JoaoCarlosPereira/xbox360-bluetooth/issues/new?template=hardware-report.yml)

**Use PlayStation (DualShock 4 / DualSense) and modern Xbox (One S / Elite 2 / Series X\|S) Bluetooth controllers on a modded Xbox 360 with a cheap $5 USB Bluetooth dongle — no Brook Wingman or external converter required.**

`xbox360-bluetooth` is an open-source, from-scratch Bluetooth stack (USB HCI + L2CAP HID + BLE/HOGP) written in pure C11 for the Xbox 360 kernel. It runs as a resident **DashLaunch plugin** (`bt360_proto.xex`) paired with a native 720p **UI app** (`BTManager.xex`) for Aurora. Games and Aurora see your Bluetooth controllers as native Xbox 360 gamepads with full analog sticks, triggers, Guide button, and rumble.

> **Ready-to-use binaries** are included in the [`xbox/`](xbox/) folder — no compilation needed to try it on your console.

---

## Features

- **Modern wireless controllers on Xbox 360:** Supports **DualShock 4 (PS4)**, **DualSense (PS5)**, and **Xbox One S / Elite 2 / Series X\|S** (both BR/EDR and BLE/HOGP).
- **2 simultaneous Bluetooth controllers:** Play local multiplayer with two Bluetooth controllers at once (even mixed models, e.g. a DualShock 4 + DualSense or Xbox controller).
- **Original Xbox 360 controller stays on Player 1:** When plugged in or synced, your stock 360 controller stays isolated on P1 while Bluetooth controllers automatically take the next available player slots.
- **Auto-reconnect on boot:** Stores up to 4 paired controllers and their Link Keys in `Usb:\bt_devices.ini`. On subsequent boots, just press the PS or Xbox button to reconnect — no need to reopen the app.
- **Native Rumble & Guide Button:** In-game vibration is forwarded directly to Bluetooth controllers, and the PS / Xbox button triggers the Xbox Guide.
- **Native 720p Companion App (`BTManager.xex`):** Pair, disconnect, swap player slots, identify controllers (`LB` + hold `SHARE` / `Create` / `View`), or forget devices right from Aurora.
- **Auto-sleep:** Idle Bluetooth controllers automatically power off after 15 minutes to save battery.

---

## Hardware Compatibility (Call for Community Testers!)

> **Help expand the compatibility list!** If you test a dongle or controller on real Xbox 360 hardware, please submit a quick **[Hardware Compatibility Report](https://github.com/JoaoCarlosPereira/xbox360-bluetooth/issues/new?template=hardware-report.yml)** (takes 30 seconds).

### Controllers

| Controller | Protocol | Status |
| :--- | :--- | :--- |
| **Sony DualShock 4 (PS4)** | Classic BT (BR/EDR) | ✅ **Validated on real Xbox 360 hardware** (pairing, 2x simultaneous, rumble, auto-reconnect) |
| **Sony DualSense (PS5)** | Classic BT (BR/EDR) | 🧪 **Implemented & unit-tested** — awaiting real-console confirmation |
| **Xbox One S / Elite 2 / Series X\|S** | BR/EDR & BLE/HOGP (BT 4.0+ dongle required for BLE / fw `5.11+`) | 🧪 **Implemented & unit-tested** — awaiting real-console confirmation |

### USB Bluetooth Dongles (`0xE0/0x01/0x01`)

| Adapter / Chipset | VID:PID | External Firmware Needed? | Status |
| :--- | :--- | :--- | :--- |
| **UGREEN (Realtek RTL8761BU)** | `2B89:8761` | Yes (`rtl8761bu_fw.bin` included in `xbox/`) | ✅ **Validated on real Xbox 360 hardware** |
| **TP-Link UB500 / Orico / Baseus / Generic (RTL8761BU / RTL8761B / RTL8821C)** | `2357:0604`, `0BDA:8771`, etc. | Yes (`Usb:\bt_fw\` or `Usb:\`) | 🧪 **Supported (same chipset family)** — needs community test |
| **CSR8510 A10 & generic clones** | `0A12:0001` | **No** (Plug & Play) | 🧪 **Generic support active** — needs community test |
| **Barrot BR8051 / BR8554 / BR8654 (BT 5.3/5.4)** | `33FA:0010` | **No** (Plug & Play) | 🧪 **Generic support active** — needs community test |
| **Actions ATS2851 (BT 5.3)** | `10D7:B012` | **No** (Plug & Play) | 🧪 **Generic support active** — needs community test |
| **Intel (AX200 / AX210 / 8265)** | `8087:*` | Yes (`.sfi`/`.ddc`) | ❌ **Not supported** (explicitly rejected) |

---

## Requirements

- Modded Xbox 360 running **DashLaunch + Aurora** (tested on retail kernel `2.0.17559.0` with **ABadAvatar + XeUnshackle**).
- FAT32 USB drive (the same drive Aurora boots from).
- A standard USB Bluetooth adapter (`0xE0/0x01/0x01`).
- **Disable conflicting input plugins:** Do **not** run `hiddriver360` or `X360Remap` at the same time — they hook the same XamInput calls and will conflict.

---

## Installation

### Option A: Auto-Installer (Recommended — FTP or USB)

- **Windows (no Python required):** Download [`install.bat`](https://github.com/JoaoCarlosPereira/xbox360-bluetooth/releases/latest) and **double-click it** (uses built-in Windows PowerShell).
- **Linux / macOS:** Run the zero-dependency Python 3 installer:
  ```bash
  python3 scripts/install.py
  ```

The installer lets you choose:
1. **FTP over network** — enter your Xbox 360 IP (Aurora / Freestyle / XeXMenu FTP), pick `Usb0` or `Hdd1`, and it uploads all files automatically.
2. **Local USB / HDD drive** — plug your Xbox 360 USB drive into your PC and select it.

It automatically downloads & verifies the latest release (if run standalone), backs up your existing `launch.ini`, and registers `bt360_proto.xex` in the first free DashLaunch `plugin1..plugin5` slot.

### Option B: Manual Installation

Download the 4 files from the [latest Release](https://github.com/JoaoCarlosPereira/xbox360-bluetooth/releases/latest) (or the [`xbox/`](xbox/) folder):

| File | Size | Destination on Xbox 360 |
| :--- | ---: | :--- |
| `bt360_proto.xex` | 172,032 B | `Usb:\Apps\BTManager\` |
| `BTManager.xex` | 1,310,720 B | `Usb:\Apps\BTManager\` |
| `rtl8761bu_fw.bin` | 44,484 B | `Usb:\bt_fw\` or root `Usb:\` *(Realtek only)* |
| `rtl8761bu_config.bin` | 6 B | `Usb:\bt_fw\` or root `Usb:\` *(Realtek only)* |

> The two `.bin` files are unmodified public Linux firmware blobs (`linux-firmware` `rtl_bt/rtl8761bu_*`). Plug & Play adapters (**CSR8510**, **Barrot**, **Actions**) do **not** need any `.bin` files.

### Steps

1. **(Realtek dongles only)** Copy `rtl8761bu_fw.bin` and `rtl8761bu_config.bin` to `Usb:\bt_fw\` (or the root of `Usb:\`). Skip this step for CSR8510 / Barrot / Actions dongles.
2. Copy `bt360_proto.xex` and `BTManager.xex` to `Usb:\Apps\BTManager\`.
3. Add the plugin to an open slot in your DashLaunch `launch.ini`:
   ```ini
   [Plugins]
   plugin1 = Usb:\Apps\BTManager\bt360_proto.xex
   ```
   *(If `plugin1` is already taken, use `plugin2`–`plugin5`.)*
4. Plug your USB Bluetooth dongle into any USB port on the Xbox 360 and leave it connected.
5. Boot your console normally into **Aurora**.
6. Wait ~15 seconds on Aurora. Your USB drive will blink once as the plugin re-arms the USB bus so the kernel hands over the already-connected dongle. Wait for the **"Adaptador Bluetooth pronto"** notification.
7. Launch the **Bluetooth** app (`BTManager.xex`) from Aurora.

> **Note:** `bt360_proto.xex` is loaded on full boot (updating it requires a reboot). `BTManager.xex` can be updated and relaunched anytime without rebooting.

---

## Pairing a Controller

1. Open **BTManager** in Aurora and switch to the **Buscar (Search)** tab.
2. Put your controller into pairing mode (LED blinking rapidly):
   - **PS4 (DualShock 4):** Hold **SHARE + PS**.
   - **PS5 (DualSense):** Hold **Create + PS**.
   - **Xbox (One S / Elite 2 / Series X\|S):** Turn it on and hold the top **Sync** button.
3. Press **Y** to scan (~60 seconds; scans both Classic BT and BLE simultaneously on BT 4.0+ adapters).
4. Select your controller from the list and press **A** to pair.

Once paired, the controller address and Link Key are saved to `Usb:\bt_devices.ini`. Next time you boot the Xbox 360, just turn on your controller — it will reconnect automatically.

---

## Known Limitations

- **Gamepads only:** Keyboards, mice, and Bluetooth headsets are not supported.
- **Max 2 active BT controllers** simultaneously (4 saved in memory).
- **Native Profile Sign-In screen ("Sign In") & Guide HUD:** Keystroke injection (`XamInputGetKeystroke`) for native system menus is still being confirmed on hardware; if a BT controller doesn't navigate the profile picker, use an original 360 controller to exit that screen.
- **One-time USB bus re-arm:** Happens ~15 seconds after Aurora loads (USB devices briefly disconnect and reconnect once). Leave both the USB drive and Bluetooth dongle plugged in.
- **Missing Realtek firmware:** If a Realtek dongle requires external firmware and the `.bin` files are missing, the plugin displays `"Firmware do adaptador ausente no USB."`.

---

## Technical Architecture

For developers, reverse engineers, and contributors:

- **Pure C11, zero `malloc`, zero FPU/VMX:** Built with `xsdk-gcc` targeting Big-Endian PowerPC (`xboxkrnl.exe` retail `17559`), avoiding floating-point and VMX registers inside kernel/interrupt hooks.
- **Direct Kernel USB Transport:** Talks directly to `xboxkrnl.exe` `Usbd*` ordinals (`740–759`) with `UsbTrb` / `UsbControlTrb`, Interrupt IN event reassembly, and Bulk ACL transfer.
- **Custom Protocol Stack:** Implements HCI, SSP (`NoInputNoOutput`), Link Key persistence, Realtek EPATCH v1 firmware uploader, L2CAP HID (`PSM 0x0011` / `0x0013`), and BLE/HOGP.
- **Hybrid Plugin + IPC UI:** `bt360_proto.xex` runs resident in memory; `BTManager.xex` communicates with it via a lightweight IPC mailbox and renders a 720p UI over `xsdk`.

Explore the codebase and docs:
- Source code & build guide: [`src/README.md`](src/README.md)
- System architecture: [`docs/architecture.md`](docs/architecture.md)
- Xbox 360 USB kernel internals: [`docs/xbox360-usb.md`](docs/xbox360-usb.md)
- USB Bluetooth HCI & chipset compatibility: [`docs/bluetooth-hci.md`](docs/bluetooth-hci.md) · [`docs/compatibility.md`](docs/compatibility.md)
- Development handoff & test log: [`STATUS.md`](STATUS.md)
