#pragma once
#include <stdint.h>

// =========================================================================
//  REDWARE! 213 MEGA MICROGAMES (Matching WarioWare, Inc.: Mega Microgame$!)
//  200 Unique Hand-Crafted Regular Microgames + 13 Multi-Phase Boss Battles
//  = 213 TOTAL MICROGAMES!
// =========================================================================

enum StageTheme : uint8_t {
    STAGE_ALL_MIX = 0,   // Shuffle all 200 regular + Boss every 6 stages!
    STAGE_FOREST,        //  1: Forest & Fairytale (24)
    STAGE_COTTAGE,       //  2: Grandma's Cottage (10)
    STAGE_CAMP,          //  3: Woodcutter & Sports (10)
    STAGE_WITCH,         //  4: Witch's Cauldron (10)
    STAGE_HUNTER,        //  5: Hunter & Summit (10)
    STAGE_CARNIVAL,      //  6: Carnival & Rooftops (10)
    STAGE_RETRO,         //  7: 9-Bit Retro Vol.1 (9)
    STAGE_ABSURD,        //  8: Absurd Mix Vol.1 (9)
    STAGE_BAKERY,        //  9: Sweet Bakery (12)
    STAGE_WOODS2,        // 10: Deep Lantern Woods (12)
    STAGE_SPORTS,        // 11: Fairytale Olympics (12)
    STAGE_SPOOKY,        // 12: Haunted Midnight (12)
    STAGE_MUSIC,         // 13: Bard's Rhythm (12)
    STAGE_BRAIN,         // 14: Brain & Puzzles (12)
    STAGE_SEA,           // 15: Sky, Sea & Voyage (12)
    STAGE_RETRO2,        // 16: 9-Bit Retro Vol.2 (12)
    STAGE_ABSURD2,       // 17: Absurd Mix Vol.2 (12)
    STAGE_BOSS_RUSH,     // 18: All 13 Bosses Back-to-Back!
    STAGE_THEME_COUNT
};

enum MicrogameId : uint16_t {
    // ===== PACKS 1-3: FOREST & FAIRYTALE (0..23 -> 24) =====
    MG_JUMP = 0,
    MG_SLASH,
    MG_HIDE,
    MG_CHOP,
    MG_IMPOSTOR,
    MG_MASH,
    MG_WISP,
    MG_FLAPPY,
    MG_SPORES,
    MG_BEAR,
    MG_STAG_LEAP,
    MG_HUNTER_DODGE,
    MG_GHOST_LANTERN,
    MG_CAKE_STACK,
    MG_RAVEN_STEAL,
    MG_CAT_BALANCE,
    MG_PIP_FIND,
    MG_WISP_LANTERN,
    MG_BRIDGE_DASH,
    MG_STRANGER_DOOR,
    MG_WOLF_TUG,
    MG_STAR_WISH,
    MG_BELL_RING,
    MG_BASKET_TOSS,

    // ===== PACK 4: GRANDMA'S COTTAGE (24..33 -> 10) =====
    MG_C_PANCAKE_FLIP = 24,
    MG_C_TOAST_CATCH,
    MG_C_TEA_POUR,
    MG_C_CANDLE_BLOW,
    MG_C_PLATE_SPIN,
    MG_C_FLY_SWAT,
    MG_C_BREAD_SLICE,
    MG_C_KETTLE_STOP,
    MG_C_COOKIE_DUNK,
    MG_C_CHIMNEY_PUFF,

    // ===== PACK 5: WOODCUTTER & SPORTS (34..43 -> 10) =====
    MG_K_NAIL_HAMMER = 34,
    MG_K_LOG_SAW,
    MG_K_AXE_THROW,
    MG_K_ANVIL_FORGE,
    MG_K_BOWL_STRIKE,
    MG_K_GOLF_PUTT,
    MG_K_JUMP_ROPE,
    MG_K_ARM_WRESTLE,
    MG_K_MARSHMALLOW,
    MG_K_HIGH_STRIKER,

