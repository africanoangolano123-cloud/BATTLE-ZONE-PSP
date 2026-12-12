#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspctrl.h>

#include "arena.h"

PSP_MODULE_INFO("BATTLE ZONE", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

int main(void)
{
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    arena_init();

    pspDebugScreenSetTextColor(0xFFFFFFFF);
    pspDebugScreenPrintf("BATTLE ZONE - MODO GLADIADOR\n");
    pspDebugScreenPrintf("--------------------------------\n");
    pspDebugScreenPrintf("Base PSP inicializada.\n");
    pspDebugScreenPrintf("Proxima etapa: Arena Tropical 3D.\n");
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("Pressiona START para sair.\n");

    SceCtrlData pad;
    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        arena_update();

        if (pad.Buttons & PSP_CTRL_START) {
            break;
        }
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
