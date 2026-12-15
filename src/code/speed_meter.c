#pragma increment_block_number "gc-eu:0 gc-eu-mq:0 gc-jp:0 gc-jp-ce:0 gc-jp-mq:0 gc-us:0 gc-us-mq:0 ntsc-1.2:0" \
                               "pal-1.0:0 pal-1.1:0"
#include "libc64/malloc.h"
#include "attributes.h"
#include "libu64/debug.h"
#include "array_count.h"
#include "gfx.h"
#include "perf.h"
#include "printf.h"
#include "regs.h"
#include "speed_meter.h"
#include "stack_pad.h"
#include "terminal.h"
#include "zelda_arena.h"
#include "game.h"
#include "view.h"

/**
 * How much time the audio update on the audio thread (`AudioThread_Update`) took in total, between scheduling the last
 * two graphics tasks.
 */
volatile OSTime gAudioThreadUpdateTimeTotalPerGfxTask;

/**
 * How much time elapsed between scheduling the previous graphics task and the current one being ready (the previous
 * task not necessarily being finished yet), without the amount of time spent on the audio update in the audio thread.
 */
volatile OSTime gGfxTaskSentToNextReadyMinusAudioThreadUpdateTime;

/**
 * How much time the RSP ran audio tasks for over the course of `gGraphUpdatePeriod`.
 */
volatile OSTime gRSPAudioTimeTotal;

/**
 * How much time the RSP ran graphics tasks for over the course of `gGraphUpdatePeriod`.
 * Typically the RSP runs 1 graphics task per `Graph_Update` cycle, but may run 0 (see `Graph_Update`).
 */
volatile OSTime gRSPGfxTimeTotal;

/**
 * How much time the RDP ran for over the course of `gGraphUpdatePeriod`.
 */
volatile OSTime gRDPTimeTotal;

/**
 * How much time elapsed between the last two `Graph_Update` ending.
 * This is expected to be at least the duration of a single frame, since it includes the time spent waiting on the
 * graphics task to be done.
 */
volatile OSTime gGraphUpdatePeriod;

/**
 * The time at which the audio thread audio update started.
 */
volatile OSTime gAudioThreadUpdateTimeStart;

// Accumulator for `gAudioThreadUpdateTimeStart`
volatile OSTime gAudioThreadUpdateTimeAcc;

// Accumulator for `gRSPAudioTimeTotal`
volatile OSTime gRSPAudioTimeAcc;

// Accumulator for `gRSPGfxTimeTotal`.
volatile OSTime gRSPGfxTimeAcc;

volatile OSTime gRSPOtherTimeAcc;
volatile OSTime D_8016A578;

// Accumulator for `gRDPTimeTotal`
volatile OSTime gRDPTimeAcc;

typedef struct SpeedMeterTimeEntry {
    /* 0x00 */ volatile OSTime* time;
    /* 0x04 */ u8 x;
    /* 0x05 */ u8 y;
    /* 0x06 */ u16 color;
} SpeedMeterTimeEntry; // size = 0x08

#if PERF_SHOW_SPEED_METER
// Fine-grained breakdown of the main thread, filled in by Play_Main and its callees.
volatile OSTime gPerfPlayUpdateTime;
volatile OSTime gPerfPlayDrawTime;
volatile OSTime gPerfActorUpdateTime;
volatile OSTime gPerfActorDrawTime;
volatile OSTime gPerfEnvUpdateTime;
// Sub-breakdown of gPerfActorDrawTime.
volatile OSTime gPerfActorLoopDrawTime;
volatile OSTime gPerfEffectDrawTime;
volatile OSTime gPerfEffectSsDrawTime;
volatile OSTime gPerfEnvRainDrawTime;
// Sub-breakdown of the audio thread update (red bar).
volatile OSTime gPerfAudioSeqTime;
volatile OSTime gPerfAudioSynthTime;
volatile OSTime gPerfAudioLoadTime;
volatile OSTime gPerfAudioCmdTime;
volatile OSTime gPerfAudioNoteTime;
volatile OSTime gPerfAudioSeqScriptTime;
volatile OSTime gPerfAudioSeqNotesTime;
volatile OSTime gPerfAudioSeqTimeAcc;
volatile OSTime gPerfAudioSynthTimeAcc;
volatile OSTime gPerfAudioLoadTimeAcc;
volatile OSTime gPerfAudioCmdTimeAcc;
volatile OSTime gPerfAudioNoteTimeAcc;
volatile OSTime gPerfAudioSeqScriptTimeAcc;
volatile OSTime gPerfAudioSeqNotesTimeAcc;
volatile OSTime gPerfFileSelectUpdateTime;
volatile OSTime gPerfFileSelectDrawTime;
volatile OSTime gPerfFileSelectWindowVtxTime;
volatile OSTime gPerfFileSelectWindowContentVtxTime;
volatile OSTime gPerfFileSelectWindowContentsTime;
#endif

