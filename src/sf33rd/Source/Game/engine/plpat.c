/**
 * @file plpat.c
 * Player Attack Controller
 */

#include "sf33rd/Source/Game/engine/plpat.h"
#include "arcade/arcade_balance.h"
#include "common.h"
#include "sf33rd/Source/Game/effect/effg6.h"
#include "sf33rd/Source/Game/engine/charset.h"
#include "sf33rd/Source/Game/engine/grade.h"
#include "sf33rd/Source/Game/engine/plcnt.h"
#include "sf33rd/Source/Game/engine/plpat00.h"
#include "sf33rd/Source/Game/engine/plpat01.h"
#include "sf33rd/Source/Game/engine/plpat02.h"
#include "sf33rd/Source/Game/engine/plpat03.h"
#include "sf33rd/Source/Game/engine/plpat04.h"
#include "sf33rd/Source/Game/engine/plpat05.h"
#include "sf33rd/Source/Game/engine/plpat06.h"
#include "sf33rd/Source/Game/engine/plpat07.h"
#include "sf33rd/Source/Game/engine/plpat08.h"
#include "sf33rd/Source/Game/engine/plpat09.h"
#include "sf33rd/Source/Game/engine/plpat10.h"
#include "sf33rd/Source/Game/engine/plpat11.h"
#include "sf33rd/Source/Game/engine/plpat12.h"
#include "sf33rd/Source/Game/engine/plpat13.h"
#include "sf33rd/Source/Game/engine/plpat14.h"
#include "sf33rd/Source/Game/engine/plpat16.h"
#include "sf33rd/Source/Game/engine/plpat17.h"
#include "sf33rd/Source/Game/engine/plpat18.h"
#include "sf33rd/Source/Game/engine/plpat19.h"
#include "sf33rd/Source/Game/engine/plpat20.h"
#include "sf33rd/Source/Game/engine/plpnm.h"
#include "sf33rd/Source/Game/engine/pls00.h"
#include "sf33rd/Source/Game/engine/pls01.h"
#include "sf33rd/Source/Game/engine/pls02.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/io/pulpul.h"

s16 ja_nmj_rno_change(WORK* wk);
void Attack_07000(PLW* wk);
void get_cancel_timer(PLW* wk);
void check_ja_nmj_dummy_RTNM(PLW* wk);
u8 get_cjdR(PLW*);

static void attack_0xxx_init_case0(PLW* wk, s16 data_ix) {
    wk->wu.routine_no[3]++;
    hoken_muriyari_chakuchi(wk);
    wk->wu.rl_flag = wk->wu.rl_waza;
    setup_lvdir_after_autodir(wk);
    get_cancel_timer(wk);
    set_char_move_init(&wk->wu, 4, wk->as->char_ix);
    if (data_ix >= 0) {
        setup_mvxy_data(&wk->wu, data_ix);
    }
}

void (*const plpat_lv_00[16])(PLW* wk);
void (*const plxx_extra_attack_table[])();

const u8* cjdr_karaburi_table[20];
const u8* cjdr_hits_table[20];
const u8* cjdr_blocking_table[20];
const u8* cjdr_defense_table[20];

static void setup_attack_init_state(PLW* wk) {
    if (wk->wu.routine_no[3] == 0) {
        wk->caution_flag = 1;
        wk->dm_vital_backup = 0;
        wk->dm_vital_use = 0;
        wk->total_att_hit_ok = 0;
        wk->hsjp_ok = 0;

        if (!ArcadeBalance_IsEnabled() && wk->wu.routine_no[2] < 16) {
            // Chain EX bookkeeping is port-only and absent from CPS3.
            clear_chainex_check(wk->wu.id);
        }
    } else {
        // Port-only controller feedback; it does not affect attack behavior.
        pp_pulpara_remake_at(wk);
    }
}

static void setup_attack_dispatch(PLW* wk) {
    if (wk->wu.routine_no[2] > 15) {
        plxx_extra_attack_table[wk->player_number](wk);
    } else {
        wk->sa->saeff_ok = 0;
        wk->sa->saeff_mp = 0;
        plpat_lv_00[wk->wu.routine_no[2]](wk);
    }
}

