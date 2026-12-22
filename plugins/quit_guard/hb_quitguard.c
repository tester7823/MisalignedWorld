// 흐릿한 경계선 - 게임 닫을 때 "응답 없음" 진단 + 방지 (hb_quitguard.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_quitguard.dll   로그: _windows\win64\hb_quitguard.log
//
// 창 닫기(SDL_QUIT / 창 닫기 이벤트)를 보면 감시 스레드를 띄운다.
//  - 2초 뒤에도 게임이 살아 있고 화면 그리기가 멈춰 있으면, 1초마다 주 스레드를 잠깐 멈춰 어디서 멈췄는지(모듈+오프셋) 로그에 남김.
//  - 닫기 요청 뒤 GIVEUP_MS(6초) 가 지나고 화면도 4초 넘게 멈춰 있으면 로그를 남기고 프로세스를 바로 끝냄.
//  - 화면이 계속 그려지면(닫기 취소) 아무 것도 안 하고 30초 뒤 감시를 끝냄.
//    (다키스트 던전은 행동마다 저장하고, 닫는 중 저장도 이 시간 안에 끝난다는 전제)
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef int BOOL; typedef unsigned long DWORD; typedef void* HANDLE; typedef unsigned long long SIZE_T;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
typedef struct { u16 y, mo, dw, d, h, mi, s, ms; } SYSTEMTIME_;
typedef struct { void* BaseAddress; void* AllocationBase; DWORD AllocationProtect; u16 PartitionId; SIZE_T RegionSize; DWORD State; DWORD Protect; DWORD Type; } MBI;
IMP void* WINAPI GetModuleHandleW(const u16*);
IMP BOOL  WINAPI GetModuleHandleExW(DWORD, const void*, void**);
IMP DWORD WINAPI GetModuleFileNameW(void*, u16*, DWORD);
IMP BOOL  WINAPI DisableThreadLibraryCalls(void*);
IMP HANDLE WINAPI CreateFileW(const u16*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
IMP BOOL  WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI CloseHandle(HANDLE);
IMP void  WINAPI GetLocalTime(SYSTEMTIME_*);
IMP HANDLE WINAPI CreateThread(void*, SIZE_T, DWORD (WINAPI*)(void*), void*, DWORD, DWORD*);
IMP void  WINAPI Sleep(DWORD);
IMP DWORD WINAPI GetCurrentThreadId(void);
IMP HANDLE WINAPI GetCurrentProcess(void);
IMP HANDLE WINAPI OpenThread(DWORD, BOOL, DWORD);
IMP DWORD WINAPI SuspendThread(HANDLE);
IMP DWORD WINAPI ResumeThread(HANDLE);
IMP BOOL  WINAPI GetThreadContext(HANDLE, void*);
IMP SIZE_T WINAPI VirtualQuery(const void*, MBI*, SIZE_T);
IMP BOOL  WINAPI TerminateProcess(HANDLE, u32);
IMP u64   WINAPI GetTickCount64(void);
IMP int   WINAPI WideCharToMultiByte(u32, DWORD, const u16*, int, char*, int, const char*, BOOL*);

#define GIVEUP_MS 6000
static u16 g_log[520];
static volatile DWORD g_mainTid; static volatile int g_started; static volatile u64 g_quitTick; static volatile u64 g_lastFrame;

void* memset(void* d, int c, SIZE_T n) { u8* p = d; while (n--) *p++ = (u8)c; return d; }
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }
static void Log(const char* msg) {
    HANDLE h = CreateFileW(g_log, 4, 3, 0, 4, 0, 0);
    if (h == (HANDLE)(long long)-1) return;
    SYSTEMTIME_ st; GetLocalTime(&st);
    char t[20]; int n = 0, v[3] = { st.h, st.mi, st.s };
    t[n++] = '[';
    for (int i = 0; i < 3; i++) { t[n++] = (char)('0' + v[i] / 10); t[n++] = (char)('0' + v[i] % 10); t[n++] = i < 2 ? ':' : '.'; }
    t[n++] = (char)('0' + st.ms / 100); t[n++] = (char)('0' + st.ms / 10 % 10); t[n++] = (char)('0' + st.ms % 10); t[n++] = ']'; t[n++] = ' ';
    DWORD w; WriteFile(h, t, n, &w, 0); WriteFile(h, msg, s_len(msg), &w, 0); WriteFile(h, "\r\n", 2, &w, 0);
    CloseHandle(h);
}
static char* addStr(char* p, const char* s) { while (*s) *p++ = *s++; return p; }
static char* addHex(char* p, u64 v) { char t[20]; int k = 0; do { int d = (int)(v & 15); t[k++] = (char)(d < 10 ? '0' + d : 'A' + d - 10); v >>= 4; } while (v); *p++ = '0'; *p++ = 'x'; while (k) *p++ = t[--k]; return p; }
static char* addNum(char* p, long long v) { if (v < 0) { *p++ = '-'; v = -v; } char t[24]; int k = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v); while (k) *p++ = t[--k]; return p; }