    // ===== PACK 6: WITCH'S CAULDRON (44..53 -> 10) =====
    MG_M_POTION_DROP = 44,
    MG_M_BROOM_RIDE,
    MG_M_TOAD_KISS,
    MG_M_SPIDER_SNIP,
    MG_M_GARLIC_CHOP,
    MG_M_BOOK_CATCH,
    MG_M_MOON_ECLIPSE,
    MG_M_RUNE_STOP,
    MG_M_MIRROR_SMASH,
    MG_M_CAULDRON_BOIL,

    // ===== PACK 7: HUNTER & SUMMIT (54..63 -> 10) =====
    MG_H_APPLE_SHOT = 54,
    MG_H_TRAP_DISARM,
    MG_H_FISHING_BOB,
    MG_H_ICE_BRAKE,
    MG_H_AVALANCHE,
    MG_H_SPEAR_FISH,
    MG_H_SLINGSHOT,
    MG_H_SNARE_CUT,
    MG_H_ROCK_CLIMB,
    MG_H_RAIN_CATCH,

    // ===== PACK 8: CARNIVAL & ROOFTOPS (64..73 -> 10) =====
    MG_P_BALLOON_PUMP = 64,
    MG_P_ROULETTE_WIN,
    MG_P_RING_TOSS,
    MG_P_DUCK_HOOK,
    MG_P_CANNON_LAUNCH,
    MG_P_ODD_MUSHROOM,
    MG_P_COUNT_CROWS,
    MG_P_CHIMNEY_HOP,
    MG_P_LASER_POUNCE,
    MG_P_LUTE_STRUM,

    // ===== PACK 9: 9-BIT RETRO VOL.1 (74..82 -> 9) =====
    MG_T_BARREL_JUMP = 74,
    MG_T_SPACE_ZAP,
    MG_T_PONG_SAVE,
    MG_T_FROG_CROSS,
    MG_T_BRICK_BOUNCE,
    MG_T_LUNAR_LAND,
    MG_T_DUCK_BLASTER,
    MG_T_PAC_CHOMP,
    MG_T_FLAGPOLE_GRAB,

    // ===== PACK 10: ABSURD MIX VOL.1 (83..91 -> 9) =====
    MG_A_NOSE_PICK = 83,
    MG_A_TOOTH_PULL,
    MG_A_STOP_SNEEZE,
    MG_A_SHAVE_WOLF,
    MG_A_MOSQUITO_SLAP,
    MG_A_THREAD_NEEDLE,
    MG_A_KEY_UNLOCK,
    MG_A_DONT_PRESS,
    MG_A_RADISH_YANK,

    // ===== PACK 11: SWEET BAKERY & PANTRY (92..103 -> 12) =====
    MG_B_EGG_CRACK = 92,
    MG_B_DOUGH_KNEAD,
    MG_B_BERRY_SORT,
    MG_B_WHISK_CREAM,
    MG_B_PIE_CRIMP,
    MG_B_MILK_CATCH,
    MG_B_OVEN_PULL,
    MG_B_HONEY_DRIP,
    MG_B_CHERRY_TOP,
    MG_B_FLOUR_SIFT,
    MG_B_BUTTER_SLIDE,
    MG_B_MOUSE_CHEESE,

    // ===== PACK 12: DEEP LANTERN WOODS (104..115 -> 12) =====
    MG_D_ACORN_CATCH = 104,
    MG_D_VINE_SWING,
    MG_D_FROG_LILY,
    MG_D_FIREFLY_JAR,
    MG_D_BEE_SWARM,
    MG_D_LOG_ROLL,
    MG_D_OWL_BLINK,
    MG_D_CAPE_GLIDE,
    MG_D_BUSH_SHAKE,
    MG_D_WOLF_HOWL,
    MG_D_SQUIRREL_RACE,
    MG_D_MOSS_SLIDE,

