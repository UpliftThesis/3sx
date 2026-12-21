/**
 * @file count.c
 * Game Clock
 */

#include "sf33rd/Source/Game/ui/count.h"
#include "common.h"
#include "sf33rd/Source/Game/debug/debug_config.h"
#include "sf33rd/Source/Game/engine/pls01.h"
#include "sf33rd/Source/Game/engine/slowf.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/system/sysdir.h"
#include "sf33rd/Source/Game/system/work_sys.h"
#include "sf33rd/Source/Game/ui/sc_data.h"
#include "sf33rd/Source/Game/ui/sc_sub.h"

#define HOJI_COUNTER_MAX 53

s8 round_timer;
s8 flash_timer;
s8 flash_r_num;
s8 flash_col;
s8 math_counter_hi;
s8 math_counter_low;
u8 counter_color;
bool mugen_flag;
s8 hoji_counter;

static void call_counter_write_if_first(u8 type) {
    if (type == 0) {
        counter_write(4);
    }
}

void count_cont_init(u8 type) {
    Counter_hi = save_w[Present_Mode].Time_Limit; // FIXME: use a consistent value in netplay

    if (Counter_hi == -1) {
        mugen_flag = true;
        round_timer = 1;

        if (type == 0) {
            counter_write(4);
        }
    } else {
        mugen_flag = false;
        hoji_counter = HOJI_COUNTER_MAX;
        Counter_low = hoji_counter;
        round_timer = Counter_hi;
        math_counter_hi = Counter_hi;
        math_counter_hi /= 10;
        math_counter_low = Counter_hi - (math_counter_hi * 10);

        call_counter_write_if_first(type);
    }

    flash_r_num = 0;
    flash_col = 0;
    counter_color = 4;
}

static bool count_cont_main_early_checks(void) {
    if (Bonus_Game_Flag) {
        return true;
    }
    if (count_end) {
        counter_write(4);
        return true;
    }
#if DEBUG
    if (debug_config.time_stop) {
        counter_write(counter_color);
        return true;
    }
#endif
    return false;
}

static bool count_cont_main_game_checks(void) {
    if (Allow_a_battle_f == 0 || Demo_Time_Stop != 0) {
        counter_write(counter_color);
        return true;
    }
    if (Break_Into) {
        counter_write(counter_color);
        return true;
    }
    if (sa_stop_check() != 0) {
        counter_write(counter_color);
        return true;
    }
    if (mugen_flag) {
        counter_write(4);
        return true;
    }
    return false;
}

void count_cont_main() {
    if (count_cont_main_early_checks()) {
        return;
    }
    if (count_cont_main_game_checks()) {
        return;
    }
    if (!EXE_flag && !Game_pause) {
        counter_control();
        return;
    }
    counter_write(counter_color);
}

static bool counter_control_tick(void) {
    if (Counter_low != 0) {
        Counter_low -= 1;
        if (No_Trans == 0) {
            counter_write(counter_color);
        }
        return true;
    }
    return false;
}

static void counter_control_update(void) {
    Counter_low = hoji_counter;
    Counter_hi -= 1;

    if (Counter_hi == 0) {
        counter_color = 4;
    }

    round_timer = Counter_hi;
    math_counter_hi = Counter_hi;
    math_counter_hi /= 10;
    math_counter_low = Counter_hi - (math_counter_hi * 10);

    if (No_Trans == 0) {
        counter_write(counter_color);
    }
}

static void counter_control_flash_when_set(void) {
    if (Counter_hi == 10 && Counter_low == hoji_counter) {
        flash_timer = 0;
        counter_flash(1);
    } else if (Counter_hi < 11) {
        counter_flash(1);
    } else {
        counter_flash(0);
    }
}

static void counter_control_flash_when_unset(void) {
    if (Counter_hi == 30 && Counter_low == hoji_counter) {
        flash_r_num = 1;
        flash_timer = 0;
        counter_flash(0);
    }
}

