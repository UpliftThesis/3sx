/**
 * @file cmb_win.c
 * Manages in-game combo detection, scoring, and HUD display
 */

#include "sf33rd/Source/Game/engine/cmb_win.h"
#include "arcade/arcade_balance.h"
#include "common.h"
#include "sf33rd/Source/Game/effect/effect.h"
#include "sf33rd/Source/Game/engine/grade.h"
#include "sf33rd/Source/Game/engine/plcnt.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/sound/sound3rd.h"
#include "sf33rd/Source/Game/system/sys_sub.h"
#include "sf33rd/Source/Game/ui/sc_data.h"
#include "sf33rd/Source/Game/ui/sc_sub.h"

#include <SDL3/SDL.h>

#include <string.h>

// The port renderer keeps five records per player; CPS3 uses four.
CMST_BUFF cmst_buff[2][5];
s16 old_cmb_flag[2];
s8 cmb_stock[2];
s8 first_attack;
s8 rever_attack[2];
s8 paring_attack[2];
s8 bonus_pts[2];
s16 hit_num;
u8 sa_kind;
u8 end_flag[2];
s16 calc_hit[2][10];
s16 score_calc[2][12];
s8 cmb_all_stock[1];
s8 sarts_finish_flag[2];
s8 last_hit_time;
s8 cmb_calc_now[2];
u8 cst_read[2];
u8 cst_write[2];

const u8 cmb_pos_tbl[2][21] = { { 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28, 27 },
                                { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20 } };

const u8 cmb_window_move_tbl[7] = { 12, 16, 20, 16, 12, 10, 12 };

const u8 cmb_window_time_tbl[7] = { 28, 40, 60, 60, 50, 50, 24 };

const u16 combo_score_tbl[12][2] = { { 300, 200 },   { 500, 400 },   { 1000, 600 },  { 1000, 600 },
                                     { 2000, 800 },  { 3000, 600 },  { 4000, 800 },  { 5000, 1000 },
                                     { 6000, 2000 }, { 8000, 2000 }, { 9000, 3000 }, { 10000, 4000 } };

void combo_cont_init() { // 🟡
    u8 i;

    for (i = 0; i < 2; i++) {
        old_cmb_flag[i] = 0;
        cmb_stock[i] = 0;
        rever_attack[i] = 0;
        paring_attack[i] = 0;
        bonus_pts[i] = 0;
        sarts_finish_flag[i] = 0;
        cmb_calc_now[i] = 0;
        cst_read[i] = 0;
        cst_write[i] = 0;
        SDL_zero(combo_type[i]);
        SDL_zero(remake_power[i]);
        SDL_zeroa(calc_hit[i]);
        SDL_zeroa(score_calc[i]);
    }

    first_attack = 0;
    hit_num = 0;
    sa_kind = 0;
    cmb_all_stock[0] = 0;
    last_hit_time = 0;
    // Arcade balance limits queue access to the first four port records.
    SDL_zero(cmst_buff);
}

// Moved from combo_cont_main: handles Stop_Combo reset (CPS3 deferred reset logic).
static void handle_stop_combo_reset(void) {
    if (Demo_Flag && !ArcadeBalance_IsEnabled()) {
        return;
    }
    combo_cont_init();

    if (Demo_Flag) {
        Stop_Combo = 0;
    }

    return;
}

static void do_player_ops(s8 forward_flag);
static void paused_player_loop(void);

void combo_cont_main() { // 🟡
    s8 i;

    if (Stop_Combo) {
        handle_stop_combo_reset();
        return;
    }

    if (Demo_Flag != 0) {
        if (Game_pause == 0) {
            do_player_ops(Game_timer & 1);
        } else {
            paused_player_loop();
        }

        cmb_all_stock[0] = cmb_stock[0] + cmb_stock[1];
    }
}

