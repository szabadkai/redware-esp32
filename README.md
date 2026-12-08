# REDWARE! — 100 Mega Microgames (ESP32-S3 AMOLED 1.91")

A 60 Hz Little Red Riding Hood WarioWare-style **1-button 100-microgame mega-collection** for the **LILYGO T-Display-S3 AMOLED 1.91"** (ESP32-S3R8, 536×240 RM67162 QSPI AMOLED).

Features **92 unique hand-crafted 1-button microgames + 8 multi-phase Boss battles = 100 microgames total**, powered by **27 lossless custom Aseprite sprite sheets** (including the towering native 96×96 **Briar Hart**), **8 themed character stages** + **ALL 100 MIX** + **8 BOSS RUSH**, an NVS **`SEEN: XX/100`** discovery tracker with unseen-first deck shuffling, 4-heart lives, burning bomb-fuse timer, **SPEED UP!!** tiers, hitstop freeze-frames, screen shake, and persistent high scores.

## The 100 Microgames Across 9 Stages

### 1. Forest & Fairytale (24) — `mg_pack1.cpp`, `mg_pack2.cpp`, `mg_pack3.cpp`
`JUMP!` · `WAIT... SLASH!` · `HIDE IN LIGHT!` · `CHOP!` · `BONK WOLF!` · `BREAK FREE!` · `CATCH WISP!` · `GLIDE! DODGE!` · `POP ALL!` · `SNEAK PAST!` · `STAG JUMP!` · `DUCK!` · `FLASH GHOST!` · `STACK PIES!` · `SHOO RAVEN!` · `BALANCE!` · `FIND PIP!` · `WARM UP!` · `BRAKE!` · `LOCK FOE!` · `PULL!!` · `MAKE A WISH!` · `RING 3X!` · `TOSS APPLE!`

### 2. Grandma's Cottage & Kitchen (10) — `mg_stage_cottage.cpp`
Pancake Flip · Toast Pop Catch · Pour Tea to Line · Blow Out Birthday Candles · Spin the Plate · Fly Swat · Slice the Bread · Kettle Whistle Reflex · Cookie Dunk · Chimney Soot Puff

### 3. Woodcutter Tools & Sports (10) — `mg_stage_camp.cpp`
Hammer the Nail · Saw the Log · Axe Bullseye Throw · Anvil Horseshoe Forge · Bowling Strike · Golf Putt · Jump Rope · Stump Arm Wrestle · Campfire Marshmallow Roast · High Striker Bell

### 4. Witch's Cauldron & Magic (10) — `mg_stage_witch.cpp`
Potion Ingredient Drop · Broomstick Flight · Kiss the Toad (Not the Wolf!) · Snip the Spider Web · Mid-Air Garlic Chop · Catch Falling Spellbook · Total Eclipse Alignment · Spinning Rune Stop · Haunted Mirror Smash · Cauldron Temperature Boil

### 5. Hunter, River & Summit (10) — `mg_stage_hunter.cpp`
William Tell Apple Shot · Jam the Bear Trap · Fishing Bobber Yank · Ice Slope Brake · Avalanche Sprint · Brook Fish Spear · Canyon Slingshot · Stag Snare Cut · Cliff Rock Climb · Storm Umbrella vs. Golden Raindrop

### 6. Pip's Carnival & Cat's Rooftops (10) — `mg_stage_carnival.cpp`
Balloon Pump (Don't Pop!) · Carnival Roulette · Ring Toss · Hook the Golden Duck · Human Cannonball · Odd Mushroom Out · Count the Crows · Rooftop Chimney Vault · Laser Dot Pounce · Moonlight Lute Strum

### 7. 9-Bit Retro Fairytale (9) — `mg_stage_retro.cpp`
Barrel Jump · Space UFO Zap · Pong Save · Frogger Road Cross · Breakout Master Brick · Lunar Lander Touchdown · Duck Blaster · Pac-Chomp Ghost · Flagpole Grab

### 8. WarioWare Absurd Close-Up Mix (9) — `mg_stage_absurd.cpp`
Pick the Giant Wolf's Nose · Pull the Loose Tooth · Stop the Sneeze · Shave the Werewolf · Slap the Mosquito · Thread the Needle · Key Into Keyhole · DO NOT PRESS the Big Red Button · Yank the Giant Radish

### 9. 8 Epic Multi-Phase Boss Battles — `mg_bosses.cpp`
1. **Wolf Boss** *(3-Hit Lunge Parry)*
2. **Bell Widow** *(3-Hit Cursed Orb Reflect)*
3. **The Tollkeeper** *(Jump Lightning Shockwaves → Smash Soul Seals)*
4. **96×96 Briar Hart** *(Jump Emerald Brambles → 3 Rapid-Mash Antler Clashes)*
5. **Mega Witch Cauldron** *(Duck Hex Beams → Tip the Boiling Cauldron)*
6. **Rogue Hunter Showdown** *(3-Round Quick-Draw Duel)*
7. **8-Bit Mecha Wolf** *(Retro Space Shooter Boss)*
8. **Final Blood-Moon Alpha** *(Parry → Mash Clash → Quick-Draw Slash Grand Finale)*

## Hardware & Controls
- **Board**: LILYGO T-Display-S3 AMOLED 1.91" (`BOARD_AMOLED_191`, ESP32-S3R8, 16 MB Flash, 8 MB OPI PSRAM)
- **Display**: 536×240 RM67162 landscape QSPI AMOLED at 75 MHz (`268×120` double-buffered in internal SRAM, 2× Core 0 ping-pong DMA upscaled at **locked 60.0 FPS**)
- **Controls**:
  - **In-Game (100% 1-Button)**: Either **GPIO 0** or **GPIO 21** (or tap anywhere on CST816T touch boards)
  - **Title Screen**: `BTN1` (GPIO 0) plays · `BTN2` (GPIO 21) cycles Stage Select (`ALL 100 MIX`, Stages 1–8, `8 BOSS RUSH!`) · **Hold ~0.8 s** flips screen **180°** (saved to NVS)
  - **Game Over**: `BTN1` retries immediately · `BTN2` returns to Title / Stage Select

## Build & Flash (`arduino-cli`)
```bash
git clone https://github.com/szabadkai/redware-esp32.git redware_esp32
FQBN="esp32:esp32:esp32s3:USBMode=hwcdc,CDCOnBoot=cdc,CPUFreq=240,FlashMode=qio,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,UploadSpeed=921600"
arduino-cli compile --fqbn "$FQBN" redware_esp32
arduino-cli upload -p /dev/cu.usbmodem* --fqbn "$FQBN" redware_esp32
```