void counter_control() {
    if (Counter_hi == 0) {
        if (No_Trans == 0) {
            counter_write(counter_color);
        }
        return;
    }

    if (flash_r_num) {
        counter_control_flash_when_set();
    } else {
        counter_control_flash_when_unset();
    }

    if (counter_control_tick()) {
        return;
    }

    counter_control_update();
}

void counter_write(u8 atr) {
    u8 i;

    if (omop_cockpit != 0) {
        if (omop_round_timer == 0) {
            for (i = 0; i < 4; i++) {
                scfont_sqput(i + 22, 1, 9, 2, 31, 2, 1, 3, TopHUDPriority);
            }
        } else if (!mugen_flag) {
            scfont_sqput(22, 0, atr, 2, math_counter_hi << 1, 2, 2, 4, TopHUDPriority);
            scfont_sqput(24, 0, atr, 2, math_counter_low << 1, 2, 2, 4, TopHUDPriority);
        } else {
            scfont_sqput(22, 0, 4, 2, 28, 28, 4, 4, TopHUDPriority);
        }

        scfont_sqput(21, 1, 9, 0, 12, 6, 1, 4, TopHUDPriority);
        scfont_sqput(26, 1, 137, 0, 12, 6, 1, 4, TopHUDPriority);
        scfont_sqput(22, 4, 9, 0, 3, 18, 4, 1, TopHUDPriority);
    }
}

void bcounter_write() {
    if (!No_Trans) {
        scfont_put(21, 4, 0x8F, 2, 20, 6, TopHUDPriority);
        scfont_sqput(22, 2, 15, 2, math_counter_hi << 1, 6, 2, 3, TopHUDPriority);
        scfont_sqput(24, 2, 15, 2, math_counter_low << 1, 6, 2, 3, TopHUDPriority);
        scfont_put(26, 4, 15, 2, 20, 6, TopHUDPriority);
    }
}

void counter_flash(s8 Flash_Num) {
    flash_timer--;

    if (flash_timer < 0) {
        flash_timer = flash_timer_tbl[Flash_Num];
        counter_color = flash_color_tbl[flash_col];
        flash_col++;

        if (flash_col == 4) {
            flash_col = 0;
        }
    }
}

void bcount_cont_init() {
    Counter_hi = 50;
    hoji_counter = HOJI_COUNTER_MAX;
    Counter_low = hoji_counter;
    round_timer = Counter_hi;
    math_counter_hi = 5;
    math_counter_low = 0;
    bcounter_write();
    Time_Stop = 0;
}

static bool bcount_early_check(void) {
    if (Break_Into != 0) {
        return true;
    }
    if (sa_stop_check() != 0) {
        return true;
    }
    if (Time_Stop != 0) {
        return true;
    }
    if (Allow_a_battle_f == 0) {
        return true;
    }
    return false;
}

void bcount_cont_main() {
    if (bcount_early_check()) {
        return;
    }

#if DEBUG
    if (debug_config.time_stop) {
        return;
    }
#endif

    if (!EXE_flag && !Game_pause) {
        bcounter_control();
    }
}

void bcounter_control() {
    if (Counter_hi == 0) {
        return;
    }

    if (Counter_low != 0) {
        Counter_low -= 1;
        return;
    }

    hoji_counter = HOJI_COUNTER_MAX;
    Counter_low = hoji_counter;
    Counter_hi -= 1;
    round_timer = Counter_hi;
    math_counter_hi = Counter_hi;
    math_counter_hi /= 10;
    math_counter_low = Counter_hi - (math_counter_hi * 10);

    if (Counter_hi == 0) {
        math_counter_hi = math_counter_low = 0;
        Allow_a_battle_f = 0;
        Time_Over = true;
    }
}

s16 bcounter_down(u8 kind) {
    if (Counter_hi == 0) {
        math_counter_hi = math_counter_low = 0;
        return 0;
    }

    Counter_hi -= 1;

    if (kind) {
        Counter_hi = 0;
    }

    math_counter_hi = Counter_hi;
    math_counter_hi /= 10;
    math_counter_low = Counter_hi - (math_counter_hi * 10);

    if (Counter_hi == 0) {
        math_counter_hi = math_counter_low = 0;
    }

    return Counter_hi;
}
