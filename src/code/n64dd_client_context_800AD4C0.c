#include "fault.h"
#include "n64dd.h"
#include "regs.h"
#include "segmented_address.h"
#include "actor.h"
#include "cutscene.h"
#include "save.h"

// Context table and game/libultra entry points exposed to the N64DD client.
N64DDClientContext gN64DDClientContext = {
    func_801C7C1C,
    NULL,
    NULL,
    Fault_RemoveClient,
    Fault_AddClient,
    Fault_DrawText,
    Fault_WaitForInput,
    Fault_AddHungupAndCrashImpl,
    Fault_AddHungupAndCrash,
    N64DD_UnusedCallback,
    _Printf,
    osCreateThread,
    osDestroyThread,
    osYieldThread,
    osStartThread,
    osStopThread,
    osGetThreadId,
    osSetThreadPri,
    osGetThreadPri,
    osCreateMesgQueue,
    osSendMesg,
    osJamMesg,
    osRecvMesg,
    osSetEventMesg,
    osGetIntMask,
    osSetIntMask,
    osInvalDCache,
    osInvalICache,
    osWritebackDCache,
    osWritebackDCacheAll,
    osGetTime,
    osSetTime,
    osSetTimer,
    osStopTimer,
    &gSaveContext,
    DmaMgr_RequestAsync,
    DmaMgr_RequestSync,
    DmaMgr_DmaFromDriveRom,
    Cutscene_HandleEntranceTriggers,
    gSegments,
    Flags_GetEventChkInf,
    Flags_SetEventChkInf,
    NULL, // TODO possibly file padding
    NULL,
};

// Currently registered N64DD client callbacks.
N64DDClient* gN64DDClient;

N64DDClient* N64DD_RegisterClient(N64DDClient* client) {
    N64DDClientContext* clientContext = N64DD_PrepareClientContext();

    if (client != NULL && client->init != NULL) {
        client->init(clientContext, client);
    }
    gN64DDClient = client;
    return gN64DDClient;
}

void N64DD_UnregisterClient(void) {
    if ((gN64DDClient != NULL) && (gN64DDClient->shutdown != NULL)) {
        gN64DDClient->shutdown();
    }
    gN64DDClient = NULL;
}

N64DDClientContext* N64DD_PrepareClientContext(void) {
    gN64DDClientContext.unk_04 = 0;
    gN64DDClientContext.regEditor = gRegEditor;
    gN64DDClientContext.saveContext = &gSaveContext;
    return &gN64DDClientContext;
}

void N64DD_UnusedStub(void) {
}

void N64DD_UnusedCallback(UNUSED s32 arg0, UNUSED s32 arg1, UNUSED s32 arg2) {
}