// Processes a single player's combo state and window transition.
static void process_single_player(s8 pl) {
    combo_control(pl);
    combo_window_trans(pl);
}

// Processes players in forward order (index 0, then 1).
static void process_players_forward(void) {
    s8 i;
    for (i = 0; i < 2; i++) {
        process_single_player(i);
    }
}

// Processes players in reverse order (index 1, then 0).
static void process_players_reverse(void) {
    s8 i;
    for (i = 1; i > -1; i--) {
        process_single_player(i);
    }
}

// Iterates over player indices: forward or reverse order.
static void do_player_ops(s8 forward_flag) {
    if (forward_flag) {
        process_players_forward();
    } else {
        process_players_reverse();
    }
}

// Called during pause: only updates window transitions for both players.
static void paused_player_loop(void) {
    s8 i;

    for (i = 0; i < 2; i++) {
        combo_window_trans(i);
    }
}

static s8 check_combo_flag(s8 PL);
static s8 handle_reversal_logic(s8 PL, s8 do_combo);
static s8 handle_reversal_combos(s8 PL, s8 do_combo);

void combo_control(s8 PL) { // 🟡
    s8 do_combo;

    do_combo = check_combo_flag(PL);

    if (reversal_check(PL) == 0) {
        if (handle_reversal_logic(PL, do_combo)) {
            return;
        }
    }
}

static s8 handle_reversal_combos(s8 PL, s8 do_combo) {
    if (first_attack == 0) {
        first_attack = plw[PL].wu.id + 1;
        combo_window_push(PL, 4);
        return 1;
    }

    if (pcon_dp_flag && last_hit_time == 0) {
        super_arts_last_check(PL);
    }

    if (do_combo != 0) {
        return 1;
    } else if (plw[PL].cb->total == 1) {
        // Port-only training telemetry does not affect combo rules.
        training_disp_data_set(PL, 1);
        super_arts_finish_check(PL);
        combo_hensuu_clear(PL);
        first_attack = 3;
        return 1;
    }

    check_and_set_combo(PL);
    return 0;
}

static s8 handle_reversal_logic(s8 PL, s8 do_combo) {
    if (rever_attack[PL]) {
        reversal_continue_check(PL);
    }

    if (!paring_check(PL) && plw[PL].cb->total) {
        return handle_reversal_combos(PL, do_combo);
    }
    return 0;
}

static s8 check_combo_flag(s8 PL) {
    s16 tmp;

    tmp = check_combo_end(PL + 0);

    if (tmp) {
        cmb_calc_now[PL] = 1;
    } else {
        cmb_calc_now[PL] = 0;
    }

    return tmp ? 1 : 0;
}

// CPS3 inlines the gameplay portion of this port helper in combo_control.
void check_and_set_combo(s8 PL) { // 🔴
    s8 PLS;

    if (PL == 0) {
        PLS = 1;
    } else {
        PLS = 0;
    }

    hit_num = plw[PL].cb->total;

    if (hit_num > 99) {
        hit_num = 99;
    }

    training_disp_data_set(PL, hit_num);

    if (first_attack == 1 || first_attack == 2) {
        first_attack_pts_check(PL);
    }

    if (rever_attack[PLS] == 1) {
        reversal_attack_pts_check(PL);
    }

    hit_combo_check(PL);
    combo_hensuu_clear(PL);
}

void combo_hensuu_clear(s8 PL) { // 🟡
    SDL_zerop(plw[PL].cb);
    combo_rp_clear_check(PL);
    SDL_zeroa(calc_hit[PL]);
    SDL_zeroa(score_calc[PL]);
    bonus_pts[PL] = 0;
    plw[PL].cb->total = 0;
    hit_num = 0;
    // Port-only training telemetry; CPS3 does not clear this data here.
    tr_data[PL].total_damage = 0;
}

static s8 rp_clear_routine_sanity(s8 PL) {
    return plw[PL].wu.routine_no[1] != 1 || plw[PL].wu.routine_no[2] != 17;
}