    // ===== PACK 13: FAIRYTALE OLYMPICS (116..127 -> 12) =====
    MG_O_HURDLE_DASH = 116,
    MG_O_WEIGHT_LIFT,
    MG_O_DART_BULL,
    MG_O_BASKET_DUNK,
    MG_O_SOCCER_KICK,
    MG_O_BASEBALL_HIT,
    MG_O_HIGH_JUMP,
    MG_O_BOXING_DODGE,
    MG_O_CURLING_ICE,
    MG_O_HAMMER_SPIN,
    MG_O_ARCHERY_WIND,
    MG_O_PHOTO_FINISH,

    // ===== PACK 14: HAUNTED MIDNIGHT (128..139 -> 12) =====
    MG_G_BAT_SWARM = 128,
    MG_G_COFFIN_SHUT,
    MG_G_GHOST_PEEK,
    MG_G_CANDLE_TRAIL,
    MG_G_ZOMBIE_HAND,
    MG_G_PUMPKIN_CARVE,
    MG_G_WITCH_HAT,
    MG_G_WEB_WALK,
    MG_G_SKULL_STACK,
    MG_G_POTION_COLOR,
    MG_G_LIGHTNING_ROD,
    MG_G_VAMPIRE_CURTAIN,

    // ===== PACK 15: BARD'S RHYTHM & SOUND (140..151 -> 12) =====
    MG_U_DRUM_MARCH = 140,
    MG_U_FLUTE_HOLD,
    MG_U_HARP_PLUCK,
    MG_U_FROG_CHOIR,
    MG_U_WOODPECKER,
    MG_U_CYMBAL_CRASH,
    MG_U_CAT_MEOW,
    MG_U_WOLF_WHISTLE,
    MG_U_CLAP_CAMP,
    MG_U_BELL_TOWER,
    MG_U_RECORD_STOP,
    MG_U_ECHO_CAVE,

    // ===== PACK 16: BRAIN & PUZZLES (152..163 -> 12) =====
    MG_Q_BIGGER_NUM = 152,
    MG_Q_COLOR_MATCH,
    MG_Q_SAFE_CRACK,
    MG_Q_MATH_SIGN,
    MG_Q_SPOT_WOLF,
    MG_Q_ARROW_SYNC,
    MG_Q_BRIDGE_GAP,
    MG_Q_MEMORY_FLASH,
    MG_Q_SHADOW_MATCH,
    MG_Q_CLOCK_STRIKE,
    MG_Q_PAIR_CARD,
    MG_Q_STOP_AT_ZERO,

    // ===== PACK 17: SKY, SEA & VOYAGE (164..175 -> 12) =====
    MG_V_ROW_BOAT = 164,
    MG_V_ANCHOR_DROP,
    MG_V_WAVE_SURF,
    MG_V_WHALE_SPOUT,
    MG_V_CLOUD_HOP,
    MG_V_KITE_FLY,
    MG_V_BALLOON_RISE,
    MG_V_CRAB_PINCH,
    MG_V_BOTTLE_CATCH,
    MG_V_LIGHTHOUSE,
    MG_V_WATERFALL,
    MG_V_RAINBOW_LEAP,

    // ===== PACK 18: 9-BIT RETRO VOL.2 (176..187 -> 12) =====
    MG_E_TETRIS_SLOT = 176,
    MG_E_ASTEROID_ZAP,
    MG_E_SNAKE_APPLE,
    MG_E_MISSILE_SAVE,
    MG_E_MOTO_WHEELIE,
    MG_E_DIG_TUNNEL,
    MG_E_PUNCH_OUT,
    MG_E_GALAGA_SWOOP,
    MG_E_ELEVATOR_STOP,
    MG_E_COIN_BLOCK,
    MG_E_LASER_GATE,
    MG_E_BONUS_CHEST,

