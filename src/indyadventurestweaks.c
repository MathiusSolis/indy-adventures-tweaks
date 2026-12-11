/*
 * IndyAdventuresTweaks: fixes for LEGO Indiana Jones 2: The Adventure Continues (Steam, LEGOIndy2.exe, PE stamp
 * 0x4AE18965).
 *
 * Stutter fix: while the loader thread preloads the next area, FUN_00656f00 makes the main thread sleep until 1/60 s
 *   has passed since the frame started, so above 60 fps every area change drops the game to 60 fps for a moment.
 *   The function is made to return at once (0x656F00: `sub esp,0x10` -> `xor eax,eax; ret`). Setting FixStutter.
 *
 * Frame rate: unlocks the refresh rate (the game often gets a 60 Hz full-screen mode) and caps the frame rate at
 * FrameRateLimit, because above 100 fps some jumps fail (PCGamingWiki). See the frame rate section below.
 *
 * Settings: IndyAdventuresTweaks.ini next to the .asi. Log: IndyAdventuresTweaks.log.
 */
#include <windows.h>
#include <mmsystem.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VERSION "0.1"
#define STAMP_INDY2 0x4AE18965u   /* Steam LEGOIndy2.exe */

static FILE *g_log;
static CRITICAL_SECTION g_log_cs;

static void Log(const char *fmt, ...)
{
    va_list ap;

    if (!g_log)
        return;
    EnterCriticalSection(&g_log_cs);
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
    LeaveCriticalSection(&g_log_cs);
}

static int Write(uintptr_t addr, const void *bytes, size_t len)
{
    DWORD old;

    if (!VirtualProtect((void *)addr, len, PAGE_EXECUTE_READWRITE, &old))
        return 0;
    memcpy((void *)addr, bytes, len);
    VirtualProtect((void *)addr, len, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)addr, len);
    return 1;
}

/* ---- frame rate ---------------------------------------------------------------------
 * The game has no frame rate cap of its own: with vsync it runs at the refresh rate of its full-screen mode, and that
 * mode is often stuck at 60 Hz (PCGamingWiki: "Game uses incorrect refresh rate"). Above 100 fps some jumps fail
 * (PCGamingWiki: the jump is tied to the frame rate), so the mod
 *   - asks for the screen's own refresh rate instead of the game's 60 Hz (full screen only), and
 *   - caps the frame rate at FrameRateLimit (default 100; 0 = no cap) by waiting before each Present.
 * IDirect3D9::CreateDevice, IDirect3DDevice9::Reset and ::Present are hooked through their vtables (shared by every
 * object of the class), from a d3d9 object the mod creates before the game makes its device. */
typedef struct {
    UINT width, height; DWORD format; UINT count; DWORD ms_type, ms_quality, swap; HWND window; BOOL windowed;
    BOOL auto_depth; DWORD depth_format, flags; UINT refresh, interval;
} PresentParams;                                                                /* D3DPRESENT_PARAMETERS */
typedef HRESULT (WINAPI *CreateDeviceFn)(void *, UINT, DWORD, HWND, DWORD, PresentParams *, void **);
typedef HRESULT (WINAPI *ResetFn)(void *, PresentParams *);
typedef HRESULT (WINAPI *PresentFn)(void *, const RECT *, const RECT *, HWND, const void *);
static CreateDeviceFn g_create_device;
static ResetFn g_reset;
static PresentFn g_present;
static int g_unlock_refresh = 1;
static int g_fix_stutter = 1;
static double g_fps_limit = 100.0;
static char g_ini[MAX_PATH + 48];

static void HookVtable(void *obj, int index, void *hook, void **orig)
{
    void **slot = &(*(void ***)obj)[index];
    if (*slot == hook)
        return;
    *orig = *slot;
    Write((uintptr_t)slot, &hook, sizeof hook);
}

static void UnlockRefresh(PresentParams *pp, const char *what)
{
    if (!g_unlock_refresh || !pp || pp->windowed || !pp->refresh)
        return;
    Log("%s: full screen %ux%u asked at %u Hz -> the screen's own rate", what, pp->width, pp->height, pp->refresh);
    pp->refresh = 0;
}

