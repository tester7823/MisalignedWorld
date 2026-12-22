// 흐릿한 경계선 - 몬스터 상태 줄 아이콘 플러그인 (hb_montray.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_montray.dll  (SDL2.dll 플러그인 로더가 자동으로 불러옴)
// 설정: mods\HazyBorder\dd_plugins\hb_montray.txt   한 줄에  <아이콘 기벽 id> <몬스터 클래스 id> [클래스 id ...]
// 로그: DarkestDungeon\_windows\win64\hb_montray.log
//
// 원리 (hb_fogtray 와 같은 '상태 줄 기벽 아이콘' 방식을 몬스터에게)
//  - 게임은 원정 시작 때 overlays\tray_quirk.<id>.png 를 모두 읽어 (해시, 텍스처) 목록을 만든다.
//  - 상태 줄 그리기 함수(exe+0x6FBF50)의 기벽 아이콘 분기(0x6FC6C9)는 '영웅이 아니면(r15=0) 숨김'.
//    → A: 그 자리에서 영웅이 아니고, 이 몬스터 클래스 id 가 설정과 맞으면 아이콘을 보이게 한다.
//  - 설명창(0x6FE7D0)도 '영웅이 아니면 건너뜀' → B: 우리 아이콘이면 계속 진행(이름 줄만).
//    설명 생성 함수(0x817F20)는 영웅이 필요해서 → C: 영웅이 없으면 그 호출만 건너뜀.
//    그래서 툴팁 내용은 str_quirk_name_<id> 한 곳에 줄바꿈으로 모두 적는다.
//  영웅·몬스터 데이터와 저장 파일은 바꾸지 않는다.
// Darkest.exe 빌드(0x6AE4C882)·원본 바이트가 다르면 아무 것도 바꾸지 않고 로그만 남김.

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef int BOOL; typedef unsigned long DWORD; typedef void* HANDLE; typedef unsigned long long SIZE_T;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
typedef struct { u16 y, mo, dw, d, h, mi, s, ms; } SYSTEMTIME_;
typedef struct { void* Base; void* AllocBase; DWORD AllocProt; u16 PartId; SIZE_T Size; DWORD State; DWORD Protect; DWORD Type; } MBI;

IMP void* WINAPI GetModuleHandleW(const u16*);
IMP DWORD WINAPI GetModuleFileNameW(void*, u16*, DWORD);
IMP BOOL  WINAPI DisableThreadLibraryCalls(void*);
IMP void* WINAPI VirtualAlloc(void*, SIZE_T, DWORD, DWORD);
IMP BOOL  WINAPI VirtualProtect(void*, SIZE_T, DWORD, DWORD*);
IMP SIZE_T WINAPI VirtualQuery(const void*, MBI*, SIZE_T);
IMP BOOL  WINAPI FlushInstructionCache(HANDLE, const void*, SIZE_T);
IMP HANDLE WINAPI GetCurrentProcess(void);
IMP HANDLE WINAPI CreateFileW(const u16*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
IMP BOOL  WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI CloseHandle(HANDLE);
IMP void  WINAPI GetLocalTime(SYSTEMTIME_*);

#define EXE_STAMP   0x6AE4C882u
#define RVA_A       0x6FC6C9u   // test r15,r15 / je hide / mov rdx,[r14+0x1B0]
#define RVA_A_CONT  0x6FC6D9u
#define RVA_SHOW    0x6FC11Au   // mov dil,1
#define RVA_HIDE    0x6FC11Du
#define RVA_B       0x6FE7D0u   // test r14,r14 / je skip / mov rdx,[rsi+0x1B0]
#define RVA_B_CONT  0x6FE7E0u
#define RVA_B_SKIP  0x6FD26Cu
#define RVA_C       0x6FE8BAu   // mov r9d,1 / mov r8,r14 / mov rdx,rbx / lea rcx,[rbp+0xB30]  (다음: call 0x817F20)
#define RVA_C_CALL  0x6FE8CDu
#define RVA_C_SKIP  0x6FE8E1u
#define OFF_MCLASS  0x1468u
#define OFF_CID     0x48u
static const u8 kA[16] = { 0x4D,0x85,0xFF, 0x0F,0x84,0x4B,0xFA,0xFF,0xFF, 0x49,0x8B,0x96,0xB0,0x01,0x00,0x00 };
static const u8 kB[16] = { 0x4D,0x85,0xF6, 0x0F,0x84,0x93,0xEA,0xFF,0xFF, 0x48,0x8B,0x96,0xB0,0x01,0x00,0x00 };
static const u8 kC[19] = { 0x41,0xB9,0x01,0x00,0x00,0x00, 0x4D,0x8B,0xC6, 0x48,0x8B,0xD3, 0x48,0x8D,0x8D,0x30,0x0B,0x00,0x00 };

#define MAXR 16
#define MAXC 4
static u32  g_hash[MAXR]; static char g_icon[MAXR][64]; static char g_cls[MAXR][MAXC][64]; static int g_ncls[MAXR]; static int g_n;
static u8* g_base; static int g_tried, g_ready;
static u16 g_log[520], g_cfg[520];
static char g_seen[16][64]; static int g_nseen; static int g_shownLog[MAXR];

void* memset(void* d, int c, SIZE_T n) { u8* p = d; while (n--) *p++ = (u8)c; return d; }
void* memcpy(void* d, const void* s, SIZE_T n) { u8* a = d; const u8* b = s; while (n--) *a++ = *b++; return d; }
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }
static u32 Hash(const char* s) { u32 h = 0; while (*s) h = h * 0x35 + (u8)*s++; return h; }
static int s_eq(const char* a, const char* b) { int i = 0; while (a[i] && a[i] == b[i]) i++; return a[i] == 0 && b[i] == 0; }