SpeedMeterTimeEntry* sSpeedMeterTimeEntryPtr;

SpeedMeterTimeEntry sSpeedMeterTimeEntryArray[] = {
#if !PERF_SHOW_SPEED_METER
    // Vanilla SpeedMeter bars, kept for non-profiling builds.
    { &gAudioThreadUpdateTimeTotalPerGfxTask, 0, 0, GPACK_RGBA5551(255, 0, 0, 1) },
    { &gGfxTaskSentToNextReadyMinusAudioThreadUpdateTime, 0, 2, GPACK_RGBA5551(255, 255, 0, 1) },
    { &gRSPAudioTimeTotal, 0, 4, GPACK_RGBA5551(0, 0, 255, 1) },
    { &gRSPGfxTimeTotal, 0, 6, GPACK_RGBA5551(255, 128, 128, 1) },
    { &gRDPTimeTotal, 0, 8, GPACK_RGBA5551(0, 255, 0, 1) },
    { &gGraphUpdatePeriod, 0, 10, GPACK_RGBA5551(255, 0, 255, 1) },
#else
    // Profiling bars. The y spacing is 6 px (rather than the vanilla 2 px) so
    // that the 3x5 index number drawn to the left of each bar does not overlap
    // its neighbours. The index (array position) is drawn next to the bar, so
    // the bars can be told apart even when their colours are hard to
    // distinguish. See include/perf.h for the full index -> colour map.
    { &gAudioThreadUpdateTimeTotalPerGfxTask, 0, 0, GPACK_RGBA5551(255, 0, 0, 1) },
    { &gGfxTaskSentToNextReadyMinusAudioThreadUpdateTime, 0, 6, GPACK_RGBA5551(255, 255, 0, 1) },
    // RSP audio remains measured but hidden; RSP graphics and RDP are shown
    // near the end of the bar list to keep these existing indices stable.
    { &gGraphUpdatePeriod, 0, 12, GPACK_RGBA5551(255, 0, 255, 1) },
    // Main-thread breakdown (cyan = Play_Update, orange = Play_Draw,
    // white = Actor_UpdateAll, purple = Actor_DrawAll, teal = Environment_Update)
    { &gPerfPlayUpdateTime, 0, 18, GPACK_RGBA5551(0, 255, 255, 1) },
    { &gPerfPlayDrawTime, 0, 24, GPACK_RGBA5551(255, 160, 0, 1) },
    { &gPerfActorUpdateTime, 0, 30, GPACK_RGBA5551(255, 255, 255, 1) },
    { &gPerfActorDrawTime, 0, 36, GPACK_RGBA5551(160, 0, 255, 1) },
    { &gPerfEnvUpdateTime, 0, 42, GPACK_RGBA5551(0, 255, 128, 1) },
    // Sub-breakdown of purple (Actor_DrawAll)
    { &gPerfActorLoopDrawTime, 0, 48, GPACK_RGBA5551(200, 100, 255, 1) },
    { &gPerfEffectDrawTime, 0, 54, GPACK_RGBA5551(0, 150, 255, 1) },
    { &gPerfEffectSsDrawTime, 0, 60, GPACK_RGBA5551(255, 210, 120, 1) },
    // Environment rain draw
    { &gPerfEnvRainDrawTime, 0, 66, GPACK_RGBA5551(128, 128, 255, 1) },
    // Sub-breakdown of the audio thread update (red)
    { &gPerfAudioSeqTime, 0, 72, GPACK_RGBA5551(255, 80, 80, 1) },
    { &gPerfAudioSynthTime, 0, 78, GPACK_RGBA5551(80, 255, 80, 1) },
    { &gPerfAudioLoadTime, 0, 84, GPACK_RGBA5551(80, 160, 255, 1) },
    { &gPerfAudioCmdTime, 0, 90, GPACK_RGBA5551(255, 255, 120, 1) },
    // Note synthesis within mint
    { &gPerfAudioNoteTime, 0, 96, GPACK_RGBA5551(255, 140, 200, 1) },
    // Breakdown of salmon (sequence processing)
    { &gPerfAudioSeqScriptTime, 0, 102, GPACK_RGBA5551(255, 120, 0, 1) },
    { &gPerfAudioSeqNotesTime, 0, 108, GPACK_RGBA5551(180, 255, 0, 1) },
    // Graphics task timings and file-select main-thread breakdown.
    { &gRSPGfxTimeTotal, 0, 114, GPACK_RGBA5551(255, 128, 128, 1) },
    { &gRDPTimeTotal, 0, 120, GPACK_RGBA5551(0, 255, 0, 1) },
    { &gPerfFileSelectUpdateTime, 0, 126, GPACK_RGBA5551(80, 160, 255, 1) },
    { &gPerfFileSelectDrawTime, 0, 132, GPACK_RGBA5551(255, 160, 0, 1) },
    { &gPerfFileSelectWindowVtxTime, 0, 138, GPACK_RGBA5551(180, 140, 255, 1) },
    { &gPerfFileSelectWindowContentVtxTime, 0, 144, GPACK_RGBA5551(255, 120, 200, 1) },
    { &gPerfFileSelectWindowContentsTime, 0, 150, GPACK_RGBA5551(255, 220, 80, 1) },
#endif
};