static s8 rp_clear_routine_end(s8 PL) {
    return plw[PL].wu.routine_no[3] == 0 || plw[PL].wu.routine_no[3] == 3;
}

static s8 rp_condition_met(s8 PL) {
    return rp_clear_routine_sanity(PL) || rp_clear_routine_end(PL);
}

void combo_rp_clear_check(s8 PL) { // 🟢
    if (rp_condition_met(PL)) {
        SDL_zerop(plw[PL].rp);
    }
}

void super_arts_finish_check(s8 PL) { // 🟢
    if (arts_finish_check2(PL) != 0) {
        if ((plw[PL].cb->new_dm & 0x3F) < 48) {
            sa_kind = 2;
        } else {
            sa_kind = 3;
        }

        combo_window_push(PL, 3);
    }
}

void super_arts_last_check(s8 PL) { // 🟢
    if ((plw[PL].cb->new_dm & 0x3F) >= 0x20) {
        sarts_finish_flag[PL] = 1;
    } else {
        sarts_finish_flag[PL] = 0;
    }

    last_hit_time = 1;
}

void first_attack_pts_check(s8 PL) { // 🟢
    if (first_attack - 1 == plw[PL].wu.id) {
        first_attack = 3;
        bonus_pts[PL] += 2;
    }
}

static s32 is_reversal_candidate(s8 PL) {
    return plw[PL].wu.routine_no[1] == 4 && plw[PL].wu.old_rno[1] == 1 && !pcon_dp_flag &&
        plw[PL].wu.routine_no[2] >= 0x10;
}

s32 reversal_check(s8 PL) { // 🟢
    s8 PLS;

    if (rever_attack[PL]) {
        return 0;
    }

    if (is_reversal_candidate(PL)) {
        rever_attack[PL] = 1;

        if (PL == 0) {
            PLS = 1;
        } else {
            PLS = 0;
        }

        combo_window_push(PLS, 5);
        grade_add_reversal(PL);
        return 1;
    }

    return 0;
}

void reversal_continue_check(s8 PL) { // 🟢
    if (plw[PL].wu.routine_no[1] != 4) {
        rever_attack[PL] = 0;
    }
}

void reversal_attack_pts_check(s8 PL) { // 🟢
    bonus_pts[PL]++;
}

s32 paring_check(s8 PL) { // 🟢
    s8 PLS;

    if (paring_bonus_r[PL]) {
        paring_bonus_r[PL] = 0;
        paring_attack[PL] = 1;

        if (PL == 0) {
            PLS = 1;
        } else {
            PLS = 0;
        }

        combo_window_push(PLS, 6);
        return 1;
    }

    return 0;
}

static void hit_combo_bonus(s8 PL, s8 lpx) {
    if (lpx < 8) {
        bonus_pts[PL] += 2;
        sa_kind = 2;
    } else {
        bonus_pts[PL] += 3;
        sa_kind = 3;
    }
}

void hit_combo_check(s8 PL) { // 🟢
    s32* sa_ptr = (s32*)plw[PL].cb->kind_of[4][0];
    s8 lpx;

    for (lpx = 0; lpx < 20; lpx++) {
        if (!(*sa_ptr++ == 0)) {
            if (arts_finish_check(PL)) {
                hit_combo_bonus(PL, lpx);
                combo_window_push(PL, 2);
                return;
            }

            combo_window_push(PL, 1);
            return;
        }
    }

    combo_window_push(PL, 0);
}

static s32 is_arts_finish_precondition(s8 PL) {
    return Conclusion_Flag && Conclusion_Type == 0;
}

static s32 is_arts_finish_active(s8 PL) {
    return Loser_id == PL && sarts_finish_flag[PL];
}

static s32 is_arts_finish_condition(s8 PL) {
    return is_arts_finish_precondition(PL) && is_arts_finish_active(PL);
}