static void Log(const char* msg) {
    HANDLE h = CreateFileW(g_log, 4, 3, 0, 4, 0, 0);
    if (h == (HANDLE)(long long)-1) return;
    SYSTEMTIME_ st; GetLocalTime(&st);
    char t[16]; int n = 0, v[3] = { st.h, st.mi, st.s };
    t[n++] = '[';
    for (int i = 0; i < 3; i++) { t[n++] = (char)('0' + v[i] / 10); t[n++] = (char)('0' + v[i] % 10); t[n++] = i < 2 ? ':' : ']'; }
    t[n++] = ' ';
    DWORD w; WriteFile(h, t, n, &w, 0); WriteFile(h, msg, s_len(msg), &w, 0); WriteFile(h, "\r\n", 2, &w, 0);
    CloseHandle(h);
}
static char* addStr(char* p, const char* s) { while (*s) *p++ = *s++; return p; }
static void Log2(const char* a, const char* b) { char m[300]; char* p = addStr(m, a); int k = 0; while (b[k] && k < 120) *p++ = b[k++]; *p = 0; Log(m); }
static void LogHex(const char* a, u64 v) {
    char b[200]; int n = 0; for (; *a && n < 150; a++) b[n++] = *a;
    b[n++] = '0'; b[n++] = 'x'; int k = 60; while (k > 0 && !((v >> k) & 0xF)) k -= 4;
    for (; k >= 0; k -= 4) b[n++] = "0123456789ABCDEF"[(v >> k) & 0xF];
    b[n] = 0; Log(b);
}
static int Readable(const void* p, SIZE_T n) {
    MBI m; if (!p || !VirtualQuery(p, &m, sizeof m)) return 0;
    if (m.State != 0x1000 || (m.Protect & (0x01 | 0x100))) return 0;
    return (const u8*)p + n <= (const u8*)m.Base + m.Size;
}

