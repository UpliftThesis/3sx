/**
 * @file eff68.c
 * TODO: identify what this effect does
 */

#include "sf33rd/Source/Game/effect/eff68.h"
#include "bin2obj/char_table.h"
#include "common.h"
#include "sf33rd/Source/Game/effect/effect.h"
#include "sf33rd/Source/Game/engine/caldir.h"
#include "sf33rd/Source/Game/engine/charset.h"
#include "sf33rd/Source/Game/engine/slowf.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/rendering/aboutspr.h"
#include "sf33rd/Source/Game/rendering/texcash.h"
#include "sf33rd/Source/Game/stage/bg_sub.h"
#include "sf33rd/Source/Game/stage/ta_sub.h"

static void effect_68_case_0(WORK_Other* ewk) {
    ewk->wu.routine_no[0]++;
    ewk->wu.disp_flag = 1;
    set_char_move_init(&ewk->wu, 0, ewk->wu.char_index);
    disp_pos_trans_entry(ewk);
}

static bool effect_68_timer_check(WORK_Other* ewk, s16 reload)
{
    ewk->wu.routine_no[4]--;

    if (ewk->wu.routine_no[4] < 1) {
        ewk->wu.routine_no[4] = reload;
        return true;
    }
    return false;
}

static void effect_68_case_1_body(WORK_Other* ewk) {
    ewk->wu.routine_no[0]++;
    cal_all_speed_data(&ewk->wu, ewk->wu.routine_no[4], ewk->wu.old_rno[2],
                       ewk->wu.old_rno[3], 1, 1);
    ewk->wu.char_index = ewk->wu.routine_no[6];
    set_char_move_init(&ewk->wu, 0, ewk->wu.char_index);
}

static void effect_68_case_2_body(WORK_Other* ewk) {
    ewk->wu.routine_no[0]++;
    cal_delta_speed(&ewk->wu, ewk->wu.routine_no[4], ewk->wu.old_rno[4],
                    ewk->wu.old_rno[5], 2, 2);
    ewk->wu.char_index = ewk->wu.routine_no[6];
    set_char_move_init(&ewk->wu, 0, ewk->wu.char_index);
}

static void effect_68_case_3_body(WORK_Other* ewk) {
    ewk->wu.routine_no[0]++;
    cal_all_speed_data(&ewk->wu, ewk->wu.routine_no[4], ewk->wu.old_rno[6],
                       ewk->wu.old_rno[7], 1, 1);
}

static void effect_68_case_4_body(WORK_Other* ewk) {
    ewk->wu.routine_no[0]++;
    cal_delta_speed(&ewk->wu, ewk->wu.routine_no[4], ewk->wu.old_rno[0],
                    ewk->wu.old_rno[1], 2, 2);
    ewk->wu.char_index = ewk->wu.routine_no[5];
    set_char_move_init(&ewk->wu, 0, ewk->wu.char_index);
}

static void effect_68_case_5_body(WORK_Other* ewk) {
    ewk->wu.routine_no[0] = 2;
    cal_all_speed_data(&ewk->wu, ewk->wu.routine_no[4], ewk->wu.old_rno[2],
                       ewk->wu.old_rno[3], 1, 1);
    ewk->wu.char_index = ewk->wu.routine_no[6];
    set_char_move_init(&ewk->wu, 0, ewk->wu.char_index);
}

static void effect_68_case_3_4_update(WORK_Other* ewk) {
    add_x_sub(&ewk->wu);
    add_y_sub(&ewk->wu);
    char_move(&ewk->wu);
}

static void effect_68_case_2_5_update(WORK_Other* ewk) {
    add_x_sub(&ewk->wu);
    add_y_sub(&ewk->wu);
}

static void effect_68_case_1(WORK_Other* ewk) {
    if (!EXE_flag && !Game_pause) {
        if (effect_68_timer_check(ewk, 50)) {
            effect_68_case_1_body(ewk);
        }
    }

    disp_pos_trans_entry(ewk);
}

static void effect_68_case_2(WORK_Other* ewk) {
    if (!EXE_flag && !Game_pause) {
        if (effect_68_timer_check(ewk, 50)) {
            effect_68_case_2_body(ewk);
        }

        effect_68_case_2_5_update(ewk);
    }

    disp_pos_trans_entry(ewk);
}