typedef struct SpeedMeterAllocEntry {
    /* 0x00 */ s32 maxval;
    /* 0x04 */ s32 val;
    /* 0x08 */ u16 backColor;
    /* 0x0A */ u16 foreColor;
    /* 0x0C */ s32 ulx;
    /* 0x10 */ s32 lrx;
    /* 0x14 */ s32 uly;
    /* 0x18 */ s32 lry;
} SpeedMeterAllocEntry; // size = 0x1C

#define gDrawRect(gfx, color, ulx, uly, lrx, lry)      \
    gDPPipeSync(gfx);                                  \
    gDPSetFillColor(gfx, ((color) << 16) | (color));   \
    gDPFillRectangle(gfx, (ulx), (uly), (lrx), (lry)); \
    gDPPipeSync(gfx)

#if PERF_SHOW_SPEED_METER
/**
 * 3x5 digit glyphs used for the profiling bar index labels. Each row is a
 * bitfield of the three columns, with bit 2 = leftmost column.
 */
static const u8 sSpeedMeterDigitRows[10][5] = {
    { 7, 5, 5, 5, 7 }, // 0
    { 2, 2, 2, 2, 2 }, // 1
    { 7, 1, 7, 4, 7 }, // 2
    { 7, 1, 7, 1, 7 }, // 3
    { 5, 5, 7, 1, 1 }, // 4
    { 7, 4, 7, 1, 7 }, // 5
    { 7, 4, 7, 5, 7 }, // 6
    { 7, 1, 1, 1, 1 }, // 7
    { 7, 5, 7, 5, 7 }, // 8
    { 7, 5, 7, 1, 7 }, // 9
};