static void adjust_priority_offset(PLW* wk) {
    if (wk->wu.cg_prio) {
        if (wk->wu.cg_prio == 1) {
            wk->wu.next_z += 4;
        } else {
            wk->wu.next_z -= 4;
        }
    }
}

void Player_attack(PLW* wk) {
    wk->wu.next_z = wk->wu.my_priority;
    wk->running_f = 0;
    wk->py->flag = 0;
    wk->guard_flag = 3;
    wk->guard_chuu = 0;
    wk->tsukami_f = false;
    wk->tsukamare_f = false;
    wk->scr_pos_set_flag = 1;
    wk->dm_hos_flag = 0;
    wk->ukemi_success = 0;
    wk->zuru_timer = 0;
    wk->zuru_ix_counter = 0;
    wk->sa_stop_flag = 0;
    wk->ukemi_success = 0;
    wk->ukemi_ok_timer = 0;
    wk->uot_cd_ok_flag = 0;
    wk->hazusenai_flag = 0;
    wk->cat_break_reserve = 0;
    wk->wu.swallow_no_effect = 0; // Port-only visual suppression; CPS3 does not reset this effect flag here.
    check_em_tk_power_off(wk, (PLW*)wk->wu.target_adrs);

    setup_attack_init_state(wk);

    jumping_guard_type_check(wk);

    setup_attack_dispatch(wk);

    wk->wu.next_z = ((PLW*)wk->wu.target_adrs)->wu.my_priority - 3;

    adjust_priority_offset(wk);
}

void Attack_00000(PLW* wk) { // 🟢
    wk->scr_pos_set_flag = 0;

    switch (wk->wu.routine_no[3]) {
    case 0:
        attack_0xxx_init_case0(wk, -1);
        break;

    case 1:
        char_move(&wk->wu);

        if (wk->wu.cg_type == 20) {
            wk->wu.routine_no[2] = 4;
            wk->wu.cg_type = 0;
            wk->scr_pos_set_flag = 1;
        }

        break;
    }
}

void Attack_01000(PLW* wk) { // 🟢
    switch (wk->wu.routine_no[3]) {
    case 0:
        attack_0xxx_init_case0(wk, wk->as->data_ix);
        break;

    case 1:
        char_move(&wk->wu);

        if (wk->wu.cg_type == 1) {
            add_mvxy_speed(&wk->wu);
            wk->wu.routine_no[3] = 2;
            wk->wu.cg_type = 0;
            break;
        }

        break;

    case 2:
        jumping_union_process(&wk->wu, 3);
        break;

    case 3:
        char_move(&wk->wu);
        break;
    }
}

void Attack_02000(PLW* wk) { // 🟢
    switch (wk->wu.routine_no[3]) {
    case 0:
        attack_0xxx_init_case0(wk, wk->as->data_ix);
        break;

    case 1:
        char_move(&wk->wu);

        if (wk->wu.cg_type == 1) {
            add_mvxy_speed(&wk->wu);
            wk->wu.routine_no[3] = 2;
            wk->wu.cg_type = 0;
            break;
        }

        break;

    case 2:
        cal_mvxy_speed(&wk->wu);
        add_mvxy_speed(&wk->wu);
        /* fallthrough */

    case 3:
        char_move(&wk->wu);

        if (wk->wu.cg_type == 1) {
            reset_mvxy_data(&wk->wu);
            wk->wu.cg_type = 0;
        }

        break;
    }
}

static bool is_hoken_mode_condition(PLW* wk) {
    return (Bonus_Game_Flag == 20 && wk->bs2_on_car) || (wk->wu.xyz[1].disp.pos <= 0);
}

static bool attack_0xxx_case1_will_fallthrough_to_case2(PLW* wk) {
    if ((wk->wu.mvxy.a[1].sp > 0) && (wk->wu.xyz[1].disp.pos < 16)) {
        add_mvxy_speed(&wk->wu);
        cal_mvxy_speed(&wk->wu);
        return false;
    }
    wk->wu.routine_no[3]++;
    return true;
}

