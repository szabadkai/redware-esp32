# REDWARE! — 213 Mega Microgames (ESP32-S3 AMOLED 1.91")

A 60 Hz Little Red Riding Hood WarioWare-style **1-button 213-microgame cartridge** for the **LILYGO T-Display-S3 AMOLED 1.91"** (ESP32-S3R8, 536×240 RM67162 QSPI AMOLED) — matching the exact microgame count of **WarioWare, Inc.: Mega Microgame$!** (**200 unique hand-crafted regular microgames + 13 multi-phase Boss battles = 213 total**).

Powered by **27 lossless custom Aseprite sprite sheets** (including the towering native 96×96 **Briar Hart**), **17 themed character stages** + **`ALL 213 MIX`** + **`13 BOSS RUSH!`**, a persistent NVS **`SEEN: XXX/213`** discovery tracker with unseen-first deck shuffling, 4-heart lives, burning bomb-fuse timer, **SPEED UP!!** tiers, hitstop freeze-frames, screen shake, and persistent high scores.

## The 213 Microgames Across 18 Stages

1. **Forest & Fairytale (24)** — `mg_pack1.cpp`, `mg_pack2.cpp`, `mg_pack3.cpp`
2. **Grandma's Cottage & Kitchen (10)** — `mg_stage_cottage.cpp`
3. **Woodcutter Tools & Sports (10)** — `mg_stage_camp.cpp`
4. **Witch's Cauldron & Magic (10)** — `mg_stage_witch.cpp`
5. **Hunter, River & Summit (10)** — `mg_stage_hunter.cpp`
6. **Pip's Carnival & Cat's Rooftops (10)** — `mg_stage_carnival.cpp`
7. **9-Bit Retro Fairytale Vol. 1 (9)** — `mg_stage_retro.cpp`
8. **Absurd Close-Up Mix Vol. 1 (9)** — `mg_stage_absurd.cpp`
9. **Sweet Bakery & Pantry (12)** — `mg_stage_bakery.cpp`
10. **Deep Lantern Woods (12)** — `mg_stage_woods2.cpp`
11. **Fairytale Olympics (12)** — `mg_stage_sports.cpp`
12. **Haunted Midnight (12)** — `mg_stage_spooky.cpp`
13. **Bard's Rhythm & Sound (12)** — `mg_stage_music.cpp`
14. **Brain & Puzzles (12)** — `mg_stage_brain.cpp`
15. **Sky, Sea & Voyage (12)** — `mg_stage_sea.cpp`
16. **9-Bit Retro Fairytale Vol. 2 (12)** — `mg_stage_retro2.cpp`
17. **Absurd Close-Up Mix Vol. 2 (12)** — `mg_stage_absurd2.cpp`
18. **13 Multi-Phase Boss Battles** — `mg_bosses.cpp`:
    Wolf Boss · Bell Widow · The Tollkeeper · 96×96 Briar Hart · Mega Witch Cauldron · Rogue Hunter 3× Duel · 8-Bit Mecha Wolf · Blood-Moon Alpha · Cave Bear King · Ancient Tree Titan · Phantom Graveyard King · Rooftop Cat Chase · 4-Phase Grand Mix Finale

## Hardware & Controls
Supports **both** LilyGO T-Display-S3 boards from the same codebase:

| Board | Display | Buttons | Build Flag |
| :--- | :--- | :--- | :--- |
| **LILYGO T-Display-S3 AMOLED 1.91"** *(default)* | 536×240 RM67162 75 MHz QSPI AMOLED | `GPIO 0` + `GPIO 21` *(+ CST816T touch)* | *(none — default)* |
| **LILYGO T-Display-S3 IPS LCD 1.9"** *(non-AMOLED)* | 320×170 ST7789V 16 MHz 8-bit 8080 IPS LCD | `GPIO 0` + `GPIO 14` *(+ CST816S touch)* | `-DBOARD_T_DISPLAY_S3_LCD` |

- **Pipeline**: `268×120` double-buffered internal-SRAM pixel-art canvas, Core 0 ping-pong DMA upscaled at **locked 60.0 FPS**
- **Controls**:
  - **In-Game (100% 1-Button)**: Either onboard button (`BTN1` or `BTN2`, or tap anywhere on touch variants)
  - **Title Screen**: `BTN1` (`GPIO 0`) plays · `BTN2` (`GPIO 21` on AMOLED / `GPIO 14` on LCD) cycles Stage Select (`ALL 213 MIX`, Stages 1–17, `13 BOSS RUSH!`) · **Hold ~0.8 s** flips screen **180°** (saved to NVS)
  - **Game Over**: `BTN1` retries immediately · `BTN2` returns to Title / Stage Select

## Build & Flash (`arduino-cli`)
```bash
git clone https://github.com/szabadkai/redware-esp32.git redware_esp32
FQBN="esp32:esp32:esp32s3:USBMode=hwcdc,CDCOnBoot=cdc,CPUFreq=240,FlashMode=qio,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,UploadSpeed=921600"

# 1) T-Display-S3 AMOLED 1.91" (default):
arduino-cli compile --fqbn "$FQBN" redware_esp32
arduino-cli upload -p /dev/cu.usbmodem* --fqbn "$FQBN" redware_esp32

# 2) T-Display-S3 IPS LCD 1.9" (non-AMOLED):
arduino-cli compile --fqbn "$FQBN" --build-property "compiler.cpp.extra_flags=-DBOARD_T_DISPLAY_S3_LCD" redware_esp32
arduino-cli upload -p /dev/cu.usbmodem* --fqbn "$FQBN" redware_esp32
```