static void LoadCfg(void) {
    HANDLE h = CreateFileW(g_cfg, 0x80000000 /*GENERIC_READ*/, 1, 0, 3 /*OPEN_EXISTING*/, 0, 0);
    if (h == (HANDLE)(long long)-1) { Log("설정 파일 hb_montray.txt 없음"); return; }
    static char buf[4096]; DWORD got = 0; ReadFile(h, buf, sizeof buf - 1, &got, 0); CloseHandle(h); buf[got] = 0;
    int i = 0;
    while (buf[i] && g_n < MAXR) {
        while (buf[i] == ' ' || buf[i] == '\t' || buf[i] == '\r' || buf[i] == '\n') i++;
        if (!buf[i]) break;
        if (buf[i] == '#') { while (buf[i] && buf[i] != '\n') i++; continue; }
        int tok = 0;
        while (buf[i] && buf[i] != '\n') {
            while (buf[i] == ' ' || buf[i] == '\t') i++;
            if (!buf[i] || buf[i] == '\r' || buf[i] == '\n') break;
            char w[64]; int k = 0;
            while (buf[i] && buf[i] != ' ' && buf[i] != '\t' && buf[i] != '\r' && buf[i] != '\n' && k < 63) w[k++] = buf[i++];
            w[k] = 0;
            if (tok == 0) { memcpy(g_icon[g_n], w, k + 1); g_hash[g_n] = Hash(w); }
            else if (g_ncls[g_n] < MAXC) { memcpy(g_cls[g_n][g_ncls[g_n]], w, k + 1); g_ncls[g_n]++; }
            tok++;
        }
        if (tok >= 2) { char m[400]; char* p = addStr(m, "아이콘 "); p = addStr(p, g_icon[g_n]); p = addStr(p, " →");
            for (int c = 0; c < g_ncls[g_n]; c++) { p = addStr(p, " "); p = addStr(p, g_cls[g_n][c]); } *p = 0; Log(m); g_n++; }
        else if (tok) { g_ncls[g_n] = 0; }
    }
}

static int FindIcon(u8* tray, u64 idx) {
    if (!Readable(tray + 0x1B0, 16)) return -1;
    u8* b = *(u8**)(tray + 0x1B0); u8* e = *(u8**)(tray + 0x1B8);
    if (!b || e <= b) return -1;
    u64 n = (u64)(e - b) / 0x18; if (idx >= n || !Readable(b + idx * 0x18, 4)) return -1;
    u32 h = *(u32*)(b + idx * 0x18);
    for (int r = 0; r < g_n; r++) if (g_hash[r] == h) return r;
    return -1;
}


// ---- [2026-12-11] 변형(variant) id 로도 맞추기: 설정에 "hb_knight_C" 처럼 '기본클래스_변형' 을 적으면 그 변형만 ----
// 클래스+0x48 은 기본 클래스 id(hb_knight)라 변형 구분이 안 됨 → 액터 구조체 안에서 "<기본id>_X" 문자열(SSO 인라인)을 한 번 찾아 위치를 기억
static int g_varOff = -1; static int g_varLogged;
static int IsVarStr(const char* s, const char* base) {   // base + '_' + [A-Za-z0-9]{1,3} + NUL
    int k = 0; while (base[k] && s[k] == base[k]) k++;
    if (base[k] || s[k] != '_') return 0;
    int j = k + 1, n = 0; while (n < 4 && ((s[j] >= 'A' && s[j] <= 'Z') || (s[j] >= 'a' && s[j] <= 'z') || (s[j] >= '0' && s[j] <= '9'))) { j++; n++; }
    return n >= 1 && n <= 3 && s[j] == 0;
}
static const char* VariantOf(u8* actor, const char* base) {
    if (g_varOff >= 0) {
        if (!Readable(actor + g_varOff, 32)) return 0;
        const char* s = (const char*)actor + g_varOff; return IsVarStr(s, base) ? s : 0;
    }
    if (!Readable(actor, 0x3000)) return 0;
    for (int off = 0; off < 0x3000 - 32; off += 8) {
        const char* s = (const char*)actor + off;
        if (s[0] == base[0] && IsVarStr(s, base)) {
            g_varOff = off;
            if (!g_varLogged) { g_varLogged = 1; char m[160]; char* p = addStr(m, "변형 id 위치 찾음 actor+"); int v = off; char t[8]; int q = 0; do { t[q++] = "0123456789ABCDEF"[v & 15]; v >>= 4; } while (v); *p++='0'; *p++='x'; while (q) *p++ = t[--q]; p = addStr(p, " : "); int i = 0; while (s[i] && i < 40) *p++ = s[i++]; *p = 0; Log(m); }
            return s;
        }
    }
    return 0;
}
static int TokMatch(u8* actor, const char* tok, const char* id) {
    if (s_eq(tok, id)) return 1;
    int k = 0; while (id[k] && tok[k] == id[k]) k++;
    if (id[k] || tok[k] != '_') return 0;        // 토큰이 '<기본id>_...' 꼴이 아니면 다른 클래스
    const char* v = VariantOf(actor, id);
    return v && s_eq(v, tok);
}

