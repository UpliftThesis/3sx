/**
 * @file flash_lp.c
 * Flash Lamp
 */

#include "sf33rd/Source/Game/ui/flash_lp.h"
#include "common.h"
#include "sf33rd/Source/Game/engine/workuser.h"
#include "sf33rd/Source/Game/system/sysdir.h"
#include "sf33rd/Source/Game/system/work_sys.h"
#include "sf33rd/Source/Game/ui/sc_data.h"
#include "sf33rd/Source/Game/ui/sc_sub.h"

const u8 Lamp_Flash_Data[2][2] = { { 0x07, 0x6F }, { 0x1E, 0x03 } };

static void flash_lamp_case_1_body(void)
{
    if (--Lamp_Timer == 0) {
        if (++Lamp_Index > 1) {
            Lamp_Index = 0;
        }
        Lamp_Color = Lamp_Flash_Data[Lamp_Index][0];
        Lamp_Timer = Lamp_Flash_Data[Lamp_Index][1];
    }
}

static void flash_lamp_update_switch(void)
{
    if (!Game_pause) {
        switch (Lamp_No) {
        case 0:
            Lamp_No = 1;
            Lamp_Index = 1;
            Lamp_Timer = 1;
            flash_lamp_case_1_body();
            break;

        case 1:
            flash_lamp_case_1_body();
            break;
        }
    }
}

static void flash_lamp_render_loop(void)
{
    u8 ix;
    u8 mark;
    u8 color;

    for (ix = 0; ix <= save_w[Present_Mode].Battle_Number[Play_Type]; ix++) {
        mark = flash_win_type[0][ix];

        if (flash_win_type[0][ix] == 0) {
            color = 7;
        } else {
            color = Lamp_Color;
        }

        if (flash_win_type[0][ix] == sync_win_type[0][ix]) {
            scfont_sqput(vmark_tbl[ix], 4, color, 0, mark * 2, 26, 2, 1, TopHUDPriority);
        }

        mark = flash_win_type[1][ix];

        if (flash_win_type[1][ix] == 0) {
            color = 7;
        } else {
            color = Lamp_Color;
        }

        if (flash_win_type[1][ix] == sync_win_type[1][ix]) {
            scfont_sqput(vmark_tbl[ix + 4], 4, color, 0, mark * 2, 26, 2, 1, TopHUDPriority);
        }
    }
}

void Flash_Lamp() {
    if (Mode_Type == MODE_NORMAL_TRAINING || Mode_Type == MODE_PARRY_TRAINING) {
        return;
    }

    if (omop_cockpit == 0) {
        return;
    }

    flash_lamp_update_switch();
    flash_lamp_render_loop();
}
