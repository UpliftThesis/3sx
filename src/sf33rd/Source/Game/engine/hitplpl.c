/**
 * @file hitplpl.c
 * Hit Player vs Player
 */

#include "sf33rd/Source/Game/engine/hitplpl.h"
#include "common.h"
#include "sf33rd/Source/Game/engine/hitcheck.h"
#include "sf33rd/Source/Game/engine/pls02.h"
#include "sf33rd/Source/Game/io/pulpul.h"

typedef enum {
    DEC_CONTINUE,
    DEC_TWO,
    DEC_BREAK
} decision_t;

static bool should_continue_player_at_vs_player_dm(s16 ix2, s16 ix) {
    if (ix != hs[ix2].my_hit) {
        return false;
    }
    if (!(hs[ix2].flag.results & 1)) {
        return false;
    }
    return ix == hs[ix2].dm_me;
}

static decision_t decision_player_at_vs_player_dm(PLW* as, PLW* ds) {
    if (as->wu.att.dipsw & 0x40) {
        if (!(ds->wu.att.dipsw & 0x40)) {
            return DEC_TWO;
        }
        return DEC_BREAK;
    }

    if (as->wu.att.dipsw & 0x20) {
        if (!(ds->wu.att.dipsw & 0x40)) {
            if (ds->wu.att.dipsw & 0x20) {
                return DEC_BREAK;
            }
            if (ds->wu.kind_of_waza & 4) {
                return DEC_BREAK;
            }
            return DEC_TWO;
        }
    } else if (as->wu.kind_of_waza & 4) {
        if (!(ds->wu.att.dipsw & 0x40)) {
            if (ds->wu.att.dipsw & 0x20) {
                return DEC_BREAK;
            }
            if (ds->wu.kind_of_waza & 4) {
                return DEC_BREAK;
            }
            return DEC_TWO;
        }
    } else if (as->wu.kind_of_waza & 2) {
        if (!(ds->wu.att.dipsw & 0x60) && !(ds->wu.kind_of_waza & 4)) {
            if (ds->wu.kind_of_waza & 2) {
                return DEC_BREAK;
            }
            return DEC_TWO;
        }
    } else if (!(as->wu.kind_of_waza & 6) && !(ds->wu.att.dipsw & 0x60) && !(ds->wu.kind_of_waza & 4)) {
        if (!(ds->wu.kind_of_waza & 2)) {
            return DEC_BREAK;
        }
    }

    return DEC_CONTINUE;
}

void player_at_vs_player_dm(s16 ix2, s16 ix) {
    PLW* as = (PLW*)q_hit_push[ix2];
    PLW* ds = (PLW*)q_hit_push[ix];
    s8 gddir;

    while (1) {
        if (!should_continue_player_at_vs_player_dm(ix2, ix)) {
            break;
        }

        {
            decision_t dec = decision_player_at_vs_player_dm(as, ds);
            if (dec == DEC_TWO) {
                goto two;
            }
            if (dec != DEC_CONTINUE) {
                break;
            }
            hs[ix2].flag.results &= 0x1101;
            hs[ix].flag.results &= 0x1110;
            return;
        }

    two:
        hs[ix2].flag.results &= 0x1110;
        hs[ix].flag.results &= 0x1101;
        break;
    }

    pp_pulpara_hit(&as->wu);
    ds->dm_point = hs[ix].dm_body;
    gddir = get_guard_direction(&as->wu, &ds->wu);
    setup_saishin_lvdir(ds, gddir);
    setup_dm_rl(&as->wu, &ds->wu);
    cal_hit_mark_pos(&as->wu, &ds->wu, ix2, ix);
    set_damage_and_piyo(as, ds);
    plef_at_vs_player_damage_union(as, ds, gddir);
}