static HRESULT WINAPI HookPresent(void *dev, const RECT *src, const RECT *dst, HWND wnd, const void *dirty)
{
    static LARGE_INTEGER next, fq;
    LARGE_INTEGER now;

    if (g_fps_limit > 0) {
        LONGLONG period;
        if (!fq.QuadPart)
            QueryPerformanceFrequency(&fq);
        period = (LONGLONG)((double)fq.QuadPart / g_fps_limit);
        QueryPerformanceCounter(&now);
        if (next.QuadPart && now.QuadPart < next.QuadPart) {
            LONGLONG left = next.QuadPart - now.QuadPart;
            DWORD ms = (DWORD)(left * 1000 / fq.QuadPart);
            if (ms > 1)
                Sleep(ms - 1);                          /* sleep most of it, spin the last millisecond */
            do
                QueryPerformanceCounter(&now);
            while (now.QuadPart < next.QuadPart);
            next.QuadPart += period;
        } else if (next.QuadPart && now.QuadPart - next.QuadPart < period) {
            next.QuadPart += period;                   /* a little late: keep the cadence */
        } else {
            next.QuadPart = now.QuadPart + period;     /* first frame or a long stall: start again */
        }
    }
    return g_present(dev, src, dst, wnd, dirty);
}

static HRESULT WINAPI HookReset(void *dev, PresentParams *pp)
{
    UnlockRefresh(pp, "Reset");
    return g_reset(dev, pp);
}

static HRESULT WINAPI HookCreateDevice(void *d3d, UINT adapter, DWORD type, HWND focus, DWORD behavior,
                                       PresentParams *pp, void **device)
{
    PresentParams saved;
    HRESULT hr;

    if (pp)
        saved = *pp;
    UnlockRefresh(pp, "CreateDevice");
    hr = g_create_device(d3d, adapter, type, focus, behavior, pp, device);
    if (FAILED(hr) && pp && pp->refresh != saved.refresh) {
        Log("CreateDevice refused the screen's rate (0x%08lx): using the game's own settings", (unsigned long)hr);
        *pp = saved;
        hr = g_create_device(d3d, adapter, type, focus, behavior, pp, device);
    }
    if (SUCCEEDED(hr) && device && *device) {
        HookVtable(*device, 16, (void *)HookReset, (void **)&g_reset);         /* IDirect3DDevice9::Reset */
        HookVtable(*device, 17, (void *)HookPresent, (void **)&g_present);     /* IDirect3DDevice9::Present */
    }
    return hr;
}

static DWORD WINAPI FrameRateThread(void *arg)
{
    typedef void *(WINAPI *Create9Fn)(UINT);
    HMODULE d3d9 = LoadLibraryA("d3d9.dll");
    Create9Fn create = d3d9 ? (Create9Fn)(void *)GetProcAddress(d3d9, "Direct3DCreate9") : NULL;
    void *d3d = create ? create(32) : NULL;                                    /* D3D_SDK_VERSION */
    (void)arg;

    if (!d3d) {
        Log("Frame rate: NOT installed (Direct3DCreate9 failed)");
        return 0;
    }
    HookVtable(d3d, 16, (void *)HookCreateDevice, (void **)&g_create_device);  /* IDirect3D9::CreateDevice */
    ((ULONG (WINAPI *)(void *))(*(void ***)d3d)[2])(d3d);                       /* Release */
    if (g_fps_limit > 0)
        Log("Frame rate: screen's refresh rate %s, limit %.0f fps", g_unlock_refresh ? "on" : "off", g_fps_limit);
    else
        Log("Frame rate: screen's refresh rate %s, no limit", g_unlock_refresh ? "on" : "off");
    return 0;
}