static void attack_0xxx_case2(PLW* wk) {
    jumping_union_process(&wk->wu, 3);

    if (wk->wu.routine_no[3] != 3) {
        check_ja_nmj_dummy_RTNM(wk);

        if (wk->wu.cg_type == 0x40) {
            if (!(wk->spmv_ng_flag & 0x100000) && ja_nmj_rno_change(&wk->wu)) {
                wk->wu.routine_no[1] = 0;
                wk->wu.routine_no[3] = 1;
            }

            wk->wu.cg_type = 0;
            return;
        }
    }
}

void Attack_03000(PLW* wk) { // 🟢
    switch (wk->wu.routine_no[3]) {
    case 0:
        wk->wu.routine_no[3]++;
        get_cancel_timer(wk);
        if (is_hoken_mode_condition(wk)) {
            hoken_muriyari_chakuchi(wk);
            wk->wu.rl_flag = wk->wu.rl_waza;
            setup_lvdir_after_autodir(wk);
            Normal_18000_init_unit(wk, wk->wu.pat_status);
        }

        set_char_move_init(&wk->wu, 4, wk->as->char_ix);
        break;

    case 1:
        if (!attack_0xxx_case1_will_fallthrough_to_case2(wk)) break;

    case 2:
        attack_0xxx_case2(wk);

        break;

    case 3:
        char_move(&wk->wu);
        break;
    }
}

static void rno_change_set_routine_2(WORK* wk, s16 value) {
    wk->routine_no[2] = value;
}

s16 ja_nmj_rno_change(WORK* wk) { // 🟢
    s16 rnum = 0;

    switch (wk->pat_status) {
    case 20:
        rno_change_set_routine_2(wk, 21);
        rnum = 1;
        break;

    case 14:
        rno_change_set_routine_2(wk, 18);
        rnum = 1;
        break;

    case 26:
        rno_change_set_routine_2(wk, 24);
        rnum = 1;
        break;

    case 22:
        rno_change_set_routine_2(wk, 22);
        rnum = 1;
        break;

    case 16:
        rno_change_set_routine_2(wk, 19);
        rnum = 1;
        break;

    case 28:
        rno_change_set_routine_2(wk, 25);
        rnum = 1;
        break;

    case 24:
        rno_change_set_routine_2(wk, 23);
        rnum = 1;
        break;

    case 18:
        rno_change_set_routine_2(wk, 20);
        rnum = 1;
        break;

    case 30:
        rno_change_set_routine_2(wk, 26);
        rnum = 1;
        break;
    }

    return rnum;
}

static s32 is_atix_or_caix_set(const PLW *wk) {
    return (wk->wu.cg_ja.atix != 0) || (wk->wu.cg_ja.caix != 0);
}

static s32 is_atix_caix_both_zero_and_no_hit(const PLW *wk) {
    return ((wk->wu.cg_ja.atix == 0) && (wk->wu.cg_ja.caix == 0)) || !wk->wu.att_hit_ok;
}

static void handle_ja_nmj_case1(PLW *wk) {
    if (is_atix_caix_both_zero_and_no_hit(wk)) {
        wk->ja_nmj_cnt = get_cjdR(wk);
        wk->ja_nmj_rno = 2;
    }
}

static void advance_rno_and_decide_next(PLW *wk) {
    if (!--wk->ja_nmj_cnt) {
        wk->ja_nmj_rno = 3;
    }
}

static void update_rno_for_case0(PLW *wk) {
    if (is_atix_or_caix_set(wk)) {
        wk->ja_nmj_rno = 1;
    }
}

static s32 can_reset_to_1_on_active_with_hit(const PLW *wk) {
    return ((wk->wu.cg_ja.atix != 0) || (wk->wu.cg_ja.caix != 0)) && wk->wu.att_hit_ok;
}

static s32 needs_default_update(PLW *wk) {
    if (is_atix_or_caix_set(wk)) {
        if (wk->wu.att_hit_ok) {
            wk->ja_nmj_rno = 1;
            return 1;
        }
    } else if (wk->wu.cg_type == 0) {
        wk->wu.cg_type = 64;
    }

    return 0;
}

