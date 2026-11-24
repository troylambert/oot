#include "file_select.h"
#include "file_select_state.h"

#include "array_count.h"
#include "audio.h"
#include "controller.h"
#include "gfx.h"
#include "message.h"
#include "sequence.h"
#include "sfx.h"
#include "stack_pad.h"
#include "versions.h"

typedef struct FileSelectMusicEntry {
    /* 0x00 */ const char* name;
    /* 0x04 */ u16 seqId;
} FileSelectMusicEntry;

static const FileSelectMusicEntry sMusicEntries[] = {
    // Ocarina songs
    { "Minuet of Forest", NA_BGM_OCA_MINUET },
    { "Bolero of Fire", NA_BGM_OCA_BOLERO },
    { "Serenade of Water", NA_BGM_OCA_SERENADE },
    { "Requiem of Spirit", NA_BGM_OCA_REQUIEM },
    { "Nocturne of Shadow", NA_BGM_OCA_NOCTURNE },
    { "Prelude of Light", NA_BGM_OCA_LIGHT },
    { "Saria's Song", NA_BGM_OCA_SARIA },
    { "Epona's Song", NA_BGM_OCA_EPONA },
    { "Zelda's Lullaby", NA_BGM_OCA_ZELDA },
    { "Sun's Song", NA_BGM_OCA_SUNS },
    { "Song of Time", NA_BGM_OCA_TIME },
    { "Song of Storms", NA_BGM_OCA_STORM },

    // Field and town themes
    { "Hyrule Field", NA_BGM_HYRULE_CS },
    { "Hyrule Field (Intro)", NA_BGM_FIELD_INIT },
    { "Hyrule Field (Morning)", NA_BGM_FIELD_MORNING },
    { "Kakariko Village (Adult)", NA_BGM_KAKARIKO_ADULT },
    { "Kakariko Village (Child)", NA_BGM_KAKARIKO_KID },
    { "Lost Woods", NA_BGM_SARIA_THEME },
    { "Kokiri Forest", NA_BGM_KOKIRI },
    { "Castle Market", NA_BGM_MARKET },
    { "Castle Courtyard", NA_BGM_COURTYARD },
    { "Lon Lon Ranch", NA_BGM_LONLON },
    { "Goron City", NA_BGM_GORON_CITY },
    { "Zora's Domain", NA_BGM_ZORA_DOMAIN },
    { "Gerudo Valley", NA_BGM_GERUDO_VALLEY },
    { "Temple of Time", NA_BGM_TEMPLE_OF_TIME },
    { "Fairy Fountain", NA_BGM_GREAT_FAIRY },
    { "Fairy Flying", NA_BGM_NAVI_OPENING },
    { "Windmill Hut", NA_BGM_WINDMILL },
    { "Deku Tree", NA_BGM_DEKU_TREE_CS },

    // Dungeons
    { "Inside the Deku Tree", NA_BGM_INSIDE_DEKU_TREE },
    { "Dodongo's Cavern", NA_BGM_DUNGEON },
    { "Jabu-Jabu's Belly", NA_BGM_JABU_JABU },
    { "Forest Temple", NA_BGM_FOREST_TEMPLE },
    { "Fire Temple", NA_BGM_FIRE_TEMPLE },
    { "Water Temple", NA_BGM_WATER_TEMPLE },
    { "Shadow Temple", NA_BGM_SHADOW_TEMPLE },
    { "Spirit Temple", NA_BGM_SPIRIT_TEMPLE },
    { "Ice Cavern", NA_BGM_ICE_CAVERN },
    { "Ganon's Tower", NA_BGM_GANON_TOWER },

    // Battle themes
    { "Battle", NA_BGM_ENEMY },
    { "Miniboss Battle", NA_BGM_MINI_BOSS },
    { "Boss Battle", NA_BGM_BOSS },
    { "Volvagia Battle", NA_BGM_FIRE_BOSS },
    { "Ganondorf Battle", NA_BGM_GANONDORF_BOSS },
    { "Ganon Battle", NA_BGM_GANON_BOSS },

    // Story and character themes
    { "Title Theme", NA_BGM_TITLE },
    { "Zelda's Theme", NA_BGM_ZELDA_THEME },
    { "Sheik's Theme", NA_BGM_SHEIK },
    { "Ingo's Theme", NA_BGM_INGO },
    { "Kotake & Koume", NA_BGM_KOTAKE_KOUME },
    { "Kaepora Gaebora", NA_BGM_OWL },
    { "Adult Link", NA_BGM_ADULT_LINK },
    { "Master Sword", NA_BGM_MASTER_SWORD },
    { "Ocarina of Time", NA_BGM_OCARINA_OF_TIME },
    { "Chamber of the Sages", NA_BGM_CHAMBER_OF_SAGES },
    { "Seal of Sages", NA_BGM_SEAL_OF_SAGES },
    { "Castle Escape", NA_BGM_ESCAPE },
    { "Castle Underground", NA_BGM_UNDERGROUND },
    { "Ganondorf Intro", NA_BGM_INTRO_GANON },
    { "Link's House", NA_BGM_LINK_HOUSE },

    // Minigames and shops
    { "Horse Race", NA_BGM_HORSE },
    { "Horse Race Goal", NA_BGM_HORSE_GOAL },
    { "Shooting Gallery", NA_BGM_MINI_GAME },
    { "Mini-Game", NA_BGM_TIMED_MINI_GAME },
    { "Shop", NA_BGM_SHOP },
    { "Potion Shop", NA_BGM_POTION_SHOP },

    // Fanfares and jingles
    { "Game Over", NA_BGM_GAME_OVER },
    { "Boss Defeated", NA_BGM_BOSS_CLEAR },
    { "Item Get", NA_BGM_ITEM_GET },
    { "Heart Container", NA_BGM_HEART_GET },
    { "Treasure Chest", NA_BGM_OPEN_TRE_BOX },
    { "Spiritual Stone", NA_BGM_SPIRITUAL_STONE },
    { "Heart Piece", NA_BGM_SMALL_ITEM_GET },
    { "Escape from Lon Lon", NA_BGM_EVENT_CLEAR },
    { "Learn a Song", NA_BGM_OCA_FAIRY_GET },
    { "Medallion Get", NA_BGM_MEDALLION_GET },
    { "Ganondorf Appears", NA_BGM_OPENING_GANON },
    { "Zelda Appears", NA_BGM_APPEAR },
    { "Door of Time", NA_BGM_DOOR_OF_TIME },
    { "Ganon's Bridge", NA_BGM_BRIDGE_TO_GANONS },

    // Credits
    { "Staff Credits 1", NA_BGM_STAFF_1 },
    { "Staff Credits 2", NA_BGM_STAFF_2 },
    { "Staff Credits 3", NA_BGM_STAFF_3 },
    { "Staff Credits 4", NA_BGM_STAFF_4 },
};

