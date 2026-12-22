#pragma increment_block_number "gc-eu:64 gc-eu-mq:64 gc-jp:64 gc-jp-ce:64 gc-jp-mq:64 gc-us:64 gc-us-mq:64 ique-cn:64" \
                               "ntsc-1.0:80 ntsc-1.1:80 ntsc-1.2:80 pal-1.0:80 pal-1.1:80"

#include "libu64/debug.h"
#include "pause_manager.h"
#include "letterbox.h"
#include "printf.h"
#include "regs.h"
#include "terminal.h"
#include "translation.h"
#include "play_state.h"

void (*sPauseScreenUpdateFunc)(PlayState* play);
void (*sPauseScreenDrawFunc)(PlayState* play);
f32 gBossMarkScale;
u32 D_8016139C;
PauseMapMarksData* gLoadedPauseMarkDataTable;

extern void PauseScreen_Update(PlayState* play);
extern void PauseScreen_Draw(PlayState* play);

void PauseScreenCall_LoadPlayer(void) {
    PauseOverlay* playerActorOvl = &gPauseOverlayTable[PAUSE_OVL_PLAYER_ACTOR];

    if (gPauseOverlayCur != playerActorOvl) {
        if (gPauseOverlayCur != NULL) {
            PRINTF_COLOR_GREEN();
            PRINTF(T("カレイド領域 強制排除\n", "Pause area forced exclusion\n"));
            PRINTF_RST();

            PauseManager_ClearOvl(gPauseOverlayCur);
        }

        PRINTF_COLOR_GREEN();
        PRINTF(T("プレイヤーアクター搬入\n", "Player actor import\n"));
        PRINTF_RST();

        PauseManager_LoadOvl(playerActorOvl);
    }
}

void PauseScreenCall_Init(PlayState* play) {
    PRINTF(T("カレイド・スコープ入れ替え コンストラクト \n", "Pause screen replacement construction\n"));

    sPauseScreenUpdateFunc = PauseManager_GetRamAddr(PauseScreen_Update);
    sPauseScreenDrawFunc = PauseManager_GetRamAddr(PauseScreen_Draw);

    LOG_ADDRESS("pause_screen_move", PauseScreen_Update, "../z_pause_screen_call.c", 98);
    LOG_ADDRESS("pause_screen_move_func", sPauseScreenUpdateFunc, "../z_pause_screen_call.c", 99);
    LOG_ADDRESS("pause_screen_draw", PauseScreen_Draw, "../z_pause_screen_call.c", 100);
    LOG_ADDRESS("pause_screen_draw_func", sPauseScreenDrawFunc, "../z_pause_screen_call.c", 101);

    PauseSetup_Init(play);
}

void PauseScreenCall_Destroy(PlayState* play) {
    PRINTF(T("カレイド・スコープ入れ替え デストラクト \n", "Pause screen replacement destruction\n"));

    PauseSetup_Destroy(play);
}

void PauseScreenCall_Update(PlayState* play) {
    PauseOverlay* pauseScreenOvl = &gPauseOverlayTable[PAUSE_OVL_PAUSE_SCREEN];
    PauseContext* pauseCtx = &play->pauseCtx;

    if (IS_PAUSED(&play->pauseCtx)) {
        if (pauseCtx->state == PAUSE_STATE_WAIT_LETTERBOX) {
            if (Letterbox_GetSize() == 0) {
#if DEBUG_FEATURES
                R_HREG_MODE = HREG_MODE_UCODE_DISAS;
                R_UCODE_DISAS_LOG_MODE = 3;
#endif

                R_PAUSE_BG_PRERENDER_STATE = PAUSE_BG_PRERENDER_SETUP;
                pauseCtx->mainState = PAUSE_MAIN_STATE_IDLE;
                pauseCtx->savePromptState = PAUSE_SAVE_PROMPT_STATE_APPEARING;
                pauseCtx->state = (pauseCtx->state & 0xFFFF) + 1; // PAUSE_STATE_WAIT_BG_PRERENDER
            }
        } else if (pauseCtx->state == PAUSE_STATE_GAME_OVER_START) {
#if DEBUG_FEATURES
            R_HREG_MODE = HREG_MODE_UCODE_DISAS;
            R_UCODE_DISAS_LOG_MODE = 3;
#endif

            R_PAUSE_BG_PRERENDER_STATE = PAUSE_BG_PRERENDER_SETUP;
            pauseCtx->mainState = PAUSE_MAIN_STATE_IDLE;
            pauseCtx->savePromptState = PAUSE_SAVE_PROMPT_STATE_APPEARING; // copied from pause menu, not needed here
            pauseCtx->state = (pauseCtx->state & 0xFFFF) + 1;              // PAUSE_STATE_GAME_OVER_WAIT_BG_PRERENDER
        } else if ((pauseCtx->state == PAUSE_STATE_WAIT_BG_PRERENDER) ||
                   (pauseCtx->state == PAUSE_STATE_GAME_OVER_WAIT_BG_PRERENDER)) {
            PRINTF("PR_KAREIDOSCOPE_MODE=%d\n", R_PAUSE_BG_PRERENDER_STATE);

            if (R_PAUSE_BG_PRERENDER_STATE >= PAUSE_BG_PRERENDER_READY) {
                pauseCtx->state++; // PAUSE_STATE_INIT or PAUSE_STATE_GAME_OVER_INIT
            }
        } else if (pauseCtx->state != PAUSE_STATE_OFF) {
            if (gPauseOverlayCur != pauseScreenOvl) {
                if (gPauseOverlayCur != NULL) {
                    PRINTF_COLOR_GREEN();
                    PRINTF(T("カレイド領域 プレイヤー 強制排除\n", "Pause area Player Forced Elimination\n"));
                    PRINTF_RST();

                    PauseManager_ClearOvl(gPauseOverlayCur);
                }

                PRINTF_COLOR_GREEN();
                PRINTF(T("カレイド領域 カレイドスコープ搬入\n", "Pause area Pause screen loading\n"));
                PRINTF_RST();

                PauseManager_LoadOvl(pauseScreenOvl);
            }

            if (gPauseOverlayCur == pauseScreenOvl) {
                sPauseScreenUpdateFunc(play);

                if (!IS_PAUSED(&play->pauseCtx)) {
                    PRINTF_COLOR_GREEN();
                    PRINTF(T("カレイド領域 カレイドスコープ排出\n", "Pause area Pause screen Emission\n"));
                    PRINTF_RST();

                    PauseManager_ClearOvl(pauseScreenOvl);
                    PauseScreenCall_LoadPlayer();
                }
            }
        }
    }
}

void PauseScreenCall_Draw(PlayState* play) {
    PauseOverlay* pauseScreenOvl = &gPauseOverlayTable[PAUSE_OVL_PAUSE_SCREEN];

    if (R_PAUSE_BG_PRERENDER_STATE >= PAUSE_BG_PRERENDER_READY) {
        if (((play->pauseCtx.state >= PAUSE_STATE_OPENING_1) && (play->pauseCtx.state <= PAUSE_STATE_SAVE_PROMPT)) ||
            ((play->pauseCtx.state >= PAUSE_STATE_GAME_OVER_SHOW_MESSAGE) &&
             (play->pauseCtx.state <= PAUSE_STATE_CLOSING))) {
            if (gPauseOverlayCur == pauseScreenOvl) {
                sPauseScreenDrawFunc(play);
            }
        }
    }
}