void check_ja_nmj_dummy_RTNM(PLW *wk) {
    if (wk->wu.xyz[1].disp.pos <= 0) {
        wk->ja_nmj_rno = 0;
        return;
    }

    switch (wk->ja_nmj_rno) {
    case 0:
        update_rno_for_case0(wk);

        break;

    case 1:
        handle_ja_nmj_case1(wk);

        break;

    case 2:
        if (can_reset_to_1_on_active_with_hit(wk)) {
            wk->ja_nmj_rno = 1;
            break;
        }

        advance_rno_and_decide_next(wk);

        break;

    default:
        if (needs_default_update(wk)) {
            break;
        }

        break;
    }
}

static bool _cjdR_check_hit_ok_or_no_target(PLW* wk) {
    return wk->wu.att_hit_ok || (wk->wu.hf.hit.player == 0);
}

u8 get_cjdR(PLW* wk) { // 🟢
    s16 w_ix = (wk->wu.kind_of_waza & 6);
    w_ix += ((wk->wu.hf.hit.player & 0xA2) != 0);

    if (_cjdR_check_hit_ok_or_no_target(wk)) {
        return cjdr_karaburi_table[wk->player_number][w_ix];
    } else if (wk->wu.hf.hit.player & 3) {
        return cjdr_hits_table[wk->player_number][w_ix];
    } else if (wk->wu.hf.hit.player & 0xC0) {
        return cjdr_blocking_table[wk->player_number][w_ix];
    } else if (wk->wu.hf.hit.player & 0x30) {
        return cjdr_defense_table[wk->player_number][w_ix];
    }
    return 0;
}

void Attack_04000(PLW* wk) { // 🟢
    switch (wk->wu.routine_no[3]) {
    case 0:
        attack_0xxx_init_case0(wk, -1);
        break;

    case 1:
        char_move(&wk->wu);

        if (wk->wu.cg_type == 20) {
            wk->wu.routine_no[2] = 1;
            wk->wu.cg_type = 0;
            wk->scr_pos_set_flag = 0;
        }

        break;
    }
}

void Attack_05000(PLW* wk) { // 🟢
    switch (wk->wu.routine_no[3]) {
    case 0:
        wk->wu.rl_flag = wk->wu.rl_waza;
        set_char_move_init(&wk->wu, 5, wk->as->char_ix);

        if (wk->wu.xyz[1].disp.pos > 0) {
            wk->wu.routine_no[3] = 2;
            char_move_wca(&wk->wu);
        } else {
            hoken_muriyari_chakuchi(wk);
            wk->wu.routine_no[3] = 1;
        }

        wk->cancel_timer = 0;
        break;

    case 1:
        char_move(&wk->wu);

        if (wk->wu.cg_type == 1) {
            add_mvxy_speed(&wk->wu);
            wk->wu.routine_no[3] = 2;
            wk->wu.cg_type = 0;
            effect_G6_init(&wk->wu, wk->wu.weight_level);
            break;
        }

        break;

    case 2:
        jumping_union_process(&wk->wu, 3);
        break;

    case 3:
        char_move(&wk->wu);
        break;
    }
}

void Attack_06000(PLW* wk) { // 🟢
    wk->scr_pos_set_flag = 0;
    Attack_07000(wk);
}

void Attack_07000(PLW* wk) { // 🟢
    switch (wk->wu.routine_no[3]) {
    case 0:
        wk->wu.routine_no[3]++;
        hoken_muriyari_chakuchi(wk);
        get_cancel_timer(wk);
        set_char_move_init(&wk->wu, 5, wk->as->char_ix);

        if (wk->wu.cg_type == 20) {
            wk->wu.cg_type = 0;
            wk->wu.rl_flag = wk->wu.rl_waza;
            break;
        }

        break;

    case 1:
        char_move(&wk->wu);

        if (wk->wu.cg_type == 20) {
            wk->wu.cg_type = 0;
            wk->wu.rl_flag = wk->wu.rl_waza;
        }

        break;
    }
}

