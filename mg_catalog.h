#pragma once
#include <stdint.h>

// =========================================================================
//  REDWARE! 100 MICROGAME MEGA-COLLECTION
//  92 Unique Hand-Crafted Regular Microgames + 8 Multi-Phase Boss Battles
//  = 100 TOTAL MICROGAMES!
// =========================================================================

enum StageTheme : uint8_t {
    STAGE_ALL_MIX = 0,   // Shuffle all 92 regular + Boss every 6 stages!
    STAGE_FOREST,        // 1: Original 24 Forest & Fairytale Pack
    STAGE_COTTAGE,       // 2: Grandma's Cottage & Kitchen (10)
    STAGE_CAMP,          // 3: Woodcutter Tools & Sports (10)
    STAGE_WITCH,         // 4: Witch's Cauldron & Magic (10)
    STAGE_HUNTER,        // 5: Hunter, River & Summit (10)
    STAGE_CARNIVAL,      // 6: Pip's Carnival & Rooftops (10)
    STAGE_RETRO,         // 7: 9-Bit Retro Arcade Homages (9)
    STAGE_ABSURD,        // 8: WarioWare Absurd Close-Up Gags (9)
    STAGE_BOSS_RUSH,     // 9: All 8 Epic Bosses Back-to-Back!
    STAGE_THEME_COUNT
};

enum MicrogameId : uint16_t {
    // ===== PACKS 1-3: FOREST & FAIRYTALE (0..23 -> 24 microgames) =====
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

    // ===== PACK 4: GRANDMA'S COTTAGE (24..33 -> 10 microgames) =====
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

    // ===== PACK 5: WOODCUTTER & SPORTS (34..43 -> 10 microgames) =====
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

    // ===== PACK 6: WITCH'S CAULDRON (44..53 -> 10 microgames) =====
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

    // ===== PACK 7: HUNTER & SUMMIT (54..63 -> 10 microgames) =====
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

    // ===== PACK 8: CARNIVAL & ROOFTOPS (64..73 -> 10 microgames) =====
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

    // ===== PACK 9: 9-BIT RETRO FAIRYTALE (74..82 -> 9 microgames) =====
    MG_T_BARREL_JUMP = 74,
    MG_T_SPACE_ZAP,
    MG_T_PONG_SAVE,
    MG_T_FROG_CROSS,
    MG_T_BRICK_BOUNCE,
    MG_T_LUNAR_LAND,
    MG_T_DUCK_BLASTER,
    MG_T_PAC_CHOMP,
    MG_T_FLAGPOLE_GRAB,

    // ===== PACK 10: WARIOWARE ABSURD MIX (83..91 -> 9 microgames) =====
    MG_A_NOSE_PICK = 83,
    MG_A_TOOTH_PULL,
    MG_A_STOP_SNEEZE,
    MG_A_SHAVE_WOLF,
    MG_A_MOSQUITO_SLAP,
    MG_A_THREAD_NEEDLE,
    MG_A_KEY_UNLOCK,
    MG_A_DONT_PRESS,
    MG_A_RADISH_YANK,

    MG_REGULAR_COUNT = 92, // 92 UNIQUE REGULAR MICROGAMES!

    // ===== 8 EPIC MULTI-PHASE BOSS BATTLES (92..99) =====
    MG_BOSS_WOLF = 92,       // Boss 1: Big Bad Wolf Boss (3-Hit Parry!)
    MG_BOSS_WIDOW,           // Boss 2: Bell Widow (3-Hit Orb Reflect!)
    MG_BOSS_TOLLKEEPER,      // Boss 3: The Tollkeeper (Jump Waves -> Smash!)
    MG_BOSS_HART,            // Boss 4: 96x96 Briar Hart (Jump -> Antler Clash Mash!)
    MG_BOSS_WITCH_BREW,      // Boss 5: Mega Forest Witch (Dodge Hexes -> Knock Cauldron!)
    MG_BOSS_HUNTER_DUEL,     // Boss 6: Rogue Hunter Showdown (3-Round Quick-Draw Duel!)
    MG_BOSS_RETRO_MECHA,     // Boss 7: 8-Bit Mecha Wolf (Classic Space Shooter Boss!)
    MG_BOSS_FINAL_WOLF,      // Boss 8: Final Blood-Moon Alpha (Parry + Clash + Slash Finale!)

    MG_TOTAL_COUNT = 100     // 100 MICROGAMES EXACTLY!!
};

inline const char* stageThemeName(StageTheme t) {
    switch (t) {
        case STAGE_ALL_MIX:   return "ALL 100 MIX";
        case STAGE_FOREST:    return "1: FOREST (24)";
        case STAGE_COTTAGE:   return "2: COTTAGE (10)";
        case STAGE_CAMP:      return "3: WOODCUTTER(10)";
        case STAGE_WITCH:     return "4: WITCH LAB (10)";
        case STAGE_HUNTER:    return "5: SUMMIT (10)";
        case STAGE_CARNIVAL:  return "6: CARNIVAL (10)";
        case STAGE_RETRO:     return "7: 9-BIT RETRO(9)";
        case STAGE_ABSURD:    return "8: ABSURD MIX (9)";
        case STAGE_BOSS_RUSH: return "9: 8 BOSS RUSH!";
        default:              return "ALL 100 MIX";
    }
}