static void ReadIni(void)
{
    char buf[64];

    GetPrivateProfileStringA("IndyAdventuresTweaks", "FrameRateLimit", "100", buf, sizeof buf, g_ini);
    g_fps_limit = atof(buf);
    if (g_fps_limit < 0 || g_fps_limit > 1000)
        g_fps_limit = 100;
    if (g_fps_limit > 0 && g_fps_limit < 20)
        g_fps_limit = 20;
    GetPrivateProfileStringA("IndyAdventuresTweaks", "FixStutter", "on", buf, sizeof buf, g_ini);
    g_fix_stutter = !(buf[0] == '0' || !_strnicmp(buf, "off", 3) || !_strnicmp(buf, "no", 2) ||
                      !_strnicmp(buf, "false", 5));
    GetPrivateProfileStringA("IndyAdventuresTweaks", "UnlockRefreshRate", "on", buf, sizeof buf, g_ini);
    g_unlock_refresh = !(buf[0] == '0' || !_strnicmp(buf, "off", 3) || !_strnicmp(buf, "no", 2) ||
                         !_strnicmp(buf, "false", 5));
}

/* ---- stutter fix ----------------------------------------------------------------------------------------
 * FUN_00656f00 (called once per frame from 0x710A55): if a load is running ([0xFD7870] != 0) or the loader queue at
 * [0xFD7864] is not empty (+0x20 != +0x24), it computes ms = (1/60 - time since the frame started) * 1000, at least
 * 1, and calls Sleep(ms). The loader runs on its own thread, so the main thread does not need to wait for it. */
#define LOAD_SLEEP_FN 0x00656F00u
static const unsigned char k_load_sleep[] = {0x83, 0xec, 0x10, 0x83, 0x3d, 0x70, 0x78, 0xfd, 0x00, 0x00};
static const unsigned char k_load_sleep_fix[] = {0x31, 0xc0, 0xc3};             /* xor eax,eax; ret */

static DWORD WINAPI StutterFixThread(void *arg)
{
    (void)arg;
    /* SteamStub decrypts the code after the DLLs are loaded: wait for the original bytes (60 s at most) */
    for (int i = 0; i < 6000; i++) {
        if (!memcmp((const void *)LOAD_SLEEP_FN, k_load_sleep, sizeof k_load_sleep)) {
            if (Write(LOAD_SLEEP_FN, k_load_sleep_fix, sizeof k_load_sleep_fix))
                Log("Stutter fix: on (no frame sleep while the next area loads)");
            else
                Log("Stutter fix: NOT installed (VirtualProtect failed)");
            return 0;
        }
        Sleep(10);
    }
    Log("Stutter fix: NOT installed (code not found: other game version?)");
    return 0;
}

/* ---- start ------------------------------------------------------------------------------------------------ */

static DWORD ExeStamp(void)
{
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)((const char *)dos + dos->e_lfanew);
    return nt->OptionalHeader.ImageBase == 0x400000u ? nt->FileHeader.TimeDateStamp : 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    char path[MAX_PATH], *slash;
    DWORD stamp;
    (void)reserved;

    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;
    DisableThreadLibraryCalls(inst);
    InitializeCriticalSection(&g_log_cs);
    GetModuleFileNameA(inst, path, MAX_PATH);
    slash = strrchr(path, '\\');
    if (slash)
        *slash = '\0';
    snprintf(g_ini, sizeof g_ini, "%s\\IndyAdventuresTweaks.ini", path);
    {
        char logp[MAX_PATH + 48];
        snprintf(logp, sizeof logp, "%s\\IndyAdventuresTweaks.log", path);
        g_log = fopen(logp, "w");
    }
    Log("IndyAdventuresTweaks %s", VERSION);
    stamp = ExeStamp();
    if (stamp != STAMP_INDY2) {
        Log("Not the Steam LEGOIndy2.exe (PE stamp 0x%08lX): nothing changed", (unsigned long)stamp);
        return TRUE;
    }
    ReadIni();
    timeBeginPeriod(1);
    CloseHandle(CreateThread(NULL, 0, FrameRateThread, NULL, 0, NULL));
    if (g_fix_stutter)
        CloseHandle(CreateThread(NULL, 0, StutterFixThread, NULL, 0, NULL));
    else
        Log("Stutter fix: off (FixStutter = off)");
    return TRUE;
}