#define MUSIC_SONG_COUNT ARRAY_COUNT(sMusicEntries)

#define MUSIC_LEFT_X      (-104)
#define MUSIC_TITLE_X     (-104)
#define MUSIC_TITLE_Y     68
#define MUSIC_HINT_X      (-12)
#define MUSIC_FIRST_ROW_Y 42
#define MUSIC_ROW_PITCH   9
#define MUSIC_VISIBLE_ROWS 12

// Converts an ASCII character into an index into the file-select font buffer.
static u8 FileSelect_MusicCharIndex(char c) {
    if ((c >= 'A') && (c <= 'Z')) {
        return FILENAME_UPPERCASE(c);
    }
    if ((c >= 'a') && (c <= 'z')) {
        return FILENAME_LOWERCASE(c);
    }
    if ((c >= '0') && (c <= '9')) {
        return FILENAME_DIGIT(c);
    }
    return FILENAME_SPACE;
}

static void FileSelect_DrawMusicString(FileSelectState* this, const char* text, s16 x, s16 y, s16 glyphWidth,
                                       s16 glyphHeight, s16 advance, u8 red, u8 green, u8 blue, u8 alpha) {
    s16 length = 0;
    s16 i;
    s16 j;
    s16 count;
    Vtx* vtx;

    while (text[length] != '\0') {
        length++;
    }

    if (length <= 0) {
        return;
    }

    OPEN_DISPS(this->state.gfxCtx, "../z_file_music.c", __LINE__);

    vtx = GRAPH_ALLOC(this->state.gfxCtx, length * 4 * sizeof(Vtx));

    for (i = 0; i < length; i++) {
        Vtx* v = &vtx[i * 4];
        s16 x0 = x + (i * advance);
        s16 x1 = x0 + glyphWidth;

        v[0].v.ob[0] = v[2].v.ob[0] = x0;
        v[1].v.ob[0] = v[3].v.ob[0] = x1;

        v[0].v.ob[1] = v[1].v.ob[1] = y;
        v[2].v.ob[1] = v[3].v.ob[1] = y - glyphHeight;

        v[0].v.ob[2] = v[1].v.ob[2] = v[2].v.ob[2] = v[3].v.ob[2] = 0;
        v[0].v.flag = v[1].v.flag = v[2].v.flag = v[3].v.flag = 0;

        v[0].v.tc[0] = v[0].v.tc[1] = v[1].v.tc[1] = v[2].v.tc[0] = 0;
        v[1].v.tc[0] = v[3].v.tc[0] = 0x200;
        v[2].v.tc[1] = v[3].v.tc[1] = 0x200;

        v[0].v.cn[0] = v[1].v.cn[0] = v[2].v.cn[0] = v[3].v.cn[0] = 255;
        v[0].v.cn[1] = v[1].v.cn[1] = v[2].v.cn[1] = v[3].v.cn[1] = 255;
        v[0].v.cn[2] = v[1].v.cn[2] = v[2].v.cn[2] = v[3].v.cn[2] = 255;
        v[0].v.cn[3] = v[1].v.cn[3] = v[2].v.cn[3] = v[3].v.cn[3] = 255;
    }

    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineLERP(POLY_OPA_DISP++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, TEXEL0, 0,
                      PRIMITIVE, 0);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, red, green, blue, alpha);
    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

    // gSPVertex can load at most 32 vertices at once, i.e. 8 glyph quads.
    for (i = 0; i < length; i += 8) {
        count = length - i;
        if (count > 8) {
            count = 8;
        }

        gSPVertex(POLY_OPA_DISP++, &vtx[i * 4], count * 4, 0);

        for (j = 0; j < count; j++) {
            gDPLoadTextureBlock_4b(POLY_OPA_DISP++,
                                   this->font.fontBuf +
                                       FileSelect_MusicCharIndex(text[i + j]) * FONT_CHAR_TEX_SIZE,
                                   G_IM_FMT_I, 16, 16, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP,
                                   G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(POLY_OPA_DISP++, j * 4, j * 4 + 2, j * 4 + 3, j * 4 + 1, 0);
        }
    }

    CLOSE_DISPS(this->state.gfxCtx, "../z_file_music.c", __LINE__);
}