/**
 * Draw `value` (0..99) at (`x`, `y`) using the 3x5 glyphs above. The fill
 * colour must already be set. Contiguous lit pixels in a row are emitted as a
 * single fill rectangle to keep the display list small.
 */
static void SpeedMeter_DrawIndexDigits(Gfx** gfxP, s32 x, s32 y, s32 value) {
    Gfx* gfx = *gfxP;
    s32 digits[2];
    s32 numDigits;
    s32 d;

    if (value >= 10) {
        digits[0] = value / 10;
        digits[1] = value % 10;
        numDigits = 2;
    } else {
        digits[0] = value;
        numDigits = 1;
    }

    for (d = 0; d < numDigits; d++) {
        s32 digitX = x + d * 4;
        s32 row;

        for (row = 0; row < 5; row++) {
            u8 bits = sSpeedMeterDigitRows[digits[d]][row];
            s32 col = 0;

            while (col < 3) {
                if (bits & (4 >> col)) {
                    s32 start = col;

                    while (col < 3 && (bits & (4 >> col))) {
                        col++;
                    }
                    gDPFillRectangle(gfx++, digitX + start, y + row, digitX + col - 1, y + row);
                } else {
                    col++;
                }
            }
        }
    }

    *gfxP = gfx;
}
#endif

void SpeedMeter_InitImpl(SpeedMeter* this, u32 x, u32 y) {
    LOG_UTILS_CHECK_NULL_POINTER("this", this, "../speed_meter.c", 181);
    this->x = x;
    this->y = y;
}

void SpeedMeter_Init(SpeedMeter* this) {
    SpeedMeter_InitImpl(this, 32, 22);
}

void SpeedMeter_Destroy(UNUSED SpeedMeter* this) {
}

void SpeedMeter_DrawTimeEntries(SpeedMeter* this, GraphicsContext* gfxCtx) {
    STACK_PADS(s32, 2);
    u32 baseX = 32;
    s32 width;
    s32 i;
    s32 uly;
    s32 lry;
    View view;
    STACK_PADS(s32, 3);
    Gfx* gfx;

    uly = this->y;
    lry = this->y + 2;

    OPEN_DISPS(gfxCtx, "../speed_meter.c", 225);

    /*! @bug if gIrqMgrRetraceTime is 0, CLOSE_DISPS will never be reached */
    if (gIrqMgrRetraceTime == 0) {
        return;
    }

    sSpeedMeterTimeEntryPtr = &sSpeedMeterTimeEntryArray[0];
    for (i = 0; i < ARRAY_COUNT(sSpeedMeterTimeEntryArray); i++) {
        width = ((f64)*sSpeedMeterTimeEntryPtr->time / gIrqMgrRetraceTime) * 64.0;
        sSpeedMeterTimeEntryPtr->x = baseX + width;
        sSpeedMeterTimeEntryPtr++;
    }

    View_Init(&view, gfxCtx);
    view.flags = VIEW_VIEWPORT | VIEW_PROJECTION_ORTHO;

    SET_FULLSCREEN_VIEWPORT(&view);

    gfx = OVERLAY_DISP;
    View_ApplyTo(&view, VIEW_ALL, &gfx);

    gDPPipeSync(gfx++);
    gDPSetOtherMode(gfx++,
                    G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_CONV | G_TF_POINT | G_TT_NONE | G_TL_TILE |
                        G_TD_CLAMP | G_TP_NONE | G_CYC_FILL | G_PM_NPRIMITIVE,
                    G_AC_NONE | G_ZS_PIXEL | G_RM_NOOP | G_RM_NOOP2);

    gDrawRect(gfx++, GPACK_RGBA5551(0, 0, 255, 1), baseX + 64 * 0, uly, baseX + 64 * 1, lry);
    gDrawRect(gfx++, GPACK_RGBA5551(0, 255, 0, 1), baseX + 64 * 1, uly, baseX + 64 * 2, lry);
    gDrawRect(gfx++, GPACK_RGBA5551(255, 0, 0, 1), baseX + 64 * 2, uly, baseX + 64 * 3, lry);
    gDrawRect(gfx++, GPACK_RGBA5551(255, 0, 255, 1), baseX + 64 * 3, uly, baseX + 64 * 4, lry);

    sSpeedMeterTimeEntryPtr = &sSpeedMeterTimeEntryArray[0];
    for (i = 0; i < ARRAY_COUNT(sSpeedMeterTimeEntryArray); i++) {
        gDrawRect(gfx++, sSpeedMeterTimeEntryPtr->color, baseX, lry + sSpeedMeterTimeEntryPtr->y,
                  sSpeedMeterTimeEntryPtr->x, lry + sSpeedMeterTimeEntryPtr->y + 1);
        sSpeedMeterTimeEntryPtr++;
    }

#if PERF_SHOW_SPEED_METER
    // Draw the array index of every bar to its left, so bars stay identifiable
    // even when their colours are hard to tell apart. Black backing rectangles
    // are emitted in one batch, then all the white digits, to keep the number
    // of fill-colour changes (and thus display list commands) small.
    gDPPipeSync(gfx++);
    gDPSetFillColor(gfx++, (GPACK_RGBA5551(0, 0, 0, 1) << 16) | GPACK_RGBA5551(0, 0, 0, 1));
    for (i = 0; i < ARRAY_COUNT(sSpeedMeterTimeEntryArray); i++) {
        s32 labelY = lry + sSpeedMeterTimeEntryArray[i].y;

        gDPFillRectangle(gfx++, baseX - 14, labelY, baseX - 4, labelY + 4);
    }

    gDPPipeSync(gfx++);
    gDPSetFillColor(gfx++, (GPACK_RGBA5551(255, 255, 255, 1) << 16) | GPACK_RGBA5551(255, 255, 255, 1));
    for (i = 0; i < ARRAY_COUNT(sSpeedMeterTimeEntryArray); i++) {
        s32 labelY = lry + sSpeedMeterTimeEntryArray[i].y;
        s32 labelX = (i >= 10) ? baseX - 14 : baseX - 10;

        SpeedMeter_DrawIndexDigits(&gfx, labelX, labelY, i);
    }
#endif

    gDPPipeSync(gfx++);

    OVERLAY_DISP = gfx;

    CLOSE_DISPS(gfxCtx, "../speed_meter.c", 276);
}

