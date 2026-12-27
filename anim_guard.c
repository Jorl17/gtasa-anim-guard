/* AppRecipes.AnimGuard.asi 1.0.1: prevents a crash in the animation update of GTA San Andreas 1.0 US.
 *
 * In RpAnimBlendClumpUpdateAnimations (0x4D34F0) the game first advances every animation of a ped or an object, which
 * can remove animations that have faded out. It then poses the bones from the animations that are left. The game skips
 * a model that has no animations when the update starts, but not one that loses its last animation during the update.
 * In that case it reads through a null pointer at 0x4D1750 and crashes. A dying ped can get into this state.
 *
 * We add the missing check after the first step. When there is nothing to pose from, we skip the bones, so the model
 * keeps its last pose for that frame. In the next frames the check of the game itself is enough.
 *
 * Each skipped model is in AppRecipes.AnimGuard.log, next to the .asi, up to MAX_LINES lines. */

#include <windows.h>
#include "plugin_log.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define END_OF_LIST 0x4D360E   /* mov dword ptr [esp + ebx*4 + 0x1C], 0, where ebx is the number of animations */
#define AFTER_LIST 0x4D3616    /* the bones are posed from here */
#define AFTER_BONES 0x4D3715   /* the times of the animations are advanced from here */
#define PED_POOL 0xB74490
#define PED_SIZE 0x7C4
#define MAX_LINES 200

static const uint8_t END_OF_LIST_CODE[8] = {0xC7, 0x44, 0x9C, 0x1C, 0, 0, 0, 0};
static const uint8_t AFTER_BONES_CODE[5] = {0x8B, 0x75, 0x00, 0x85, 0xF6};

static char g_log_path[MAX_PATH];
static int g_lines;

static void log_text(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log_path, format, args);
    va_end(args);
}

static void log_line(const char *text) { log_text("%s", text); }

__attribute__((used)) static void __cdecl log_skipped(const void *clump) {
    if (g_lines >= MAX_LINES) return;
    g_lines++;
    char text[160];
    const uint8_t *const *pool = *(const uint8_t *const *const *)PED_POOL;
    int count = pool ? *(const int *)(pool + 2) : 0;
    for (int i = 0; i < count; i++) {
        const uint8_t *ped = pool[0] + i * PED_SIZE;
        if ((pool[1][i] & 0x80) || *(const void *const *)(ped + 0x18) != clump) continue;
        snprintf(text, sizeof text, "Skipped ped %d, model %d, state %d, health %.0f: no animations left.", i,
                 *(const int16_t *)(ped + 0x22), *(const int *)(ped + 0x530), *(const float *)(ped + 0x540));
        log_line(text);
        return;
    }
    log_line("Skipped a model that is not a ped: no animations left.");
}

__attribute__((naked, used)) static void end_of_list_hook(void) {
    __asm__ volatile(
        ".intel_syntax noprefix\n"
        "mov dword ptr [esp + ebx*4 + 0x1C], 0\n"
        "test ebx, ebx\n"
        "jz 1f\n"
        "push 0x4D3616\n"
        "ret\n"
        "1:\n"
        "push dword ptr [esp + 0x50]\n"
        "call _log_skipped\n"
        "add esp, 4\n"
        "push 0x4D3715\n"
        "ret\n"
        ".att_syntax\n");
}

static void install(void) {
    if (memcmp((void *)END_OF_LIST, END_OF_LIST_CODE, sizeof END_OF_LIST_CODE) ||
        memcmp((void *)AFTER_BONES, AFTER_BONES_CODE, sizeof AFTER_BONES_CODE)) {
        log_line("1.0.1 off: the code of the game is different at this place.");
        return;
    }
    DWORD old;
    if (!VirtualProtect((void *)END_OF_LIST, 8, PAGE_EXECUTE_READWRITE, &old)) {
        log_line("1.0.1 off: Windows did not allow the change.");
        return;
    }
    uint8_t jump[8] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90};
    int32_t distance = (int32_t)((uintptr_t)end_of_list_hook - (END_OF_LIST + 5));
    memcpy(jump + 1, &distance, 4);
    memcpy((void *)END_OF_LIST, jump, sizeof jump);
    VirtualProtect((void *)END_OF_LIST, 8, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)END_OF_LIST, 8);
    log_line("1.0.1 on.");
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        GetModuleFileNameA(module, g_log_path, sizeof g_log_path - 4);
        char *dot = strrchr(g_log_path, '.');
        strcpy(dot ? dot : g_log_path + strlen(g_log_path), ".log");
        install();
    }
    return TRUE;
}