s32 arts_finish_check(s8 PL) { // 🟢
    if (is_arts_finish_condition(PL)) {
        return 1;
    }

    return 0;
}

static s32 arts_finish2_valid_conclusion(s8 PL, u8 conclusion_flag, u8 conclusion_type, s8 loser_id) {
    return conclusion_flag && conclusion_type == 0 && loser_id == PL;
}

static s32 arts_finish2_power_full(s32 new_dm) {
    return (new_dm & 0x3F) >= 32;
}

s32 arts_finish_check2(u8 PL) { // 🟢
    if (arts_finish2_valid_conclusion(PL, Conclusion_Flag, Conclusion_Type, Loser_id)
            && arts_finish2_power_full(plw[PL].cb->new_dm)) {
        return 1;
    }

    return 0;
}

u32 SCORE_CALCULATION(s8 PL) { // 🟢
    s16* c_ptr;
    s16* s_ptr;
    s16* k_ptr;
    s8 lpx;
    s8 lpy;
    s16 hit;
    s16 h;
    u32 score;
    s8 last = 4;

    k_ptr = plw[PL].cb->kind_of[0][0];
    c_ptr = &calc_hit[PL][1];
    s_ptr = score_calc[PL];

    for (lpx = 0; lpx < 4; lpx++) {
        *s_ptr++ = k_ptr[0] + k_ptr[1];
        k_ptr += 2;
    }

    s_ptr = &score_calc[PL][4];

    for (lpy = 0; lpy < 8; lpy++) {
        *s_ptr++ = *c_ptr++;
    }

    hit = 0;
    score = 0;

    for (lpy = 0; lpy < 12; lpy++) {
        if (score_calc[PL][lpy]) {
            last = lpy;
            h = score_calc[PL][lpy];
            hit += h;
            score += *combo_score_tbl[lpy];

            if (h - 1) {
                score += (hit - 1) * combo_score_tbl[lpy][1];
            }
        }
    }

    if (bonus_pts[PL]) {
        score += bonus_pts[PL] * combo_score_tbl[last][1];
    }

    return score;
}

void SCORE_PLUS(s8 PL, u32 PTS) { // 🟡
    if (ArcadeBalance_IsEnabled()) {
        // CPS3 caps only the active single-player score column.
        Score[PL][2] += PTS;

        if (Play_Type == 0) {
            Score[PL][0] += PTS;

            if (Score[PL][0] >= 99999900) {
                Score[PL][0] = 99999900;
            }
        } else {
            Score[PL][1] += PTS;
        }

        return;
    }

    // The port caps both accumulated score columns.
    Score[PL][2] += PTS;

    if (Score[PL][2] >= 99999900) {
        Score[PL][2] = 99999900;
    }

    Score[PL][Play_Type] += PTS;

    if (Score[PL][Play_Type] >= 99999900) {
        Score[PL][Play_Type] = 99999900;
    }
}

static void compute_score_digits(u32 pts, CMST_BUFF* entry);
static int check_versus_mode(void);
static s8 get_pts_flag_value(s8 PL, s8 PLS);
static u32 calc_basic_kind_score(s8 KIND, u32 base_score);
static void calc_special_kind_score(s8 KIND, s8 PLS, CMST_BUFF* entry, u32* score_ptr);
static u32 calc_stock_full_score(u32 score, s8 KIND, s8 PLS);
static s8 is_arcade_disabled_and_versus(void);
static s8 should_sub_score(s8 PLS);
static void handle_stock_full(s8 PL, s8 KIND, s8 PLS, u32 score);