// 주소 -> "모듈+오프셋", 시스템 모듈이면 1 반환
static int Where(u64 a, char* out) {
    void* m = 0;
    if (!GetModuleHandleExW(4 | 2, (const void*)a, &m) || !m) { out[0] = 0; return -1; }
    u16 w[300]; DWORD n = GetModuleFileNameW(m, w, 300); int s = 0;
    for (DWORD i = 0; i < n; i++) if (w[i] == '\\') s = (int)i + 1;
    char name[200]; int k = WideCharToMultiByte(65001, 0, w + s, (int)n - s, name, 190, 0, 0); name[k > 0 ? k : 0] = 0;
    char* p = addStr(out, name); p = addStr(p, "+"); p = addHex(p, a - (u64)m); *p = 0;
    // 소문자 비교로 시스템 모듈 판정
    char lo[200]; int i = 0; for (; name[i] && i < 199; i++) lo[i] = (name[i] >= 'A' && name[i] <= 'Z') ? name[i] + 32 : name[i]; lo[i] = 0;
    const char* sys[] = { "ntdll.dll", "kernelbase.dll", "kernel32.dll", "win32u.dll", "user32.dll", "ucrtbase.dll", "msvcrt.dll", "combase.dll", "gdi32.dll", "gdi32full.dll" };
    for (int j = 0; j < 10; j++) { const char* a2 = sys[j]; int q = 0; while (a2[q] && a2[q] == lo[q]) q++; if (!a2[q] && !lo[q]) return 1; }
    return 0;
}

static void Sample(int round) {
    HANDLE th = OpenThread(0x0002 | 0x0008 | 0x0040, 0, g_mainTid);   // SUSPEND | GET_CONTEXT | QUERY
    if (!th) { Log("주 스레드 열기 실패 (이미 끝났을 수 있음)"); return; }
    static __attribute__((aligned(16))) u8 ctx[1232];
    memset(ctx, 0, sizeof ctx); *(u32*)(ctx + 0x30) = 0x100000 | 0x1 | 0x2;
    if (SuspendThread(th) == (DWORD)-1) { CloseHandle(th); return; }
    BOOL ok = GetThreadContext(th, ctx);
    u64 rip = *(u64*)(ctx + 0xF8), rsp = *(u64*)(ctx + 0x98);
    char line[1600]; char* p = addStr(line, "주 스레드 위치 #"); p = addNum(p, round); p = addStr(p, ": ");
    char w[260];
    if (ok) { Where(rip, w); p = addStr(p, w[0] ? w : "?"); p = addStr(p, " | 호출 흔적:"); }
    int found = 0;
    if (ok) {
        MBI mb; if (VirtualQuery((void*)rsp, &mb, sizeof mb)) {
            u64 end = (u64)mb.BaseAddress + mb.RegionSize;
            for (u64 a = rsp & ~7ull; a + 8 <= end && a < rsp + 0x6000 && found < 10; a += 8) {
                u64 v = *(u64*)a; if (v < 0x10000) continue;
                MBI m2; if (!VirtualQuery((void*)v, &m2, sizeof m2) || !(m2.Protect & 0xF0)) continue;   // 실행 가능한 곳만
                int sys = Where(v, w); if (sys != 0) continue;
                p = addStr(p, " "); p = addStr(p, w); found++;
            }
        }
    }
    ResumeThread(th); CloseHandle(th);
    *p = 0; Log(line);
}

static DWORD WINAPI Watch(void* arg) {
    (void)arg;
    Sleep(2000);
    int r = 0;
    for (;;) {
        u64 now = GetTickCount64();
        int framesGoing = (now - g_lastFrame) < 1500;
        if (framesGoing) {
            // 화면이 계속 그려지면 닫기가 취소된 것(또는 아직 닫는 중 아님) - 30초 지나면 감시 그만
            if (now - g_quitTick > 30000) { Log("화면이 계속 그려져서 닫기 취소로 보고 감시 끝냄"); g_started = 0; return 0; }
            Sleep(500); continue;
        }
        if (r == 0) Log("닫기 요청 뒤 화면이 멈췄는데 게임이 아직 살아 있음 - 위치 기록 시작");
        Sample(++r);
        if (now - g_quitTick >= GIVEUP_MS && now - g_lastFrame >= 4000) {
            Log("닫기 요청 뒤 6초가 지나도 안 꺼져서 게임을 바로 끝냄");
            TerminateProcess(GetCurrentProcess(), 0);
            return 0;
        }
        Sleep(1000);
    }
}

static void Trigger(const char* why) {
    if (g_started) return;
    g_started = 1; g_quitTick = GetTickCount64();
    char m[120]; char* p = addStr(m, "닫기 감지: "); p = addStr(p, why); *p = 0; Log(m);
    DWORD tid; HANDLE h = CreateThread(0, 0, Watch, 0, 0, &tid); if (h) CloseHandle(h);
}

__declspec(dllexport) void DDPLUG_OnFrame(void* window) {
    (void)window;
    g_lastFrame = GetTickCount64();
    if (!g_mainTid) { g_mainTid = GetCurrentThreadId(); Log("게임 닫기 감시 플러그인 준비 완료"); }
}
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) {
    if (ev) {
        u32 type = *(u32*)ev;
        if (type == 0x100) Trigger("SDL_QUIT");
        else if (type == 0x200 && ((u8*)ev)[12] == 14) Trigger("창 닫기 버튼");
    }
    return 0;
}
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; if (g_started) Log("그림 컨텍스트 파괴 (닫는 중)"); }

BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameW(0, g_log, 500);
        int n = 0; while (g_log[n]) n++;
        while (n && g_log[n - 1] != '\\') n--;
        const char* f = "hb_quitguard.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
    } else if (reason == 0 && g_started) {
        Log("게임 정상 종료 (DLL 내려감)");
    }
    return 1;
}
