#include "z_pause_screen.h"

#include "libu64/pad.h"
#include "regs.h"
#include "sfx.h"
#include "play_state.h"

static s16 sPausePromptCursorAlphaVals[] = { 100, 255 };

void PauseScreen_UpdatePrompt(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    Input* input = &play->state.input[0];
    s8 stickAdjX = input->rel.stick_x;
    s16 step;

    if (((pauseCtx->state == PAUSE_STATE_SAVE_PROMPT) &&
         (pauseCtx->savePromptState == PAUSE_SAVE_PROMPT_STATE_WAIT_CHOICE)) ||
        (pauseCtx->state == PAUSE_STATE_GAME_OVER_SAVE_PROMPT) ||
        (pauseCtx->state == PAUSE_STATE_GAME_OVER_CONTINUE_PROMPT)) {

        if ((pauseCtx->promptChoice == 0) && (stickAdjX >= 30)) {
            SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
            pauseCtx->promptChoice = 4;
        } else if ((pauseCtx->promptChoice != 0) && (stickAdjX <= -30)) {
            SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
            pauseCtx->promptChoice = 0;
        }

        step = ABS(R_PAUSE_PROMPT_CURSOR_ALPHA - sPausePromptCursorAlphaVals[R_PAUSE_PROMPT_CURSOR_ALPHA_STATE]) /
               R_PAUSE_PROMPT_CURSOR_ALPHA_TIMER;
        if (R_PAUSE_PROMPT_CURSOR_ALPHA >= sPausePromptCursorAlphaVals[R_PAUSE_PROMPT_CURSOR_ALPHA_STATE]) {
            R_PAUSE_PROMPT_CURSOR_ALPHA -= step;
        } else {
            R_PAUSE_PROMPT_CURSOR_ALPHA += step;
        }

        R_PAUSE_PROMPT_CURSOR_ALPHA_TIMER--;
        if (R_PAUSE_PROMPT_CURSOR_ALPHA_TIMER == 0) {
            R_PAUSE_PROMPT_CURSOR_ALPHA = sPausePromptCursorAlphaVals[R_PAUSE_PROMPT_CURSOR_ALPHA_STATE];
            R_PAUSE_PROMPT_CURSOR_ALPHA_TIMER =
                R_PAUSE_PROMPT_CURSOR_ALPHA_TIMER_BASE + R_PAUSE_PROMPT_CURSOR_ALPHA_STATE;
            R_PAUSE_PROMPT_CURSOR_ALPHA_STATE ^= 1;
        }
    }
}