// A: 영웅이 아닌 액터의 기벽 아이콘 칸 → 1 이면 보임
static int __attribute__((used)) MonShow(u8* actor, u8* tray, u64 idx) {
    int r = FindIcon(tray, idx); if (r < 0) return 0;
    if (!Readable(actor + OFF_MCLASS, 8)) return 0;
    u8* cls = *(u8**)(actor + OFF_MCLASS);
    if (!cls || !Readable(cls + OFF_CID, 64)) return 0;
    const char* id = (const char*)cls + OFF_CID;
    int known = 0; for (int s = 0; s < g_nseen; s++) if (s_eq(g_seen[s], id)) known = 1;
    if (!known && g_nseen < 16) { int k = 0; while (id[k] && k < 63) { g_seen[g_nseen][k] = id[k]; k++; } g_seen[g_nseen][k] = 0; g_nseen++; Log2("상태 줄 몬스터 클래스: ", id); }
    for (int c = 0; c < g_ncls[r]; c++) if (TokMatch(actor, g_cls[r][c], id)) {
        if (!g_shownLog[r]) { g_shownLog[r] = 1; Log2("아이콘 표시: ", g_icon[r]); }
        return 1;
    }
    return 0;
}
// B: 영웅이 없는 설명창 → 1 이면 우리 아이콘이라 계속
static int __attribute__((used)) TipOK(u8* tray, u32 idx) { return FindIcon(tray, idx) >= 0; }

static u8* put(u8* p, const void* b, int n) { memcpy(p, b, n); return p + n; }
static u8* put64(u8* p, u64 v) { memcpy(p, &v, 8); return p + 8; }
static u8* jmpAbs(u8* p, u64 to) { static const u8 j[6] = { 0xFF,0x25,0,0,0,0 }; p = put(p, j, 6); return put64(p, to); }
static u8* callAbs(u8* p, u64 fn) {  // sub rsp,0x20 / mov rax,fn / call rax / add rsp,0x20
    p = put(p, "\x48\x83\xEC\x20", 4); p = put(p, "\x48\xB8", 2); p = put64(p, fn); p = put(p, "\xFF\xD0", 2); return put(p, "\x48\x83\xC4\x20", 4);
}
static int Patch(u32 rva, const u8* orig, int n, u8* stub) {
    u8* site = g_base + rva;
    DWORD old; if (!VirtualProtect(site, n, 0x40, &old)) return 0;
    u8 patch[32]; static const u8 j[6] = { 0xFF,0x25,0,0,0,0 }; memcpy(patch, j, 6); u64 to = (u64)stub; memcpy(patch + 6, &to, 8);
    for (int i = 14; i < n; i++) patch[i] = 0x90;
    memcpy(site, patch, n); VirtualProtect(site, n, old, &old); FlushInstructionCache(GetCurrentProcess(), site, n);
    (void)orig; return 1;
}