static void attack_08000_case0(PLW* wk) {
    s16 ixx;

    wk->wu.routine_no[3]++;

    if (wk->wu.xyz[1].disp.pos <= 0) {
        wk->wu.rl_flag = wk->wu.rl_waza;
        wk->wu.xyz[1].disp.pos = 0;

        ixx = ((wk->wu.pat_status - 20) / 2 & 3) + 9;

        if (ixx > 11) {
            ixx = 10;
        }

        setup_mvxy_data(&wk->wu, ixx);
    }

    get_cancel_timer(wk);
    set_char_move_init(&wk->wu, 4, (s16)((wk->as->char_ix)));
    wk->wu.mvxy.index = wk->as->data_ix;
}

static bool attack_08000_needs_reset(PLW* wk) {
    return wk->wu.cg_type == 20;
}

static void attack_08000_case2(PLW* wk) {
    jumping_union_process(&wk->wu, 3);

    if ((wk->wu.routine_no[3] != 3) && attack_08000_needs_reset(wk)) {
        add_to_mvxy_data(&wk->wu, wk->wu.mvxy.index);
        wk->wu.cg_type = 0;
        wk->wu.mvxy.index++;
    }
}

void Attack_08000(PLW* wk) { // 🟢
    switch (wk->wu.routine_no[3]) {
    case 0:
        attack_08000_case0(wk);
        break;

    case 1:
        char_move(&wk->wu);

        if (wk->wu.cg_type == 1) {
            wk->wu.routine_no[3]++;
        }

        if (attack_08000_needs_reset(wk)) {
            setup_mvxy_data(&wk->wu, wk->wu.mvxy.index);
            wk->wu.cg_type = 0;
            wk->wu.mvxy.index++;
            break;
        }

        break;

    case 2:
        attack_08000_case2(wk);
        break;

    case 3:
        char_move(&wk->wu);
        break;
    }
}

void Attack_09000(PLW* wk) { // 🟢
    switch (wk->wu.routine_no[3]) {
    case 0:
        wk->wu.routine_no[3]++;
        hoken_muriyari_chakuchi(wk);
        get_cancel_timer(wk);
        set_char_move_init(&wk->wu, 5, wk->as->char_ix);
        setup_mvxy_data(&wk->wu, wk->as->data_ix);

        if (wk->wu.cg_type == 20) {
            wk->wu.cg_type = 0;
            wk->wu.rl_flag = wk->wu.rl_waza;
            break;
        }

        break;

    case 1:
        char_move(&wk->wu);

        if (wk->wu.cg_type == 20) {
            wk->wu.cg_type = 0;
            wk->wu.rl_flag = wk->wu.rl_waza;
        }

        if (wk->wu.cg_type == 1) {
            add_mvxy_speed(&wk->wu);
            wk->wu.routine_no[3] = 2;
            wk->wu.cg_type = 0;
            break;
        }

        break;

    case 2:
        jumping_union_process(&wk->wu, 3);
        break;

    case 3:
        char_move(&wk->wu);
        break;
    }
}

static void attack_10000_body(PLW* wk);
static void attack_10000_case1_action(PLW* wk);
static void attack_10000_case3_action(PLW* wk);

static void attack_10000_case0(PLW *wk) {
    wk->wu.routine_no[3]++;
    hoken_muriyari_chakuchi(wk);
    wk->wu.rl_flag = wk->wu.rl_waza;
    set_char_move_init(&wk->wu, 5, wk->as->char_ix);
    setup_mvxy_data(&wk->wu, wk->as->data_ix);
    wk->cancel_timer = 0;
    wk->wu.dir_timer = 3;

    if (wk->wu.cg_type == 20) {
        wk->wu.routine_no[3] = 2;
    }

    grade_add_leap_attack(wk->wu.id);
}

static bool attack_10000_case1(PLW *wk) {
    char_move(&wk->wu);

    if (wk->wu.cg_type != 20) {
        return false;
    }

    wk->wu.routine_no[3]++;
    return true;
}

