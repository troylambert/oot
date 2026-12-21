#include "jpeg.h"
#include "stack_pad.h"

s32 JpegDecoder_ProcessMcu(JpegHuffmanTable* hTable0, JpegHuffmanTable* hTable1, u16* mcu, s16* unk);
s32 JpegDecoder_ParseNextSymbol(JpegHuffmanTable* hTable, s16* outCoeff, s8* outZeroCount);
u16 JpegDecoder_ReadBits(u8 len);

u8* sJpegBitStreamPtr;
u32 sJpegBitStreamByteIdx;
u8 sJpegBitStreamBitIdx;
u8 sJpegBitStreamDontSkip;
u32 sJpegBitStreamCurWord;

s32 JpegDecoder_Decode(JpegDecoder* decoder, u16* mcuBuff, s32 mcuCount, u8 isFollowing, JpegDecoderState* state) {
    STACK_PAD(s16);
    s16 lumaDcPredictor;
    s16 cbDcPredictor;
    s16 crDcPredictor;
    u32 lumaBlockIdx;
    s32 extraBlockOffset;
    u16 lumaBlockCount;

    JpegHuffmanTable* lumaDcTable;
    JpegHuffmanTable* lumaAcTable;
    JpegHuffmanTable* chromaDcTable;
    JpegHuffmanTable* chromaAcTable;

    extraBlockOffset = 0;
    sJpegBitStreamPtr = decoder->imageData;
    if (decoder->mode == 0) {
        lumaBlockCount = 2;
    } else {
        lumaBlockCount = 4;
        if (decoder->unk_05 == 1) {
            extraBlockOffset = 8 * 8 * 2;
        }
    }

    lumaDcTable = decoder->hTablePtrs[0];
    lumaAcTable = decoder->hTablePtrs[1];
    chromaDcTable = decoder->hTablePtrs[2];
    chromaAcTable = decoder->hTablePtrs[3];

    if (!isFollowing) {
        sJpegBitStreamByteIdx = 0;
        sJpegBitStreamBitIdx = 32;
        sJpegBitStreamCurWord = 0;
        sJpegBitStreamDontSkip = 0;
        lumaDcPredictor = 0;
        cbDcPredictor = 0;
        crDcPredictor = 0;
    } else {
        sJpegBitStreamByteIdx = state->byteIdx;
        sJpegBitStreamBitIdx = state->bitIdx;
        sJpegBitStreamCurWord = state->curWord;
        sJpegBitStreamDontSkip = state->dontSkip;
        lumaDcPredictor = state->unk_0C;
        cbDcPredictor = state->unk_0E;
        crDcPredictor = state->unk_10;
    }

    while (mcuCount != 0) {
        for (lumaBlockIdx = 0; lumaBlockIdx < lumaBlockCount; lumaBlockIdx++) {
            if (JpegDecoder_ProcessMcu(lumaDcTable, lumaAcTable, mcuBuff, &lumaDcPredictor)) {
                return 2;
            }
            mcuBuff += 8 * 8;
        }

        if (JpegDecoder_ProcessMcu(chromaDcTable, chromaAcTable, mcuBuff, &cbDcPredictor)) {
            return 2;
        }
        mcuBuff += 8 * 8;

        if (JpegDecoder_ProcessMcu(chromaDcTable, chromaAcTable, mcuBuff, &crDcPredictor)) {
            return 2;
        }

        mcuCount--;
        mcuBuff += 8 * 8;
        mcuBuff += extraBlockOffset;
    }

    state->byteIdx = sJpegBitStreamByteIdx;
    state->bitIdx = sJpegBitStreamBitIdx;
    state->curWord = sJpegBitStreamCurWord;
    state->dontSkip = sJpegBitStreamDontSkip;
    state->unk_0C = lumaDcPredictor;
    state->unk_0E = cbDcPredictor;
    state->unk_10 = crDcPredictor;
    return 0;
}

s32 JpegDecoder_ProcessMcu(JpegHuffmanTable* hTable0, JpegHuffmanTable* hTable1, u16* mcu, s16* unk) {
    s8 i = 0;
    s8 zeroCount;
    s16 coeff;

    if (JpegDecoder_ParseNextSymbol(hTable0, &coeff, &zeroCount)) {
        return 1;
    }

    *unk += coeff;
    mcu[i++] = *unk;
    while (i < 8 * 8) {
        if (JpegDecoder_ParseNextSymbol(hTable1, &coeff, &zeroCount) != 0) {
            return 1;
        }

        if (coeff == 0) {
            if (zeroCount == 0xF) {
                while (zeroCount-- >= 0) {
                    mcu[i++] = 0;
                }
            } else {
                while (i < 8 * 8) {
                    mcu[i++] = 0;
                }
                break;
            }
        } else {
            while (0 < zeroCount--) {
                mcu[i++] = 0;
            }
            mcu[i++] = coeff;
        }
    }

    return 0;
}

s32 JpegDecoder_ParseNextSymbol(JpegHuffmanTable* hTable, s16* outCoeff, s8* outZeroCount) {
    u8 codeIdx;
    u8 sym;
    u16 codeOff = 0;
    u16 buff = JpegDecoder_ReadBits(16);

    for (codeIdx = 0; codeIdx < 16; codeIdx++) {
        if (hTable->codesB[codeIdx] == 0xFFFF) {
            continue;
        }

        codeOff = buff >> (15 - codeIdx);
        if (codeOff <= hTable->codesB[codeIdx]) {
            break;
        }
    }

    if (codeIdx >= 16) {
        return 1;
    }

    sym = hTable->symbols[hTable->codeOffs[codeIdx] + codeOff - hTable->codesA[codeIdx]];
    *outZeroCount = sym >> 4;
    sym &= 0xF;

    sJpegBitStreamBitIdx += codeIdx - 15;
    *outCoeff = 0;
    if (sym) {
        *outCoeff = JpegDecoder_ReadBits(sym);
        if (*outCoeff < (1 << (sym - 1))) {
            *outCoeff += (-1U << sym) + 1;
        }
    }

    return 0;
}

u16 JpegDecoder_ReadBits(u8 len) {
    u8 byteCount;
    u8 data;
    s32 ret = 0;
    u32 temp;

    for (byteCount = sJpegBitStreamBitIdx >> 3; byteCount > 0; byteCount--) {
        data = sJpegBitStreamPtr[sJpegBitStreamByteIdx++];
        if (sJpegBitStreamDontSkip) {
            if (data == 0) {
                data = sJpegBitStreamPtr[sJpegBitStreamByteIdx++];
            }
        }

        sJpegBitStreamDontSkip = (data == 0xFF) ? 1 : 0;

        sJpegBitStreamCurWord <<= 8;
        sJpegBitStreamCurWord |= data;
        sJpegBitStreamBitIdx -= 8;
    }

    ret = sJpegBitStreamCurWord << sJpegBitStreamBitIdx;
    temp = ret;
    ret = temp >> -len;
    sJpegBitStreamBitIdx += len;
    return ret;
}