static int Install(void) {
    const struct { u32 rva; const u8* o; int n; } chk[3] = { { RVA_A, kA, 16 }, { RVA_B, kB, 16 }, { RVA_C, kC, 19 } };
    for (int c = 0; c < 3; c++) { u8* s = g_base + chk[c].rva; for (int i = 0; i < chk[c].n; i++) if (s[i] != chk[c].o[i]) { LogHex("원본 바이트가 달라 설치 안 함, 위치 ", chk[c].rva + i); return 0; } }
    u8* mem = (u8*)VirtualAlloc(0, 4096, 0x3000, 0x40); if (!mem) { Log("메모리 할당 실패"); return 0; }
    u8 *p, *j;
    // ---- A ----
    u8* sA = mem; p = sA;
    p = put(p, "\x4D\x85\xFF", 3);                 // test r15,r15
    p = put(p, "\x74\x00", 2); j = p;              // jz mon
    p = put(p, kA + 9, 7);                         // mov rdx,[r14+0x1B0]
    p = jmpAbs(p, (u64)(g_base + RVA_A_CONT));
    j[-1] = (u8)(p - j);
    p = put(p, "\x48\x89\xF1", 3);                 // mov rcx,rsi   (액터)
    p = put(p, "\x4C\x89\xF2", 3);                 // mov rdx,r14   (상태 줄 객체)
    p = put(p, "\x4D\x89\xE8", 3);                 // mov r8,r13    (목록 번호)
    p = callAbs(p, (u64)&MonShow);
    p = put(p, "\x85\xC0", 2);                     // test eax,eax
    p = put(p, "\x74\x00", 2); j = p;              // jz hide
    p = jmpAbs(p, (u64)(g_base + RVA_SHOW));
    j[-1] = (u8)(p - j);
    p = jmpAbs(p, (u64)(g_base + RVA_HIDE));
    // ---- B ----
    u8* sB = p;
    p = put(p, "\x4D\x85\xF6", 3);                 // test r14,r14
    p = put(p, "\x74\x00", 2); j = p;              // jz nohero
    u8* contB = 0; (void)contB;
    p = put(p, kB + 9, 7);                         // mov rdx,[rsi+0x1B0]
    p = jmpAbs(p, (u64)(g_base + RVA_B_CONT));
    j[-1] = (u8)(p - j);
    p = put(p, "\x48\x89\xF1", 3);                 // mov rcx,rsi
    p = put(p, "\x8B\x95\x70\x11\x00\x00", 6);     // mov edx,[rbp+0x1170]
    p = callAbs(p, (u64)&TipOK);
    p = put(p, "\x85\xC0", 2);
    p = put(p, "\x74\x00", 2); j = p;              // jz skip
    p = put(p, kB + 9, 7);                         // mov rdx,[rsi+0x1B0]
    p = jmpAbs(p, (u64)(g_base + RVA_B_CONT));
    j[-1] = (u8)(p - j);
    p = jmpAbs(p, (u64)(g_base + RVA_B_SKIP));
    // ---- C ----
    u8* sC = p;
    p = put(p, "\x4D\x85\xF6", 3);                 // test r14,r14
    p = put(p, "\x74\x00", 2); j = p;              // jz skipdesc
    p = put(p, kC, 19);                            // 원래 네 명령
    p = jmpAbs(p, (u64)(g_base + RVA_C_CALL));
    j[-1] = (u8)(p - j);
    p = jmpAbs(p, (u64)(g_base + RVA_C_SKIP));
    FlushInstructionCache(GetCurrentProcess(), mem, (SIZE_T)(p - mem));
    if (!Patch(RVA_A, kA, 16, sA) || !Patch(RVA_B, kB, 16, sB) || !Patch(RVA_C, kC, 19, sC)) { Log("코드 쓰기 실패"); return 0; }
    LogHex("후킹 3곳 완료, 스텁 ", (u64)mem);
    return 1;
}

static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    u32 stamp = *(u32*)(g_base + lfanew + 8);
    Log("몬스터 상태 줄 아이콘 플러그인 시작");
    if (stamp != EXE_STAMP) { LogHex("Darkest.exe 빌드가 달라 꺼짐, stamp=", stamp); return; }
    LoadCfg();
    if (!g_n) { Log("설정이 비어 꺼짐"); return; }
    g_ready = Install();
    Log(g_ready ? "준비 완료" : "준비 실패 - 아무 것도 바꾸지 않음");
}

__declspec(dllexport) void DDPLUG_OnFrame(void* window) { (void)window; if (!g_tried) Init(); }
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { (void)ev; return 0; }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

static void PathNear(u16* dst, const u16* exeDirSrc, const char* rel) {
    int n = 0; while (exeDirSrc[n]) { dst[n] = exeDirSrc[n]; n++; }
    for (int i = 0; rel[i]; i++) dst[n++] = (u16)rel[i];
    dst[n] = 0;
}
BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        u16 exe[520]; GetModuleFileNameW(0, exe, 500);
        int n = 0; while (exe[n]) n++; while (n && exe[n - 1] != '\\') n--; exe[n] = 0;   // exe 폴더
        PathNear(g_log, exe, "hb_montray.log");
        u16 me[520]; GetModuleFileNameW(h, me, 500);
        int m = 0; while (me[m]) m++; while (m && me[m - 1] != '\\') m--; me[m] = 0;       // dll 폴더
        PathNear(g_cfg, me, "hb_montray.txt");
    }
    return 1;
}
