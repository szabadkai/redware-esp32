# REDWARE! (ESP32-S3 AMOLED 1.91")

A 60 Hz Little Red Riding Hood WarioWare-style **1-button microgame collection** for the **LILYGO T-Display-S3 AMOLED 1.91"** (ESP32-S3R8, 536×240 RM67162 QSPI AMOLED).

Features **10 distinct 1-button microgames + 2 multi-hit 48×48 Boss battles**, 4-heart lives, burning bomb-fuse timer, escalating **SPEED UP!!** tiers every 4 stages, **BOSS STAGE!** every 8th stage (+1 heart on clear), hitstop freeze-frames, screen shake, and persistent NVS high scores.

## Microgames
1. **JUMP!** — Leap over charging Wild Boars & Brambles
2. **WAIT… SLASH!** — Blood-moon quick-draw duel vs. the Big Bad Wolf
3. **HIDE IN LIGHT!** — Hold to crouch under Red's cloak when the Forest Witch's spotlight sweeps
4. **CHOP!** — Woodcutter vs. Living Tree sweet-spot timing bar
5. **BONK WOLF!** — Bonk the Wolf in Disguise, spare the real Grandmother
6. **BREAK FREE!** — Mash rapidly to escape Thorn Brambles before the Wolf arrives
7. **CATCH WISP!** — Snatch the swooping Will-o'-Wisp inside the golden ring
8. **GLIDE! DODGE!** — Cloak-flap weave past swooping Forest Crows
9. **POP ALL!** — Sweeping reticle stomp on Spore Mushrooms
10. **SNEAK PAST!** — Hold to run past the sleeping Brown Bear, release to freeze when it wakes
11. **BOSS: PARRY!** — 3-hit parry battle against the 48×48 **Wolf Boss**
12. **BOSS: REFLECT!** — Bat 3 cursed bell orbs back into the 48×48 **Bell Widow**

## Hardware & Controls
- **Board**: LILYGO T-Display-S3 AMOLED 1.91" (`BOARD_AMOLED_191`, ESP32-S3R8, 16 MB Flash, 8 MB OPI PSRAM)
- **Display**: 536×240 RM67162 landscape QSPI AMOLED at 75 MHz (`268×120` double-buffered in internal SRAM, 2× Core 0 ping-pong DMA upscaled at **60.0 FPS**)
- **1-Button Input**: Press **GPIO 0** or **GPIO 21** (or tap anywhere on screen on touch-equipped CST816T 1.91" boards)
  - Hold the button (~0.8 s) on the title screen to flip the display **180°** (saved to NVS)

## Build & Flash (`arduino-cli`)
Clone into a folder matching the `.ino` sketch name:
```bash
git clone https://github.com/szabadkai/redware-esp32.git redware_esp32
```

Compile and upload (requires `esp32:esp32` Arduino core):
```bash
FQBN="esp32:esp32:esp32s3:USBMode=hwcdc,CDCOnBoot=cdc,CPUFreq=240,FlashMode=qio,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,UploadSpeed=921600"
arduino-cli compile --fqbn "$FQBN" redware_esp32
arduino-cli upload -p /dev/cu.usbmodem* --fqbn "$FQBN" redware_esp32
```
