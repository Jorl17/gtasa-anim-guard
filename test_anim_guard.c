/* Runs the animation update of the game, loaded from gta_sa.exe, on a model that loses its last animation during the
 * update. Usage: test_anim_guard.exe <gta_sa.exe> <crash | skip | normal>. "crash" is without our change. */
#include "anim_guard.c"

/* This program starts at 0x400000 like the game, and this space covers the addresses of the game after it. */
static uint8_t g_space[0x1000000];
static uint32_t g_animation[16], g_hierarchy[8], g_clump_data[8], g_clump[32], g_node[8], g_pose[16], g_bones[2][6];
static int g_removed, g_posed, g_first_node;

static LONG WINAPI crashed(EXCEPTION_POINTERS *e) {
    printf("crash at 0x%X reading 0x%X\n", (unsigned)e->ContextRecord->Eip, (unsigned)e->ExceptionRecord->ExceptionInformation[1]);
    fflush(stdout);
    ExitProcess(3);
}
static void jump_to(uintptr_t at, void *to) {
    *(uint8_t *)at = 0xE9;
    *(int32_t *)(at + 1) = (int32_t)((uintptr_t)to - (at + 5));
}
static uint8_t __stdcall fade_out(uint32_t time) { (void)time; g_clump_data[0] = 0; g_removed++; return 0; }
static uint8_t __stdcall keep(uint32_t time) { (void)time; return 1; }
static void __cdecl nothing(void) {}
static void *__cdecl something(void) { return g_pose; }
static void *__stdcall node(int i) { (void)i; return g_node; }
static void __stdcall pose_bones(void *callback, uint32_t *list) { (void)callback; g_posed++; g_first_node = list[1] == (uint32_t)g_node; }
static void __stdcall advance(uint32_t a, uint32_t b) { (void)a; (void)b; }

int main(int argc, char **argv) {
    if (argc != 3) return 2;
    uintptr_t first = (uintptr_t)g_space, last = first + sizeof g_space;
    DWORD old;
    if (first > 0x4CE000 || last < 0xC20000 || !VirtualProtect(g_space, sizeof g_space, PAGE_EXECUTE_READWRITE, &old)) return 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    IMAGE_DOS_HEADER dos; IMAGE_NT_HEADERS32 nt; IMAGE_SECTION_HEADER section[16];
    fread(&dos, sizeof dos, 1, f); fseek(f, dos.e_lfanew, SEEK_SET); fread(&nt, sizeof nt, 1, f);
    fread(section, sizeof section[0], nt.FileHeader.NumberOfSections, f);
    for (int i = 0; i < nt.FileHeader.NumberOfSections; i++) {
        uint8_t *data = malloc(section[i].SizeOfRawData + 1);
        fseek(f, (long)section[i].PointerToRawData, SEEK_SET);
        fread(data, 1, section[i].SizeOfRawData, f);
        for (uint32_t j = 0; j < section[i].SizeOfRawData; j++) {
            uintptr_t at = 0x400000 + section[i].VirtualAddress + j;
            if (at >= first && at < last) *(uint8_t *)at = data[j];
        }
        free(data);
    }
    fclose(f);
    SetUnhandledExceptionFilter(crashed);
    int normal = !strcmp(argv[2], "normal");
    jump_to(0x4D1490, normal ? (void *)keep : (void *)fade_out);
    jump_to(0x4D41C0, (void *)nothing);
    jump_to(0x4CEB60, (void *)node);
    jump_to(0x4D13D0, (void *)advance);
    jump_to(0x734820, (void *)something);
    jump_to(0x7C7550, (void *)something);
    jump_to(0x7F0910, (void *)nothing);
    if (normal) jump_to(0x4CF190, (void *)pose_bones);
    *(uint32_t *)0xB5F878 = 0x3C;
    *(uint32_t *)PED_POOL = 0;
    g_clump[0x3C / 4] = (uint32_t)g_clump_data;
    g_clump_data[0] = (uint32_t)&g_animation[1];
    g_clump_data[2] = 1; /* number of bones */
    g_clump_data[3] = (uint32_t)g_pose;
    g_clump_data[4] = (uint32_t)g_bones;
    g_bones[0][0] = 8;
    g_bones[0][4] = (uint32_t)g_pose;
    g_animation[5] = (uint32_t)g_hierarchy;
    g_hierarchy[1] = 1;
    strcpy(g_log_path, "test_anim_guard.log");
    if (strcmp(argv[2], "crash")) install();
    for (int i = 0; i < 1000; i++) {
        g_clump_data[0] = (uint32_t)&g_animation[1];
        ((void(__cdecl *)(void *, float, int))0x4D34F0)(g_clump, 1.0f, 1);
    }
    printf("returned, animation removed %d times, bones posed %d times, from our animation %d\n", g_removed, g_posed, g_first_node);
    return 0;
}
