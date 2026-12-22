// 흐릿한 경계선 - 잊혀진 왕국 랜덤 원정은 던전 진척도(던전 XP)를 주지 않게 함 (hb_dxp.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_dxp.dll   로그: _windows\win64\hb_dxp.log
//
// Darkest.exe(타임스탬프 0x6AE4C882) 원정 완료 처리 함수 exe+0x56DE90 안에서
// 던전 XP 를 더하기 직전(exe+0x56E1AE, ebx = 더할 XP) 에 끼어들어,
//   퀘스트가 고정(plot) 퀘스트가 아니고 (quest+0x104 == 0)
//   던전 이름이 "hb_kingdom" 이면 (*(char*)quest+0x110)
// ebx 를 0 으로 만든다. 고정 서사 원정 4개(plot_hb_kingdom_0..3)와 바닐라 던전은 그대로.
// XP 양은 progression.json quest_completion_xp_table[퀘스트 길이(quest+0x11C)] 로 정해짐.
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef int BOOL; typedef unsigned long DWORD; typedef void* HANDLE; typedef unsigned long long SIZE_T;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
typedef struct { u16 y, mo, dw, d, h, mi, s, ms; } SYSTEMTIME_;
IMP void* WINAPI GetModuleHandleW(const u16*);
IMP DWORD WINAPI GetModuleFileNameW(void*, u16*, DWORD);
IMP BOOL  WINAPI DisableThreadLibraryCalls(void*);
IMP void* WINAPI VirtualAlloc(void*, SIZE_T, DWORD, DWORD);
IMP BOOL  WINAPI VirtualProtect(void*, SIZE_T, DWORD, DWORD*);
IMP BOOL  WINAPI FlushInstructionCache(HANDLE, const void*, SIZE_T);
IMP HANDLE WINAPI GetCurrentProcess(void);
IMP HANDLE WINAPI CreateFileW(const u16*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
IMP BOOL  WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI CloseHandle(HANDLE);
IMP void  WINAPI GetLocalTime(SYSTEMTIME_*);

#define EXE_STAMP  0x6AE4C882u
#define RVA_PATCH  0x56E1AEu
#define PATCH_LEN  15

static u16 g_log[520];
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }
static void Log(const char* msg) {
    HANDLE h = CreateFileW(g_log, 4, 3, 0, 4, 0, 0);
    if (h == (HANDLE)(long long)-1) return;
    SYSTEMTIME_ st; GetLocalTime(&st);
    char t[20]; int n = 0, v[3] = { st.h, st.mi, st.s };
    t[n++] = '[';
    for (int i = 0; i < 3; i++) { t[n++] = (char)('0' + v[i] / 10); t[n++] = (char)('0' + v[i] % 10); t[n++] = i < 2 ? ':' : ']'; }
    t[n++] = ' ';
    DWORD w; WriteFile(h, t, n, &w, 0); WriteFile(h, msg, s_len(msg), &w, 0); WriteFile(h, "\r\n", 2, &w, 0);
    CloseHandle(h);
}

// 원래 자리에 있던 15바이트 (확인용, 그대로 스텁 안에서 다시 실행)
static const u8 ORIG[PATCH_LEN] = {
    0x49,0x8B,0x55,0x60,        // mov rdx,[r13+0x60]
    0x48,0x8B,0x42,0x08,        // mov rax,[rdx+0x8]
    0x48,0x8B,0xCA,             // mov rcx,rdx
    0x80,0x78,0x19,0x00         // cmp byte [rax+0x19],0
};

static const u8 STUB_HEAD[] = {
    0x41,0x80,0xBF,0x04,0x01,0x00,0x00,0x00,   // cmp byte [r15+0x104],0   (고정 퀘스트?)
    0x75,0x31,                                 // jne done
    0x49,0x8B,0x87,0x10,0x01,0x00,0x00,        // mov rax,[r15+0x110]       (던전)
    0x48,0x85,0xC0,                            // test rax,rax
    0x74,0x25,                                 // jz done
    0x48,0xB9, 'h','b','_','k','i','n','g','d',// mov rcx,"hb_kingd"
    0x48,0x39,0x08,                            // cmp [rax],rcx
    0x75,0x16,                                 // jne done
    0x66,0x81,0x78,0x08,'o','m',               // cmp word [rax+8],"om"
    0x75,0x0E,                                 // jne done
    0x80,0x78,0x0A,0x00,                       // cmp byte [rax+10],0
    0x75,0x08,                                 // jne done
    0x31,0xDB,                                 // xor ebx,ebx  -> 던전 XP 0
    0xFF,0x05,0x00,0x00,0x00,0x00              // inc dword [rip+X] (카운터, 아래에서 X 채움)
    // done:
};

