#include "gfx.h"
#include "attributes.h"
#include "gfx_setupdl.h"
#include "pre_non_maskable_interrupt_state.h"
#include "printf.h"
#include "regs.h"
#include "terminal.h"
#include "versions.h"
#include "vi_mode.h"

void PreNonMaskableInterrupt_StopGame(PreNonMaskableInterruptState* this) {
    this->state.running = false;
    this->state.init = NULL;
    this->state.size = 0;
}

void PreNonMaskableInterrupt_Update(PreNonMaskableInterruptState* this) {
    PRINTF(VT_COL(YELLOW, BLACK) "pre_non_maskable_interrupt_move\n" VT_RST);

    // Strings existing only in rodata
    if (0) {
        PRINTF("../z_pre_non_maskable_interrupt.c");
        PRINTF("(int)volume = %d\n");
    }

    if (this->timer == 0) {
#if OOT_VERSION < PAL_1_0
        osViSetYScale(1.0f);
        osViBlack(true);
#else
        ViConfig_UpdateVi(true);
#endif
        PreNonMaskableInterrupt_StopGame(this);
        return;
    }

    this->timer--;
}

void PreNonMaskableInterrupt_Draw(PreNonMaskableInterruptState* this) {
    GraphicsContext* gfxCtx = this->state.gfxCtx;

    PRINTF(VT_COL(YELLOW, BLACK) "pre_non_maskable_interrupt_draw\n" VT_RST);

    OPEN_DISPS(gfxCtx, "../z_pre_non_maskable_interrupt.c", 96);

    gSPSegment(POLY_OPA_DISP++, 0x00, NULL);
    Gfx_SetupFrame(gfxCtx, 0, 0, 0);
    Gfx_SetupDL_36Opa(gfxCtx);
    gDPSetFillColor(POLY_OPA_DISP++, (GPACK_RGBA5551(255, 255, 255, 1) << 16) | GPACK_RGBA5551(255, 255, 255, 1));
    gDPFillRectangle(POLY_OPA_DISP++, 0, this->timer + 100, SCREEN_WIDTH - 1, this->timer + 100);

    CLOSE_DISPS(gfxCtx, "../z_pre_non_maskable_interrupt.c", 112);
}

void PreNonMaskableInterrupt_Main(GameState* thisx) {
    PreNonMaskableInterruptState* this = (PreNonMaskableInterruptState*)thisx;

    PreNonMaskableInterrupt_Update(this);
    PreNonMaskableInterrupt_Draw(this);

    this->state.inPreNonMaskableInterruptState = true;
}

void PreNonMaskableInterrupt_Destroy(UNUSED GameState* thisx) {
}

void PreNonMaskableInterrupt_Init(GameState* thisx) {
    PreNonMaskableInterruptState* this = (PreNonMaskableInterruptState*)thisx;

    this->state.main = PreNonMaskableInterrupt_Main;
    this->state.destroy = PreNonMaskableInterrupt_Destroy;
    this->timer = 30;
    this->unk_A8 = 10;

    R_UPDATE_RATE = 1;
}