void combo_window_push(s8 PL, s8 KIND) {
    u32 score;
    s8 PLS;

    if (KIND < 3) {
        score = SCORE_CALCULATION(PL);
        grade_max_combo_check(PL ^ 1, hit_num);
    }

    if (PL == 0) {
        PLS = 1;
    } else {
        PLS = 0;
    }

    // CPS3 has four queue records; the port renderer has five.
    const s8 stock_capacity = ArcadeBalance_IsEnabled() ? 4 : 5;

    if (cmb_stock[PL] == stock_capacity) {
        handle_stock_full(PL, KIND, PLS, score);
        return;
    }

    cmb_stock[PL]++;
    CMST_BUFF* entry = &cmst_buff[PL][cst_write[PL]];
    entry->routine_num = 0;
    entry->hit_hi = (u8)hit_num / 10;
    entry->hit_low = (u8)hit_num - (entry->hit_hi * 10);
    entry->kind = KIND;
    entry->pts_flag = get_pts_flag_value(PL, PLS);

    score = calc_basic_kind_score(KIND, score);
    calc_special_kind_score(KIND, PLS, entry, &score);

    if (score >= 1000000) {
        score = 999900;
    }

    // The port precomputes renderer digits here; CPS3 prepares tiles while transitioning the record.
    entry->pts = score;
    compute_score_digits(score, entry);

    entry->move[1] = entry->first_digit + 6;

    if (cst_write[PL] == stock_capacity - 1) {
        cst_write[PL] = 0;
    } else {
        cst_write[PL]++;
    }
}

static int check_versus_mode(void) {
    return Mode_Type == MODE_VERSUS || Mode_Type == 5;
}

static s8 get_pts_flag_value(s8 PL, s8 PLS) {
    if (ArcadeBalance_IsEnabled()) {
        return plw[PLS].wu.operator != 0;
    }
    if (check_versus_mode() || plw[PLS].wu.operator) {
        return 1;
    }
    return 0;
}

static u32 calc_basic_kind_score(s8 KIND, u32 base_score) {
    switch (KIND) {
    case 0:
    case 1:
        break;
    case 2:
        if (sa_kind == 2) {
            base_score += 20000;
        } else {
            base_score += 30000;
        }
        break;
    case 3:
        if (sa_kind == 2) {
            base_score = 20000;
        } else {
            base_score = 30000;
        }
        break;
    }
    return base_score;
}

static void calc_special_kind_score(s8 KIND, s8 PLS, CMST_BUFF* entry, u32* score_ptr) {
    switch (KIND) {
    case 4:
        *score_ptr = 1500;
        grade_get_first_attack(PLS);
        break;
    case 5:
        *score_ptr = 0;
        entry->pts_flag = 0;
        break;
    case 6:
        *score_ptr = paring_counter[PLS] * 100;
        break;
    }
}

static u32 calc_stock_full_score(u32 score, s8 KIND, s8 PLS) {
    switch (KIND) {
    case 2:
        if (sa_kind == 2) {
            score += 20000;
        } else {
            score += 30000;
        }
        break;

    case 3:
        if (sa_kind == 2) {
            score = 20000;
        } else {
            score = 30000;
        }
        break;

    case 4:
        score = 1500;
        grade_get_first_attack(PLS);
        break;

    case 6:
        score = paring_counter[PLS] * 100;
        break;
    }
    return score;
}

static s8 is_arcade_disabled_and_versus(void) {
    return !ArcadeBalance_IsEnabled() && Mode_Type == MODE_VERSUS;
}

static s8 should_sub_score(s8 PLS) {
    return is_arcade_disabled_and_versus() || plw[PLS].wu.operator;
}

static void handle_stock_full(s8 PL, s8 KIND, s8 PLS, u32 score) {
    score = calc_stock_full_score(score, KIND, PLS);

    if (score >= 1000000) {
        score = 999900;
    }

    SCORE_PLUS(PLS, score);

    if (should_sub_score(PLS)) {
        Score_Sub();
    }
}