static void attack_10000_case2(PLW *wk) {
    jumping_union_process(&wk->wu, 4);

    if ((wk->wu.routine_no[3] != 4) && wk->wu.hf.hit.player) {
        if ((wk->wu.hf.hit.player & 3) != 0) {
            wk->wu.mvxy.a[0].sp /= 4;
            wk->wu.routine_no[3] = 4;
            return;
        }

        if ((wk->wu.hf.hit.player & 0x30) != 0) {
            wk->wu.mvxy.a[0].sp /= 4;
            wk->wu.mvxy.a[1].sp = 0;
            wk->wu.routine_no[3] = 3;
            return;
        }

        if ((wk->wu.hf.hit.player & 0xC0) != 0) {
            wk->wu.mvxy.a[0].sp /= 2;
            wk->wu.mvxy.a[0].sp = -wk->wu.mvxy.a[0].sp;
            wk->wu.mvxy.a[1].sp = 0;
            wk->wu.routine_no[3] = 4;
        }
    }
}

static bool attack_10000_case3(PLW *wk) {
    if (--wk->wu.dir_timer > 0) {
        return false;
    }

    wk->wu.routine_no[3] = 4;
    return true;
}

static void attack_10000_case4(PLW *wk) {
    jumping_union_process(&wk->wu, 5);
}

static void attack_10000_case5(PLW *wk) {
    char_move(&wk->wu);
}

static void attack_10000_case1_action(PLW* wk) {
    if (attack_10000_case1(wk)) {
        attack_10000_case2(wk);
    }
}

static void attack_10000_case3_action(PLW* wk) {
    if (attack_10000_case3(wk)) {
        attack_10000_case4(wk);
    }
}

static void attack_10000_body(PLW* wk) {
    switch (wk->wu.routine_no[3]) {
    case 0:
        attack_10000_case0(wk);
        break;

    case 1:
        attack_10000_case1_action(wk);
        break;

    case 2:
        attack_10000_case2(wk);
        break;

    case 3:
        attack_10000_case3_action(wk);
        break;

    case 4:
        attack_10000_case4(wk);
        break;

    case 5:
        attack_10000_case5(wk);
        break;
    }
}

void Attack_10000(PLW* wk) { // 🟢
    attack_10000_body(wk);
}

static void set_cat_break_reserve(bool enable_flag, PLW* wk) {
    if (enable_flag && wk->cat_break_ok_timer) {
        wk->cat_break_reserve = 1;
    }
}

void Attack_14000(PLW* wk) { // 🟡
    wk->scr_pos_set_flag = 0;

    switch (wk->wu.routine_no[3]) {
    case 0:
        wk->wu.routine_no[3]++;
        hoken_muriyari_chakuchi(wk);
        wk->wu.rl_flag = wk->wu.rl_waza;
        wk->cat_break_ok_timer = 6;
        setup_lvdir_after_autodir(wk);
        set_char_move_init(&wk->wu, 4, wk->as->char_ix);
        break;

    case 1:
        char_move(&wk->wu);

        if (ArcadeBalance_IsEnabled()) {
            set_cat_break_reserve(true, wk);
        }

        break;
    }

    if (!ArcadeBalance_IsEnabled()) {
        set_cat_break_reserve(true, wk);
    }
}

static void attack_15000_case_0(PLW* wk) {
    wk->wu.routine_no[3]++;

    if (wk->wu.xyz[1].disp.pos <= 0) {
        wk->wu.rl_flag = wk->wu.rl_waza;
        setup_lvdir_after_autodir(wk);
        wk->wu.xyz[1].disp.pos = 0;
        Normal_18000_init_unit(wk, wk->wu.pat_status);
    }

    wk->cat_break_ok_timer = 6;
    set_char_move_init(&wk->wu, 4, wk->as->char_ix);

    if (!ArcadeBalance_IsEnabled() && wk->cat_break_ok_timer) {
        // The port reserves cat-break on the initialization frame; CPS3 starts checking next frame.
        wk->cat_break_reserve = 1;
    }
}

static bool attack_15000_should_break_from_case_1(PLW* wk) {
    if (wk->cat_break_ok_timer) {
        wk->cat_break_reserve = 1;
    }

    if ((wk->wu.mvxy.a[1].sp > 0) && (wk->wu.xyz[1].disp.pos < 0)) {
        add_mvxy_speed(&wk->wu);
        cal_mvxy_speed(&wk->wu);
        return true;
    }

    wk->wu.routine_no[3]++;
    return false;
}