void SpeedMeter_InitAllocEntry(SpeedMeterAllocEntry* this, u32 maxval, u32 val, u16 backColor, u16 foreColor, u32 ulx,
                               u32 lrx, u32 uly, u32 lry) {
    this->maxval = maxval;
    this->val = val;
    this->backColor = backColor;
    this->foreColor = foreColor;
    this->ulx = ulx;
    this->lrx = lrx;
    this->uly = uly;
    this->lry = lry;
}

void SpeedMeter_DrawAllocEntry(SpeedMeterAllocEntry* this, GraphicsContext* gfxCtx) {
    s32 usedOff;
    View view;
    Gfx* gfx;

    if (this->maxval == 0) {
        PRINTF_COLOR_RED();
        LOG_NUM("this->maxval", this->maxval, "../speed_meter.c", 313);
        PRINTF_RST();
    } else {
        OPEN_DISPS(gfxCtx, "../speed_meter.c", 318);

        View_Init(&view, gfxCtx);
        view.flags = VIEW_VIEWPORT | VIEW_PROJECTION_ORTHO;

        SET_FULLSCREEN_VIEWPORT(&view);

        gfx = OVERLAY_DISP;
        View_ApplyTo(&view, VIEW_ALL, &gfx);

        gDPPipeSync(gfx++);
        gDPSetOtherMode(gfx++,
                        G_AD_PATTERN | G_CD_MAGICSQ | G_CK_NONE | G_TC_CONV | G_TF_POINT | G_TT_NONE | G_TL_TILE |
                            G_TD_CLAMP | G_TP_NONE | G_CYC_FILL | G_PM_NPRIMITIVE,
                        G_AC_NONE | G_ZS_PIXEL | G_RM_NOOP | G_RM_NOOP2);

        usedOff = ((this->lrx - this->ulx) * this->val) / this->maxval + this->ulx;
        gDrawRect(gfx++, this->backColor, usedOff, this->uly, this->lrx, this->lry);
        gDrawRect(gfx++, this->foreColor, this->ulx, this->uly, usedOff, this->lry);

        gDPPipeSync(gfx++);

        OVERLAY_DISP = gfx;
        CLOSE_DISPS(gfxCtx, "../speed_meter.c", 339);
    }
}