static void FileSelect_DrawMusicRowHighlight(FileSelectState* this, s16 y, u8 alpha) {
    Vtx* vtx = GRAPH_ALLOC(this->state.gfxCtx, 4 * sizeof(Vtx));

    OPEN_DISPS(this->state.gfxCtx, "../z_file_music.c", __LINE__);

    vtx[0].v.ob[0] = vtx[2].v.ob[0] = -108;
    vtx[1].v.ob[0] = vtx[3].v.ob[0] = 104;
    vtx[0].v.ob[1] = vtx[1].v.ob[1] = y + 1;
    vtx[2].v.ob[1] = vtx[3].v.ob[1] = y - 9;

    vtx[0].v.ob[2] = vtx[1].v.ob[2] = vtx[2].v.ob[2] = vtx[3].v.ob[2] = 0;
    vtx[0].v.flag = vtx[1].v.flag = vtx[2].v.flag = vtx[3].v.flag = 0;
    vtx[0].v.tc[0] = vtx[0].v.tc[1] = vtx[1].v.tc[0] = vtx[1].v.tc[1] = 0;
    vtx[2].v.tc[0] = vtx[2].v.tc[1] = vtx[3].v.tc[0] = vtx[3].v.tc[1] = 0;
    vtx[0].v.cn[0] = vtx[1].v.cn[0] = vtx[2].v.cn[0] = vtx[3].v.cn[0] = 255;
    vtx[0].v.cn[1] = vtx[1].v.cn[1] = vtx[2].v.cn[1] = vtx[3].v.cn[1] = 255;
    vtx[0].v.cn[2] = vtx[1].v.cn[2] = vtx[2].v.cn[2] = vtx[3].v.cn[2] = 255;
    vtx[0].v.cn[3] = vtx[1].v.cn[3] = vtx[2].v.cn[3] = vtx[3].v.cn[3] = 255;

    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 20, 90, 110, alpha);
    gSPVertex(POLY_OPA_DISP++, vtx, 4, 0);
    gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);

    CLOSE_DISPS(this->state.gfxCtx, "../z_file_music.c", __LINE__);
}

static void FileSelect_DrawMusicScrollArrow(FileSelectState* this, s16 x, s16 y, s16 direction, u8 alpha) {
    Vtx* vtx = GRAPH_ALLOC(this->state.gfxCtx, 3 * sizeof(Vtx));
    s16 i;

    OPEN_DISPS(this->state.gfxCtx, "../z_file_music.c", __LINE__);

    // direction > 0 points up, otherwise it points down.
    for (i = 0; i < 3; i++) {
        vtx[i].v.ob[0] = x + ((i == 1) ? 6 : (i == 2) ? 3 : 0);
        vtx[i].v.ob[1] = y + ((i == 2) ? (direction > 0 ? 5 : -5) : 0);
        vtx[i].v.ob[2] = 0;
        vtx[i].v.flag = 0;
        vtx[i].v.tc[0] = vtx[i].v.tc[1] = 0;
        vtx[i].v.cn[0] = vtx[i].v.cn[1] = vtx[i].v.cn[2] = vtx[i].v.cn[3] = 255;
    }

    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 160, 220, 230, alpha);
    gSPVertex(POLY_OPA_DISP++, vtx, 3, 0);
    gSP1Triangle(POLY_OPA_DISP++, 0, 1, 2, 0);

    CLOSE_DISPS(this->state.gfxCtx, "../z_file_music.c", __LINE__);
}