static void attack_15000_case_2(PLW* wk) {
    jumping_union_process(&wk->wu, 3);

    if ((wk->wu.routine_no[3] != 3) && wk->cat_break_ok_timer) {
        wk->cat_break_reserve = 1;
    }
}

void Attack_15000(PLW* wk) { // 🟡
    switch (wk->wu.routine_no[3]) {
    case 0:
        attack_15000_case_0(wk);
        break;

    case 1:
        if (attack_15000_should_break_from_case_1(wk)) break;

    case 2:
        attack_15000_case_2(wk);
        break;

    case 3:
        char_move(&wk->wu);
        break;
    }
}

void get_cancel_timer(PLW* wk) { // 🟢
    if (wk->tc_1st_flag) {
        wk->cancel_timer = 0;
    } else if (wk->wu.xyz[1].disp.pos > 0) {
        wk->cancel_timer = 2;
    } else {
        wk->cancel_timer = 2;
    }
}

void hoken_muriyari_chakuchi(PLW* wk) { // 🟢
    if ((Bonus_Game_Flag == 20) && wk->bs2_on_car) {
        wk->wu.xyz[1].disp.pos = bs2_floor[2];
    } else {
        wk->wu.xyz[1].disp.pos = 0;
    }
}

void (*const plpat_lv_00[16])(PLW* wk) = { Attack_00000, Attack_01000, Attack_02000, Attack_03000,
                                           Attack_04000, Attack_05000, Attack_06000, Attack_07000,
                                           Attack_08000, Attack_09000, Attack_10000, Attack_00000,
                                           Attack_00000, Attack_00000, Attack_14000, Attack_15000 };

void (*const plxx_extra_attack_table[])() = {
    pl00_extra_attack, pl01_extra_attack, pl02_extra_attack, pl03_extra_attack, pl04_extra_attack,
    pl05_extra_attack, pl06_extra_attack, pl07_extra_attack, pl08_extra_attack, pl09_extra_attack,
    pl10_extra_attack, pl11_extra_attack, pl12_extra_attack, pl13_extra_attack, pl14_extra_attack,
    pl16_extra_attack, pl17_extra_attack, pl18_extra_attack, pl19_extra_attack, pl20_extra_attack
};

const u8 cjdr_karaburi_type3[8] = { 255, 255, 255, 255, 255, 255, 255, 255 };

const u8* cjdr_karaburi_table[20] = {
    cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3,
    cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3,
    cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3,
    cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3, cjdr_karaburi_type3
};

const u8 cjdr_hits_type3[8] = { 255, 255, 255, 255, 255, 255, 255, 255 };

const u8* cjdr_hits_table[20] = {
    cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3,
    cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3,
    cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3,
    cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3, cjdr_hits_type3,
};

const u8 cjdr_blocking_type0[8] = { 16, 7, 18, 9, 20, 11, 20, 11 };
const u8 cjdr_blocking_type1[8] = { 17, 8, 19, 10, 21, 12, 21, 12 };
const u8 cjdr_blocking_type2[8] = { 18, 9, 20, 11, 22, 13, 22, 13 };

const u8* cjdr_blocking_table[20] = {
    cjdr_blocking_type0, cjdr_blocking_type1, cjdr_blocking_type1, cjdr_blocking_type1, cjdr_blocking_type0,
    cjdr_blocking_type2, cjdr_blocking_type1, cjdr_blocking_type0, cjdr_blocking_type1, cjdr_blocking_type1,
    cjdr_blocking_type1, cjdr_blocking_type0, cjdr_blocking_type1, cjdr_blocking_type2, cjdr_blocking_type0,
    cjdr_blocking_type1, cjdr_blocking_type1, cjdr_blocking_type1, cjdr_blocking_type2, cjdr_blocking_type1
};

const u8 cjdr_defense_type3[8] = { 255, 255, 255, 255, 255, 255, 255, 255 };

const u8* cjdr_defense_table[20] = { cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3,
                                     cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3,
                                     cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3,
                                     cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3,
                                     cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3, cjdr_defense_type3 };
