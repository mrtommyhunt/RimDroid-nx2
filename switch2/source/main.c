// SPDX-License-Identifier: GPL-3.0-or-later
// Experimental Switch 2 bootstrap. No game execution, filesystem writes,
// GPU drivers, or JIT are performed by this test build.
#include <switch.h>
#include <stdio.h>

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    consoleInit(NULL);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    printf("RimDroid-NX2 bootstrap v0.0.1\n");
    printf("==========================\n\n");
    printf("Native Switch 2 NRO via libounce\n");
    printf("This is NOT a RimWorld port yet.\n\n");
    printf("Input test: press A or B.\n");
    printf("Press + to exit.\n");

    while (appletMainLoop()) {
        padUpdate(&pad);
        const u64 down = padGetButtonsDown(&pad);
        if (down & HidNpadButton_Plus) break;
        if (down & HidNpadButton_A) printf("A pressed\n");
        if (down & HidNpadButton_B) printf("B pressed\n");
        consoleUpdate(NULL);
    }

    consoleExit(NULL);
    return 0;
}