static void effect_68_case_3(WORK_Other* ewk) {
    if (!EXE_flag && !Game_pause) {
        if (effect_68_timer_check(ewk, 40)) {
            effect_68_case_3_body(ewk);
        }

        effect_68_case_3_4_update(ewk);
    }

    disp_pos_trans_entry(ewk);
}

static void effect_68_case_4(WORK_Other* ewk) {
    if (!EXE_flag && !Game_pause) {
        if (effect_68_timer_check(ewk, 60)) {
            effect_68_case_4_body(ewk);
        }

        effect_68_case_3_4_update(ewk);
    }

    disp_pos_trans_entry(ewk);
}

static void effect_68_case_5(WORK_Other* ewk) {
    if (!EXE_flag && !Game_pause) {
        if (effect_68_timer_check(ewk, 50)) {
            effect_68_case_5_body(ewk);
        }

        effect_68_case_2_5_update(ewk);
    }

    disp_pos_trans_entry(ewk);
}

void effect_68_move(WORK_Other* ewk) {
    switch (ewk->wu.routine_no[0]) {
    case 0:
        effect_68_case_0(ewk);
        break;
    case 1:
        effect_68_case_1(ewk);
        break;
    case 2:
        effect_68_case_2(ewk);
        break;
    case 3:
        effect_68_case_3(ewk);
        break;
    case 4:
        effect_68_case_4(ewk);
        break;
    case 5:
        effect_68_case_5(ewk);
        break;
    default:
        all_cgps_put_back(&ewk->wu);
        push_effect_work(&ewk->wu);
        break;
    }
}

const s16 eff68_data_tbl[52] = { 2, 432, 192, 504, 180, 576, 172, 522, 160, 8,  9,  73, 0,
                                 2, 592, 208, 664, 196, 736, 188, 682, 176, 8,  9,  73, 20,
                                 3, 736, 160, 808, 148, 880, 140, 826, 128, 10, 11, 83, 50,
                                 3, 624, 192, 696, 180, 768, 172, 714, 160, 10, 11, 83, 40 };

s32 effect_68_init() {
    WORK_Other* ewk;
    s16 ix;
    s16 i;
    const s16* data_ptr = eff68_data_tbl;

    for (i = 0; i < 3; i++) {
        if ((ix = pull_effect_work(4)) == -1) {
            return -1;
        }

        ewk = (WORK_Other*)frw[ix];
        ewk->wu.be_flag = 1;
        ewk->wu.id = 68;
        ewk->wu.work_id = 16;
        ewk->wu.cgromtype = 1;
        ewk->wu.rl_flag = 0;
        ewk->wu.dead_f = 1;
        ewk->wu.my_col_mode = 0x4200;
        ewk->wu.my_col_code = 8492;
        ewk->wu.my_mts = 7;
        ewk->wu.my_trans_mode = get_my_trans_mode(ewk->wu.my_mts);
        ewk->wu.my_family = *data_ptr++;
        ewk->wu.xyz[0].disp.pos = ewk->wu.old_rno[0] = *data_ptr++;
        ewk->wu.xyz[1].disp.pos = ewk->wu.old_rno[1] = *data_ptr++;
        ewk->wu.old_rno[2] = *data_ptr++;
        ewk->wu.old_rno[3] = *data_ptr++;
        ewk->wu.old_rno[4] = *data_ptr++;
        ewk->wu.old_rno[5] = *data_ptr++;
        ewk->wu.old_rno[6] = *data_ptr++;
        ewk->wu.old_rno[7] = *data_ptr++;
        ewk->wu.char_index = ewk->wu.routine_no[5] = *data_ptr++;
        ewk->wu.routine_no[6] = *data_ptr++;
        ewk->wu.my_priority = ewk->wu.position_z = *data_ptr++;
        ewk->wu.routine_no[4] = *data_ptr++;
        ewk->wu.sync_suzi = 0;
        ewk->wu.char_table[0] = _brz_char_table;
        suzi_offset_set(ewk);
    }

    return 0;
}