static void compute_score_digits(u32 pts, CMST_BUFF* entry) {
    s16 i;
    s32 xx = 100000;
    u32 Pts_Buff = pts;

    entry->first_digit = -1;

    i = 3;
    while (i >= 0) {
        entry->pts_digit[i] = Pts_Buff / xx & 0xFF;
        Pts_Buff -= (entry->pts_digit[i] * xx);

        if (entry->first_digit < 0 && entry->pts_digit[i]) {
            entry->first_digit = i;
        }

        i--;
        xx /= 10;
    }
}

static void set_combo_message(s8 PL, u8* pf);
static s32 advance_phase_one_position(s8 PL, u8* pf);
static s32 handle_timer_and_phase_two(s8 PL, u8* pf);
static void detect_boundary_crossing(s8 PL, u8* pf);
static s32 check_phase_transition_and_score(s8 PL, u8* pf);
static bool mode_matches_arcade_condition(void);
static bool should_reduce_score_after_point(s8 PLS);

static void combo_window_trans_case1_body_true(s8 PL, u8* pf) {
    set_combo_message(PL, pf);
    advance_phase_one_position(PL, pf);
    handle_timer_and_phase_two(PL, pf);
    check_phase_transition_and_score(PL, pf);
}

static void set_combo_message(s8 PL, u8* pf) {
    if (cmst_buff[PL][cst_read[PL]].x_posnum[0] != 0) {
        combo_message_set(
            PL,
            cmst_buff[PL][cst_read[PL]].kind,
            cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[0] - 1],
            cmst_buff[PL][cst_read[PL]].x_posnum[0],
            cmst_buff[PL][cst_read[PL]].hit_hi,
            cmst_buff[PL][cst_read[PL]].hit_low
        );
    }
    (void)pf;
}

static s32 advance_phase_one_position(s8 PL, u8* pf) {
    if (!(Game_pause & 0x80) && !(*pf & 1)) {
        if (cmst_buff[PL][cst_read[PL]].x_posnum[0] < cmst_buff[PL][cst_read[PL]].move[0]) {
            cmst_buff[PL][cst_read[PL]].x_posnum[0]++;
        } else {
            *pf |= 1;
        }
    }
    return 0;
}

static s32 handle_timer_and_phase_two(s8 PL, u8* pf) {
    if (*pf & 2) {
        combo_pts_set(
            PL,
            cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[1] - 1],
            (cmst_buff[PL][cst_read[PL]].move[1] - 1),
            &cmst_buff[PL][cst_read[PL]].pts_digit[0],
            cmst_buff[PL][cst_read[PL]].first_digit
        );
        return 0;
    }

    if (!(Game_pause & 0x80)) {
        cmst_buff[PL][cst_read[PL]].timer[0]--;
    }

    if (cmst_buff[PL][cst_read[PL]].timer[0] >= 0) {
        return 0;
    }

    detect_boundary_crossing(PL, pf);
    return 0;
}

static void detect_boundary_crossing(s8 PL, u8* pf) {
    if (cmst_buff[PL][cst_read[PL]].x_posnum[1] >= (cmst_buff[PL][cst_read[PL]].move[1] + 2)) {
        *pf |= 2;

        combo_pts_set(
            PL,
            cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[1] - 1],
            (cmst_buff[PL][cst_read[PL]].move[1] - 1),
            &cmst_buff[PL][cst_read[PL]].pts_digit[0],
            cmst_buff[PL][cst_read[PL]].first_digit
        );
    } else {
        if (cmst_buff[PL][cst_read[PL]].x_posnum[1] < cmst_buff[PL][cst_read[PL]].move[1]) {
            if (cmst_buff[PL][cst_read[PL]].x_posnum[1] != 0) {
                combo_pts_set(
                    PL,
                    cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[1] - 1],
                    cmst_buff[PL][cst_read[PL]].x_posnum[1],
                    &cmst_buff[PL][cst_read[PL]].pts_digit[0],
                    cmst_buff[PL][cst_read[PL]].first_digit
                );
            }
        } else if (cmst_buff[PL][cst_read[PL]].x_posnum[1] != 0) {
            combo_pts_set(
                PL,
                cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[1] - 1],
                (cmst_buff[PL][cst_read[PL]].move[1] - 1),
                &cmst_buff[PL][cst_read[PL]].pts_digit[0],
                cmst_buff[PL][cst_read[PL]].first_digit
            );
        }

        if (!(Game_pause & 0x80)) {
            cmst_buff[PL][cst_read[PL]].x_posnum[1]++;
        }
    }
}