void FileSelect_DrawMusicMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;
    s16 i;
    s16 firstVisible;
    s16 lastVisible;
    s16 y;
    u8 red;
    u8 green;
    u8 blue;

    OPEN_DISPS(this->state.gfxCtx, "../z_file_music.c", __LINE__);

    firstVisible = this->musicSelectedSong - (MUSIC_VISIBLE_ROWS / 2);
    if (firstVisible < 0) {
        firstVisible = 0;
    }
    if (firstVisible > MUSIC_SONG_COUNT - MUSIC_VISIBLE_ROWS) {
        firstVisible = MUSIC_SONG_COUNT - MUSIC_VISIBLE_ROWS;
    }
    lastVisible = firstVisible + MUSIC_VISIBLE_ROWS;
    if (lastVisible > MUSIC_SONG_COUNT) {
        lastVisible = MUSIC_SONG_COUNT;
    }

    y = MUSIC_FIRST_ROW_Y - ((this->musicSelectedSong - firstVisible) * MUSIC_ROW_PITCH);
    FileSelect_DrawMusicRowHighlight(this, y, this->windowAlpha);

    FileSelect_DrawMusicString(this, "Music", MUSIC_TITLE_X, MUSIC_TITLE_Y, 12, 12, 13, 255, 255, 255, 255);
    FileSelect_DrawMusicString(this, "A Play  B Back", MUSIC_HINT_X, MUSIC_TITLE_Y, 7, 8, 8, 160, 255, 255, 255);

    if (firstVisible > 0) {
        FileSelect_DrawMusicScrollArrow(this, 96, MUSIC_FIRST_ROW_Y + 8, 1, this->windowAlpha);
    }
    if (lastVisible < MUSIC_SONG_COUNT) {
        FileSelect_DrawMusicScrollArrow(this, 96, MUSIC_FIRST_ROW_Y - ((MUSIC_VISIBLE_ROWS - 1) * MUSIC_ROW_PITCH) - 6,
                                       -1, this->windowAlpha);
    }

    for (i = firstVisible; i < lastVisible; i++) {
        y = MUSIC_FIRST_ROW_Y - ((i - firstVisible) * MUSIC_ROW_PITCH);

        if (i == this->musicSelectedSong) {
            red = 120;
            green = 255;
            blue = 255;
        } else if (i == this->musicPlayingSong) {
            red = 255;
            green = 255;
            blue = 120;
        } else {
            red = green = blue = 255;
        }

        FileSelect_DrawMusicString(this, sMusicEntries[i].name, MUSIC_LEFT_X, y, 8, 8, 9, red, green, blue, 255);
    }

    CLOSE_DISPS(this->state.gfxCtx, "../z_file_music.c", __LINE__);
}

void FileSelect_UpdateMusicMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;
    Input* input = &this->state.input[0];

    if (this->musicStartTimer > 0) {
        this->musicStartTimer--;
    } else if (this->musicPlayingSong >= 0) {
        if (Audio_GetActiveSeqId(SEQ_PLAYER_FANFARE) != sMusicEntries[this->musicPlayingSong].seqId) {
            this->musicPlayingSong = -1;
        }
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        if (this->musicPlayingSong >= 0) {
            Audio_StopSequence(SEQ_PLAYER_FANFARE, 0);
            this->musicPlayingSong = -1;
        }
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CLOSE);
        this->configMode = CM_MUSIC_TO_MAIN;
        return;
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_START) || CHECK_BTN_ALL(input->press.button, BTN_A)) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_DECIDE_L);
        Audio_PlayFanfare(sMusicEntries[this->musicSelectedSong].seqId);
        this->musicPlayingSong = this->musicSelectedSong;
        this->musicStartTimer = 8;
        return;
    }

    if (ABS(this->stickAdjY) > 30) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CURSOR);

        if (this->stickAdjY > 30) {
            this->musicSelectedSong--;
            if (this->musicSelectedSong < 0) {
                this->musicSelectedSong = MUSIC_SONG_COUNT - 1;
            }
        } else {
            this->musicSelectedSong++;
            if (this->musicSelectedSong >= MUSIC_SONG_COUNT) {
                this->musicSelectedSong = 0;
            }
        }
    }
}