static u8* g_stub;
static volatile u32* g_count;
static u32 g_lastCount;

static char* addStr(char* p, const char* s) { while (*s) *p++ = *s++; return p; }
static char* addNum(char* p, long long v) { if (v < 0) { *p++ = '-'; v = -v; } char t[24]; int k = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v); while (k) *p++ = t[--k]; return p; }

static void Install(void) {
    u8* base = (u8*)GetModuleHandleW(0);
    if (!base) { Log("exe 를 못 찾음"); return; }
    u32 lfanew = *(u32*)(base + 0x3C);
    u32 stamp = *(u32*)(base + lfanew + 8);
    if (stamp != EXE_STAMP) { Log("Darkest.exe 버전이 달라서 설치 안 함 (게임 업데이트?)"); return; }
    u8* tgt = base + RVA_PATCH;
    for (int i = 0; i < PATCH_LEN; i++) if (tgt[i] != ORIG[i]) { Log("고칠 자리 바이트가 예상과 달라서 설치 안 함 (다른 모드가 고쳤을 수 있음)"); return; }

    u8* s = (u8*)VirtualAlloc(0, 4096, 0x3000, 0x40);
    if (!s) { Log("메모리 할당 실패"); return; }
    int n = 0;
    for (u32 i = 0; i < sizeof STUB_HEAD; i++) s[n++] = STUB_HEAD[i];
    int incAt = n - 6;                            // inc dword [rip+X] 시작
    for (int i = 0; i < PATCH_LEN; i++) s[n++] = ORIG[i];   // done: 원래 명령
    s[n++] = 0xFF; s[n++] = 0x25; s[n++] = 0; s[n++] = 0; s[n++] = 0; s[n++] = 0;   // jmp [rip+0]
    *(u64*)(s + n) = (u64)(tgt + PATCH_LEN); n += 8;
    while (n & 7) s[n++] = 0xCC;
    g_count = (volatile u32*)(s + n); *g_count = 0; n += 8;
    *(int*)(s + incAt + 2) = (int)((u8*)g_count - (s + incAt + 6));
    g_stub = s;

    DWORD old;
    if (!VirtualProtect(tgt, PATCH_LEN, 0x40, &old)) { Log("코드 보호 해제 실패"); return; }
    u8 p[PATCH_LEN];
    p[0] = 0xFF; p[1] = 0x25; p[2] = p[3] = p[4] = p[5] = 0;
    *(u64*)(p + 6) = (u64)s; p[14] = 0x90;
    for (int i = 0; i < PATCH_LEN; i++) tgt[i] = p[i];
    VirtualProtect(tgt, PATCH_LEN, old, &old);
    FlushInstructionCache(GetCurrentProcess(), tgt, PATCH_LEN);
    Log("설치 완료: 잊혀진 왕국(hb_kingdom) 랜덤 원정은 던전 진척도 없음, 고정 원정 4개는 그대로");
}

__declspec(dllexport) void DDPLUG_OnFrame(void* window) {
    (void)window;
    if (g_count && *g_count != g_lastCount) {
        g_lastCount = *g_count;
        char m[160]; char* p = addStr(m, "잊혀진 왕국 랜덤 원정 완료 - 던전 진척도 0 으로 처리함 (누적 ");
        p = addNum(p, g_lastCount); p = addStr(p, "회)"); *p = 0; Log(m);
    }
}
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { (void)ev; return 0; }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameW(0, g_log, 500);
        int n = 0; while (g_log[n]) n++;
        while (n && g_log[n - 1] != '\\') n--;
        const char* f = "hb_dxp.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
        Install();
    }
    return 1;
}