static bool mode_matches_arcade_condition(void) {
    return !ArcadeBalance_IsEnabled() && Mode_Type == MODE_VERSUS;
}

static bool should_reduce_score_after_point(s8 PLS) {
    return mode_matches_arcade_condition() || plw[PLS].wu.operator;
}

static s32 check_phase_transition_and_score(s8 PL, u8* pf) {
    if (!(Game_pause & 0x80) && ((*pf & 3) == 3)) {
        cmst_buff[PL][cst_read[PL]].routine_num++;
        cmst_buff[PL][cst_read[PL]].timer[1] = cmb_window_time_tbl[cmst_buff[PL][cst_read[PL]].kind];

        s8 PLS = (PL == 0) ? 1 : 0;

        SCORE_PLUS(PLS, cmst_buff[PL][cst_read[PL]].pts);

        if (should_reduce_score_after_point(PLS)) {
            Score_Sub();
        }
    }
    (void)pf;
    return 0;
}

static void set_combo_display_msg(s8 PL) {
    combo_message_set(
        PL,
        cmst_buff[PL][cst_read[PL]].kind,
        cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[0] - 1],
        cmst_buff[PL][cst_read[PL]].x_posnum[0],
        cmst_buff[PL][cst_read[PL]].hit_hi,
        cmst_buff[PL][cst_read[PL]].hit_low
    );
}

static bool combo_window_trans_case2_body_true(s8 PL) {
    if (!(Game_pause & 0x80)) {
        cmst_buff[PL][cst_read[PL]].timer[1]--;

        if (cmst_buff[PL][cst_read[PL]].timer[1]) {
            set_combo_display_msg(PL);
            combo_pts_set(
                PL,
                cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[1] - 1],
                (cmst_buff[PL][cst_read[PL]].move[1] - 1),
                &cmst_buff[PL][cst_read[PL]].pts_digit[0],
                cmst_buff[PL][cst_read[PL]].first_digit
            );
            return true;
        }
    } else {
        set_combo_display_msg(PL);
        combo_pts_set(
            PL,
            cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[1] - 1],
            (cmst_buff[PL][cst_read[PL]].move[1] - 1),
            &cmst_buff[PL][cst_read[PL]].pts_digit[0],
            cmst_buff[PL][cst_read[PL]].first_digit
        );
        return true;
    }
    return false;
}

static void case1_body(s8 PL) {
    if (!(Game_pause & 0x80)) {
        if ((cmst_buff[PL][cst_read[PL]].x_posnum[0]) < (cmst_buff[PL][cst_read[PL]].move[0])) {
            cmst_buff[PL][cst_read[PL]].x_posnum[0]++;
        } else {
            cmst_buff[PL][cst_read[PL]].timer[1] = 36;
            cmst_buff[PL][cst_read[PL]].routine_num++;
        }
    }

    set_combo_display_msg(PL);
}

static void finalize_queue_and_stock(s8 PL) {
    if (cst_read[PL] == (ArcadeBalance_IsEnabled() ? 3 : 4)) {
        cst_read[PL] = 0;
    } else {
        cst_read[PL]++;
    }

    cmb_stock[PL]--;
}

