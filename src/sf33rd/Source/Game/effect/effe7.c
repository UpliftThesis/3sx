/**
 * @file effe7.c
 * TODO: identify what this effect does
 */

#include "sf33rd/Source/Game/effect/effe7.h"
#include "common.h"
#include "sf33rd/Source/Game/effect/effe5.h"
#include "sf33rd/Source/Game/effect/effect.h"
#include "sf33rd/Source/Game/engine/plcnt.h"
#include "sf33rd/Source/Game/engine/slowf.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/rendering/aboutspr.h"

static bool check_dead_and_exit(WORK_Other* ewk, PLW* mwk);
static void update_game_logic(WORK_Other* ewk, PLW* mwk);
void effe7_get_zanzou_data(WORK_Other* ewk);
static void init_effect_work(WORK_Other* ewk, WORK_Other* ek);

void effect_E7_move(WORK_Other* ewk) {
    PLW* mwk = (PLW*)ewk->my_master;

    switch (ewk->wu.routine_no[0]) {
    case 0:
        ewk->wu.routine_no[0]++;
        ewk->wu.cg_att_ix = 0;
        ewk->wu.cg_hit_ix = 0;
        effe7_get_zanzou_data(ewk);
        /* fallthrough */

    case 1:
        if (check_dead_and_exit(ewk, mwk)) {
            break;
        }
        update_game_logic(ewk, mwk);
        if (mwk->wu.disp_flag != 0 && mwk->sa_stop_flag == 0) {
            sort_push_request(&ewk->wu);
        }
        break;

    case 2:
        ewk->wu.routine_no[0] = 3;
        break;

    default:
        push_effect_work(&ewk->wu);
        break;
    }
}

static bool check_dead_and_exit(WORK_Other* ewk, PLW* mwk) {
    if (ewk->wu.dead_f == 1) {
        ewk->wu.disp_flag = 0;
        ewk->wu.routine_no[0]++;
        return true;
    }
    return false;
}

static bool should_exit_early(WORK_Other* ewk) {
    if (EXE_flag != 0) {
        return false;
    }
    if (Game_pause != 0) {
        return false;
    }
    if (--ewk->wu.dir_timer <= 0) {
        ewk->wu.disp_flag = 0;
        ewk->wu.routine_no[0]++;
        return true;
    }
    return false;
}

static u16 calc_extra_col(WORK_Other* ewk, PLW* mwk, s16 pricol) {
    if (ewk->wu.olc_work_ix[2] && mwk->metamorphose) {
        return after_image_color[ewk->wu.old_rno[4] + pricol][(ewk->master_id + 1) & 1];
    }
    return after_image_color[ewk->wu.old_rno[4] + pricol][ewk->master_id];
}

static void update_game_logic(WORK_Other* ewk, PLW* mwk) {
    s16 pricol;

    if (Game_pause != 0x81) {
        if (ewk->wu.old_rno[5]) {
            ewk->wu.position_x = mwk->wu.position_x;
            ewk->wu.position_y = mwk->wu.position_y;
        }

        ewk->wu.position_z = mwk->wu.position_z;

        if (ewk->wu.old_rno[3] == 0) {
            ewk->wu.cg_number = mwk->wu.cg_number;
            ewk->wu.rl_flag = mwk->wu.rl_flag;
            ewk->wu.cg_flip = mwk->wu.cg_flip;
        }

        if (should_exit_early(ewk)) {
            return;
        }

        pricol = ewk->wu.dmcal_d - (ewk->wu.dir_timer + ewk->wu.dmcal_m - 1) / ewk->wu.dmcal_m;
        ewk->wu.old_rno[6] = pricol;

        if (ewk->wu.old_rno[0]) {
            ewk->wu.position_z -= pricol;
        } else {
            ewk->wu.position_z += pricol;
        }

        if (ewk->wu.old_rno[4]) {
            ewk->wu.extra_col = calc_extra_col(ewk, mwk, pricol);
        } else {
            ewk->wu.extra_col = mwk->wu.current_colcd;
        }

        if (ewk->wu.old_rno[1]) {
            get_attdata_of_illusion(ewk);
        }

        ewk->wu.my_bright_level = (ewk->wu.old_rno[6] * 3) + 1;
    }
}

void effe7_get_zanzou_data(WORK_Other* ewk) {
    ewk->wu.position_x = zanzou_table[ewk->master_id]->pos_x;
    ewk->wu.position_y = zanzou_table[ewk->master_id]->pos_y;
    ewk->wu.position_z = zanzou_table[ewk->master_id]->pos_z;
    ewk->wu.cg_number = zanzou_table[ewk->master_id]->cg_num;
    ewk->wu.rl_flag = zanzou_table[ewk->master_id]->flip;
    ewk->wu.cg_flip = zanzou_table[ewk->master_id]->cg_flp;
}

static void init_effect_work(WORK_Other* ewk, WORK_Other* ek) {
    ewk->wu.be_flag = 1;
    ewk->wu.disp_flag = ek->wu.disp_flag;
    ewk->wu.id = 147;

    if (ek->wu.old_rno[1]) {
        ewk->wu.work_id = 8;
    } else {
        ewk->wu.work_id = 16;
    }
}

s32 effect_E7_init(WORK_Other* ek, PLW* mk) {
    WORK_Other* ewk;
    s16 ix;

    if ((ix = pull_effect_work(3)) == -1) {
        return -1;
    }

    ewk = (WORK_Other*)frw[ix];
    init_effect_work(ewk, ek);
    effect_e7_e8_init_union(ewk, ek, mk);
    return 0;
}
