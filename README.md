# REDWARE! (ESP32-S3 AMOLED 1.91")

A 60 Hz Little Red Riding Hood WarioWare-style **1-button mega microgame collection** for the **LILYGO T-Display-S3 AMOLED 1.91"** (ESP32-S3R8, 536×240 RM67162 QSPI AMOLED).

Features **24 unique 1-button microgames + 4 multi-phase Boss battles (28 total)** powered by **27 lossless custom Aseprite sprite sheets** (including the towering native 96×96 Briar Hart!), 4-heart lives, burning bomb-fuse timer, escalating **SPEED UP!!** tiers every 4 stages, **BOSS STAGE!** every 6th stage (+1 heart on clear), hitstop freeze-frames, screen shake, and persistent NVS high scores.

## 24 Regular Microgames
1. **JUMP!** — Leap over charging Wild Boars & Brambles *(Tap)*
2. **WAIT… SLASH!** — Blood-moon quick-draw duel vs. the Big Bad Wolf *(Reflex Tap on `!`)*
3. **HIDE IN LIGHT!** — Crouch under Red's cloak when the Forest Witch's spotlight sweeps *(Hold to Hide)*
4. **CHOP!** — Woodcutter vs. Living Tree sweet-spot timing bar *(Gauge Timing)*
5. **BONK WOLF!** — Bonk the Wolf in Disguise, spare the real Grandmother *(Decision / Restraint)*
6. **BREAK FREE!** — Mash rapidly to escape Thorn Brambles before the Wolf arrives *(Rapid Mash)*
7. **CATCH WISP!** — Snatch the swooping Will-o'-Wisp inside the golden ring *(Moving Target)*
8. **GLIDE! DODGE!** — Cloak-flap weave past swooping Forest Crows *(Flappy Glide)*
9. **POP ALL!** — Sweeping reticle stomp on Spore Mushrooms *(Aim Sweep)*
10. **SNEAK PAST!** — Sprint past the sleeping Brown Bear, freeze when it wakes *(Red Light / Green Light)*
11. **STAG JUMP!** — Dawn canyon chasm leap with the Forest Stag *(Hold Power & Release)*
12. **DUCK!** — Nimble timed duck-roll under the Rogue Hunter's crossbow bolts *(Timed Dodge)*
13. **FLASH GHOST!** — Rotating graveyard lantern beam to vaporize Ghost Hunters *(360° Radar)*
14. **STACK PIES!** — Drop swinging berry pies onto Red's picnic basket in Mother's bakery *(Crane Dropper)*
15. **SHOO RAVEN!** — Swat dive-bombing Ravens away from the steaming apple pie *(Dive-Bomb Swat)*
16. **BALANCE!** — Rooftop tightrope balance with Cat Woman against shifting wind *(1-Button Torque Balance)*
17. **FIND PIP!** — Track Pip under 3 shuffling carnival baskets and pick the winner *(Shell Game)*
18. **WARM UP!** — Pump the snowy cabin hearth bellows into the cozy gold heat band *(Hold Pump)*
19. **BRAKE!** — Slam the minecart brakes before the broken river gorge bridge *(Momentum Stop)*
20. **LOCK FOE!** — Midnight peephole bouncer: lock out Strangers/Wolves, let Family in *(Fast Bouncer)*
21. **PULL!!** — Active tug-of-war to yank Wolf & Boar into the meadow mud pit *(Mash Tug-of-War)*
22. **MAKE A WISH!** — Catch a diagonal shooting star inside the crescent moon ring *(Alignment)*
23. **RING 3X!** — Hit 3 clean chimes as the stained-glass chapel bell swings through gold *(3-Beat Rhythm)*
24. **TOSS APPLE!** — Oscillating angle cannon to toss apples into Grandma's tower window *(Angle Toss)*

## 4 Multi-Phase Boss Battles
25. **BOSS: PARRY!** — 3-hit parry battle against the 48×48 **Wolf Boss**
26. **BOSS: REFLECT!** — Bat 3 cursed bell orbs back into the 48×48 **Bell Widow**
27. **BOSS: TOLLKEEPER!** — Jump lightning ground shockwaves and smash **The Tollkeeper**'s 3 soul seals
28. **BOSS: BRIAR HART!** — Leap emerald brambles and win 3 rapid-mash antler clashes against the colossal 96×96 **Briar Hart**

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