static bool case2_body_non_pts(s8 PL) {
    if (!(Game_pause & 0x80)) {
        cmst_buff[PL][cst_read[PL]].timer[1]--;

        if (cmst_buff[PL][cst_read[PL]].timer[1]) {
            combo_message_set(
                PL,
                cmst_buff[PL][cst_read[PL]].kind,
                cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[0] - 1],
                cmst_buff[PL][cst_read[PL]].x_posnum[0],
                cmst_buff[PL][cst_read[PL]].hit_hi,
                cmst_buff[PL][cst_read[PL]].hit_low
            );
            return true;
        }
    } else {
        combo_message_set(
            PL,
            cmst_buff[PL][cst_read[PL]].kind,
            cmb_pos_tbl[PL][cmst_buff[PL][cst_read[PL]].x_posnum[0] - 1],
            cmst_buff[PL][cst_read[PL]].x_posnum[0],
            cmst_buff[PL][cst_read[PL]].hit_hi,
            cmst_buff[PL][cst_read[PL]].hit_low
        );
        return true;
    }

    if (cmst_buff[PL][cst_read[PL]].pts_flag) {
        cmst_buff[PL][cst_read[PL]].routine_num++;
        return true;
    }

    return false;
}

static void combo_window_trans_handle_pts(s8 PL) {
    switch (cmst_buff[PL][cst_read[PL]].routine_num) {
    case 0:
        end_flag[PL] = 0;
        cmst_buff[PL][cst_read[PL]].move[0] = cmb_window_move_tbl[(cmst_buff[PL][cst_read[PL]].kind)];
        cmst_buff[PL][cst_read[PL]].x_posnum[0] = 0;
        cmst_buff[PL][cst_read[PL]].timer[0] = 8;
        cmst_buff[PL][cst_read[PL]].x_posnum[1] = 0;
        cmst_buff[PL][cst_read[PL]].routine_num++;
        break;

    case 1:
        combo_window_trans_case1_body_true(PL, &end_flag[PL]);
        break;

    case 2:
        if (!combo_window_trans_case2_body_true(PL)) {
            finalize_queue_and_stock(PL);
        }
        break;
    }
}

static void combo_window_trans_handle_non_pts(s8 PL) {
    switch ((cmst_buff[PL][cst_read[PL]].routine_num)) {
    case 0:
        cmst_buff[PL][cst_read[PL]].move[0] = cmb_window_move_tbl[(cmst_buff[PL][cst_read[PL]].kind)];
        // CPS3 starts at zero and advances before drawing; the port normally starts at one.
        cmst_buff[PL][cst_read[PL]].x_posnum[0] = ArcadeBalance_IsEnabled() ? 0 : 1;
        cmst_buff[PL][cst_read[PL]].routine_num++;
        break;

    case 1:
        case1_body(PL);
        break;

    case 2:
        if (!case2_body_non_pts(PL)) {
            finalize_queue_and_stock(PL);
        }
        break;
    }
}

void combo_window_trans(s8 PL) { // 🟡
    s8 PLS;

    if (cmb_stock[PL] == 0) {
        return;
    }

    // Port-only training display suppression is retained.
    if (Mode_Type == MODE_NORMAL_TRAINING && Training_ID == PL) {
        cmb_stock[PL]--;
        return;
    }

    if (cmst_buff[PL][cst_read[PL]].pts_flag) {
        combo_window_trans_handle_pts(PL);
    } else {
        combo_window_trans_handle_non_pts(PL);
    }
}

void training_disp_data_set(s8 PL, s16 hnum) { // 🔴
    if (tr_data[PL].max_hitcombo < (u8)hnum) {
        if (Disp_Attack_Data != 0) {
            if (Champion != PL) {
                SsRequest(0x9C);
            }

            tr_data[PL].new_max_flag = 0x14;
            tr_data[PL].frash_switch = 2;
        }

        tr_data[PL].frash_flag = 0;
        tr_data[PL].max_hitcombo = hnum;

        if (tr_data[PL].max_hitcombo > 99) {
            tr_data[PL].max_hitcombo = 99;
        }
    }
}