void SpeedMeter_DrawAllocEntries(UNUSED SpeedMeter* meter, GraphicsContext* gfxCtx, GameState* state) {
    STACK_PADS(s32, 2);
    u32 ulx = 30;
    u32 lrx = 290;
    SpeedMeterAllocEntry entry;
    TwoHeadArena* tha;
    s32 y;
    TwoHeadGfxArena* thga;
    u32 zeldaFreeMax;
    u32 zeldaFree;
    u32 zeldaAlloc;
    s32 sysFreeMax;
    s32 sysFree;
    s32 sysAlloc;

    y = 212;
    if (R_ENABLE_ARENA_DBG > 2) {
        if (ZeldaArena_IsInitialized()) {
            ZeldaArena_GetSizes(&zeldaFreeMax, &zeldaFree, &zeldaAlloc);
            SpeedMeter_InitAllocEntry(&entry, zeldaFree + zeldaAlloc, zeldaAlloc, GPACK_RGBA5551(0, 0, 255, 1),
                                      GPACK_RGBA5551(255, 255, 255, 1), ulx, lrx, y, y + 1);
            SpeedMeter_DrawAllocEntry(&entry, gfxCtx);
            y++;
            y++;
        }
    }

    if (R_ENABLE_ARENA_DBG > 1) {
        SystemArena_GetSizes((u32*)&sysFreeMax, (u32*)&sysFree, (u32*)&sysAlloc);
        SpeedMeter_InitAllocEntry(&entry, sysFree + sysAlloc - state->tha.size, sysAlloc - state->tha.size,
                                  GPACK_RGBA5551(0, 0, 255, 1), GPACK_RGBA5551(255, 128, 128, 1), ulx, lrx, y, y);
        SpeedMeter_DrawAllocEntry(&entry, gfxCtx);
        y++;
    }

    tha = &state->tha;
    SpeedMeter_InitAllocEntry(&entry, tha->size, tha->size - THA_GetRemaining(tha), GPACK_RGBA5551(0, 0, 255, 1),
                              GPACK_RGBA5551(0, 255, 0, 1), ulx, lrx, y, y);
    SpeedMeter_DrawAllocEntry(&entry, gfxCtx);
    y++;

    thga = &gfxCtx->polyOpa;
    SpeedMeter_InitAllocEntry(&entry, thga->size, thga->size - THGA_GetRemaining(thga), GPACK_RGBA5551(0, 0, 255, 1),
                              GPACK_RGBA5551(255, 0, 255, 1), ulx, lrx, y, y);
    SpeedMeter_DrawAllocEntry(&entry, gfxCtx);
    y++;

    thga = &gfxCtx->polyXlu;
    SpeedMeter_InitAllocEntry(&entry, thga->size, thga->size - THGA_GetRemaining(thga), GPACK_RGBA5551(0, 0, 255, 1),
                              GPACK_RGBA5551(255, 255, 0, 1), ulx, lrx, y, y);
    SpeedMeter_DrawAllocEntry(&entry, gfxCtx);
    y++;

    thga = &gfxCtx->overlay;
    SpeedMeter_InitAllocEntry(&entry, thga->size, thga->size - THGA_GetRemaining(thga), GPACK_RGBA5551(0, 0, 255, 1),
                              GPACK_RGBA5551(255, 0, 0, 1), ulx, lrx, y, y);
    SpeedMeter_DrawAllocEntry(&entry, gfxCtx);
    y++;
}