    // ===== PACK 19: ABSURD MIX VOL.2 (188..199 -> 12) =====
    MG_Z_CORK_POP = 188,
    MG_Z_RADIO_TUNE,
    MG_Z_ZIP_HOOD,
    MG_Z_SOUP_COOL,
    MG_Z_HAIR_PLUCK,
    MG_Z_BURP_HOLD,
    MG_Z_WAKE_GRANDMA,
    MG_Z_TOAST_BUTTER,
    MG_Z_STAMP_SEAL,
    MG_Z_PENCIL_SHARP,
    MG_Z_SHOELACE_TIE,
    MG_Z_WAIT_SMILE,

    MG_REGULAR_COUNT = 200, // 200 UNIQUE REGULAR MICROGAMES!!

    // ===== 13 EPIC MULTI-PHASE BOSS BATTLES (200..212) =====
    MG_BOSS_WOLF = 200,      // Boss 01: Big Bad Wolf Boss (3-Hit Parry!)
    MG_BOSS_WIDOW,           // Boss 02: Bell Widow (3-Hit Orb Reflect!)
    MG_BOSS_TOLLKEEPER,      // Boss 03: The Tollkeeper (Jump Waves -> Smash!)
    MG_BOSS_HART,            // Boss 04: 96x96 Briar Hart (Jump -> Antler Clash Mash!)
    MG_BOSS_WITCH_BREW,      // Boss 05: Mega Forest Witch (Duck Hex -> Tip Cauldron!)
    MG_BOSS_HUNTER_DUEL,     // Boss 06: Rogue Hunter Showdown (3-Round Quick-Draw!)
    MG_BOSS_RETRO_MECHA,     // Boss 07: 8-Bit Mecha Wolf (Retro Space Shooter Boss!)
    MG_BOSS_FINAL_WOLF,      // Boss 08: Blood-Moon Alpha (Parry + Clash + Slash!)
    MG_BOSS_BEAR_KING,       // Boss 09: Cave Bear King (Red-Light Sprint + Honey Bonk!)
    MG_BOSS_TREE_TITAN,      // Boss 10: Ancient Tree Titan (3 Timber Cleaves!)
    MG_BOSS_GHOST_KING,      // Boss 11: Phantom Graveyard King (Lantern Banish Blitz!)
    MG_BOSS_CAT_CHASE,       // Boss 12: Moonlit Rooftop Sprint (4 Chimneys + Bell Grab!)
    MG_BOSS_MEGA_MIX,        // Boss 13: WarioWare 4-Phase Grand Finale Gauntlet!

    MG_TOTAL_COUNT = 213     // EXACTLY 213 MICROGAMES (WarioWare, Inc. Mega Microgame$!)
};

inline const char* stageThemeName(StageTheme t) {
    switch (t) {
        case STAGE_ALL_MIX:   return "ALL 213 MIX";
        case STAGE_FOREST:    return "1: FOREST (24)";
        case STAGE_COTTAGE:   return "2: COTTAGE (10)";
        case STAGE_CAMP:      return "3: WOODCUTTER(10)";
        case STAGE_WITCH:     return "4: WITCH LAB(10)";
        case STAGE_HUNTER:    return "5: SUMMIT (10)";
        case STAGE_CARNIVAL:  return "6: CARNIVAL (10)";
        case STAGE_RETRO:     return "7: 9-BIT V1 (9)";
        case STAGE_ABSURD:    return "8: ABSURD V1 (9)";
        case STAGE_BAKERY:    return "9: BAKERY (12)";
        case STAGE_WOODS2:    return "10: DEEP WOOD(12)";
        case STAGE_SPORTS:    return "11: OLYMPICS (12)";
        case STAGE_SPOOKY:    return "12: HAUNTED (12)";
        case STAGE_MUSIC:     return "13: RHYTHM (12)";
        case STAGE_BRAIN:     return "14: PUZZLES (12)";
        case STAGE_SEA:       return "15: VOYAGE (12)";
        case STAGE_RETRO2:    return "16: 9-BIT V2 (12)";
        case STAGE_ABSURD2:   return "17: ABSURD V2(12)";
        case STAGE_BOSS_RUSH: return "18: 13 BOSS RUSH!";
        default:              return "ALL 213 MIX";
    }
}
