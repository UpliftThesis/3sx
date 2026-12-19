/**
 * @file effj4.c
 * TODO: identify what this effect does
 */

#include "sf33rd/Source/Game/effect/effj4.h"
#include "common.h"
#include "sf33rd/Source/Game/effect/effect.h"
#include "sf33rd/Source/Game/engine/plcnt.h"
#include "sf33rd/Source/Game/engine/slowf.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/rendering/aboutspr.h"
#include "sf33rd/Source/Game/stage/bg_data.h"

static void effect_J4_move_apply_shadow(WORK_Other* ewk, s8 shadow_on);
static s32 effect_J4_move_timer_expired(WORK_Other* ewk);
static void effect_J4_move_init(WORK_Other* ewk);
static s32 effect_J4_move_case1(WORK_Other* ewk, s8 shadow_on);

void effect_J4_move(WORK_Other* ewk) {
    switch (ewk->wu.routine_no[0]) {
    case 0:
        effect_J4_move_init(ewk);
        break;

    case 1:
        if (effect_J4_move_case1(ewk, 0)) {
            sort_push_requestA(&ewk->wu);
        }
        break;

    case 2:
        ewk->wu.disp_flag = 0;
        ewk->wu.routine_no[0]++;
        break;

    default:
        push_effect_work(&ewk->wu);
        break;
    }
}

static void effect_J4_move_apply_shadow(WORK_Other* ewk, s8 shadow_on) {
    if (ewk->wu.type) {
        SA_shadow_on = shadow_on;
    }
}

static s32 effect_J4_move_timer_expired(WORK_Other* ewk) {
    if (ewk->wu.dir_timer == 0x7FFF) {
        return 0;
    }
    if (Game_pause) {
        return 0;
    }
    if (EXE_flag) {
        return 0;
    }
    return --ewk->wu.dir_timer <= 0;
}

static void effect_J4_move_init(WORK_Other* ewk) {
    ewk->wu.routine_no[0]++;
    ewk->wu.disp_flag = 1;
    ewk->wu.blink_timing = 0;
    ewk->wu.rl_flag = 0;
    effect_J4_move_apply_shadow(ewk, 1);

    if (ewk->wu.dir_timer == 0xFF) {
        ewk->wu.dir_timer = 0x7FFF;
        ewk->wu.my_clear_level = 160;
    }

    ewk->wu.my_priority = ewk->wu.position_z = 71;
    ewk->wu.shell_ix[0] = 0;
    ewk->wu.shell_ix[1] = 384;
    ewk->wu.shell_ix[2] = -base_y_pos;
    ewk->wu.shell_ix[3] = 224;
    ewk->wu.position_x = 0;
    ewk->wu.position_y = 0;
}

static s32 effect_J4_move_case1(WORK_Other* ewk, s8 shadow_on) {
    if (ewk->wu.dead_f == 1 || Suicide[0] != 0) {
        ewk->wu.routine_no[0]++;
        effect_J4_move_apply_shadow(ewk, 0);
        return 1;
    }
    if (Game_pause == 129 && !pcon_dp_flag) {
        return 0;
    }
    if (effect_J4_move_timer_expired(ewk)) {
        ewk->wu.routine_no[0]++;
        effect_J4_move_apply_shadow(ewk, shadow_on);
    }
    return 1;
}

s32 effect_J4_init(u8 data2) {
    WORK_Other* ewk;
    s16 ix;

    if ((ix = pull_effect_work(5)) == -1) {
        return -1;
    }

    ewk = (WORK_Other*)frw[ix];
    ewk->wu.be_flag = 1;
    ewk->wu.id = 194;
    ewk->wu.dir_timer = data2;
    ewk->wu.work_id = 16;
    ewk->wu.my_family = 8;

    if (data2 != 0xFF) {
        ewk->wu.type = 1;
    }

    ewk->wu.my_col_code = 1;
    ewk->wu.my_clear_level = 144;
    return 0;
}

s32 setup_sa_shadow(u8 /* unused */, u8 data) {
    if (test_flag) {
        return -1;
    }

    return effect_J4_init(data);
}
