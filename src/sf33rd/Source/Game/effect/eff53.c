/**
 * @file eff53.c
 * TODO: identify what this effect does
 */

#include "sf33rd/Source/Game/effect/eff53.h"
#include "common.h"
#include "sf33rd/Source/Game/effect/eff54.h"
#include "sf33rd/Source/Game/effect/effect.h"
#include "sf33rd/Source/Game/engine/charset.h"
#include "sf33rd/Source/Game/engine/pls02.h"
#include "sf33rd/Source/Game/engine/slowf.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/rendering/aboutspr.h"
#include "sf33rd/Source/Game/stage/ta_sub.h"

const s16 eff53_vanish_time[8] = { 480, 600, 900, 1440, 480, 1080, 1500, 600 };

static s32 is_effect_53_allowed(void) {
    if (EXE_flag) {
        return 0;
    }
    if (Game_pause) {
        return 0;
    }
    if (!EXE_obroll) {
        return 0;
    }
    return 1;
}

static void effect_53_case_0(WORK_Other* ewk) {
    ewk->wu.old_rno[2]--;

    if (ewk->wu.old_rno[2] <= 0) {
        ewk->wu.routine_no[0]++;
        ewk->wu.old_rno[0] = 30;
        ewk->wu.old_rno[1] = 0;
        ewk->wu.disp_flag = 1;
    }
}

static bool effect_53_case_1(WORK_Other* ewk) {
    s16 work;
    ewk->wu.old_rno[0]--;
    if (ewk->wu.old_rno[0] > 0) {
        return true;
    }
    ewk->wu.disp_flag ^= 1;
    ewk->wu.old_rno[0] = 30;
    if (ewk->wu.disp_flag) {
        return true;
    }
    ewk->wu.old_rno[1]++;
    if (ewk->wu.old_rno[1] < 6) {
        return true;
    }
    ewk->wu.routine_no[0] = 0;
    work = random_16();
    work &= 7;
    ewk->wu.old_rno[2] = eff53_vanish_time[work];
    ewk->wu.disp_flag = 0;
    return false;
}

void effect_53_move(WORK_Other* ewk) {
    s16 work;

    if (obr_no_disp_check()) {
        return;
    }

    if (!is_effect_53_allowed()) {
        return;
    }

    switch (ewk->wu.routine_no[0]) {
    case 0:
        effect_53_case_0(ewk);
        break;

    case 1:
        if (effect_53_case_1(ewk)) {
            break;
        }
        break;

    default:
        all_cgps_put_back(&ewk->wu);
        push_effect_work(&ewk->wu);
        break;
    }
}

s32 effect_53_init() {
    WORK_Other* ewk;
    s16 ix;

    if ((ix = pull_effect_work(4)) == -1) {
        return -1;
    }

    ewk = (WORK_Other*)frw[ix];
    ewk->wu.be_flag = 1;
    ewk->wu.id = 53;
    ewk->wu.work_id = 16;
    ewk->wu.cgromtype = 1;
    ewk->wu.disp_flag = 0;
    ewk->wu.old_rno[2] = 0;
    effect_54_init(ewk);
    return 0;
}
