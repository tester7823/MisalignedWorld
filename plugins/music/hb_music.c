// 흐릿한 경계선 - 음악 교체 플러그인 (hb_music.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_music.dll   설정: dd_plugins\music\music.txt   로그: _windows\win64\hb_music.log
//
// 원리
//  - audio\hazyborder.campaign.guid_overrides.json 에서 바꿀 음악 이벤트(예: mus_battle_hb_kingdom_room)를
//    가짜 GUID 로 돌려 둔다.
//  - 게임(Darkest.exe)의 fmodstudio import 표(IAT)를 가로채, 그 가짜 GUID 의 이벤트를 찾을 때
//    가짜 이벤트를 돌려주고, 게임이 그 이벤트를 start/stop/release 하면 ogg 를 반복 재생/서서히 정지한다.
//  - 볼륨 = 설정 볼륨 × 게임 '음악' 볼륨(vca:/music). 시작 0.6초 서서히 커짐, 멈출 때 2초 서서히 작아짐.
//  - 가짜 GUID 가 아닌 소리는 모두 원래 함수로 그대로 넘김 (hazy_border.dll 의 효과음 교체와 함께 동작).
//  - 2026-12-23: music.txt 5번째 칸 'vo: 초,초,..' = 선조 음성(로딩 화면 내레이션). 한 번만 재생, 게임 '음성' 볼륨(vca:/vo),
//    적힌 시각마다 FMOD 타임라인 표식 'Next' 콜백을 보내 게임 자막(str_vo_<경로>_<번호>)을 다음 줄로, 끝나면 'Stop'.

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef int BOOL; typedef unsigned long DWORD; typedef void* HANDLE; typedef unsigned long long SIZE_T;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
typedef struct { u16 y, mo, dw, d, h, mi, s, ms; } SYSTEMTIME_;

IMP void* WINAPI GetModuleHandleW(const u16*);
IMP DWORD WINAPI GetModuleFileNameW(void*, u16*, DWORD);
IMP BOOL  WINAPI DisableThreadLibraryCalls(void*);
IMP void* WINAPI GetProcAddress(void*, const char*);
IMP BOOL  WINAPI VirtualProtect(void*, SIZE_T, DWORD, DWORD*);
IMP HANDLE WINAPI CreateFileW(const u16*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
IMP BOOL  WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI CloseHandle(HANDLE);
IMP void  WINAPI GetLocalTime(SYSTEMTIME_*);
IMP u64   WINAPI GetTickCount64(void);
IMP DWORD WINAPI GetFileAttributesW(const u16*);

#define EXE_STAMP 0x6AE4C882u
#define RVA_STUDIO_SYS 0x1185220u   // Studio::System*
// fmodstudio IAT 칸 (Darkest.exe 0x6AE4C882)
#define IAT_releaseAll   0xC734B0u
#define IAT_getInstList  0xC734D8u
#define IAT_getEventByID 0xC734F8u
#define IAT_getDesc      0xC73548u
#define IAT_start        0xC73550u
#define IAT_stop         0xC73558u
#define IAT_getPbState   0xC73560u
#define IAT_release      0xC73568u
#define IAT_setParam     0xC73570u
#define IAT_setCallback  0xC73578u
#define IAT_getUserData  0xC73580u
#define IAT_setUserData  0xC73588u
#define IAT_getSampleLS  0xC73598u
#define IAT_getInstCount 0xC735A0u
#define IAT_createInst   0xC735A8u
#define IAT_getID        0xC735B0u

typedef struct { u32 d1; u16 d2, d3; u8 d4[8]; } GUID_;
typedef int (*F_getCore)(void*, void**);
typedef int (*F_getVCA)(void*, const char*, void**);
typedef int (*F_vcaGetVol)(void*, float*, float*);
typedef int (*F_createSound)(void*, const char*, u32, void*, void**);
typedef int (*F_playSound)(void*, void*, void*, int, void**);
typedef int (*F_chSetVol)(void*, float);
typedef int (*F_chSetPaused)(void*, int);
typedef int (*F_chStop)(void*);
typedef int (*F_chIsPlaying)(void*, u8*);
typedef int (*F_cb)(u32, void*, void*);
typedef int (*F_chGetPos)(void*, u32*, u32);

static F_getCore p_getCore; static F_getVCA p_getVCA; static F_vcaGetVol p_vcaGetVol;
static F_createSound p_createSound; static F_playSound p_playSound; static F_chSetVol p_chSetVol;
static F_chSetPaused p_chSetPaused; static F_chStop p_chStop; static F_chIsPlaying p_chIsPlaying; static F_chGetPos p_chGetPos;

static u8* g_base; static int g_tried, g_ready;
static u16 g_log[520], g_dir[520];
static void* g_core; static void* g_vca; static int g_vcaTried; static void* g_vcaVo;

#define MAXD 16
#define MAXI 16
typedef struct { GUID_ id; u16 path[520]; char path8[1600]; float vol; void* sound; char name[64]; int vo; int nmk; float mk[24]; } Desc;   // vo=1: 선조 음성(한 번 재생, vca:/vo, 자막 신호)
typedef struct { int used; int d; void* ch; int state; float fade; int stopping; int released; F_cb cb; u32 mask; void* user; int mkNext; } Inst;
enum { PB_PLAYING = 0, PB_STOPPED = 2, PB_STARTING = 3, PB_STOPPING = 4 };
static Desc g_desc[MAXD]; static int g_nd;
static Inst g_inst[MAXI];

// 원래 함수
static int (*o_getEventByID)(void*, const GUID_*, void**);
static int (*o_createInst)(void*, void**);
static int (*o_getID)(void*, GUID_*);
static int (*o_getSampleLS)(void*, int*);
static int (*o_getInstCount)(void*, int*);
static int (*o_getInstList)(void*, void**, int, int*);
static int (*o_releaseAll)(void*);
static int (*o_getDesc)(void*, void**);
static int (*o_start)(void*);
static int (*o_stop)(void*, int);
static int (*o_getPbState)(void*, int*);
static int (*o_release)(void*);
static int (*o_setParam)(void*, const char*, float, int);
static int (*o_setCallback)(void*, void*, u32);
static int (*o_getUserData)(void*, void**);
static int (*o_setUserData)(void*, void*);

void* memset(void* d, int c, SIZE_T n) { u8* p = d; while (n--) *p++ = (u8)c; return d; }
void* memcpy(void* d, const void* s, SIZE_T n) { u8* a = d; const u8* b = s; while (n--) *a++ = *b++; return d; }
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }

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
static void Log2(const char* a, const char* b) { char buf[320]; int n = 0; for (; *a && n < 150; a++) buf[n++] = *a; for (; b && *b && n < 318; b++) buf[n++] = *b; buf[n] = 0; Log(buf); }
static void LogNum(const char* a, long long v) {
    char b[200]; int n = 0; for (; *a && n < 150; a++) b[n++] = *a;
    if (v < 0) { b[n++] = '-'; v = -v; }
    char t[24]; int k = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k) b[n++] = t[--k]; b[n] = 0; Log(b);
}

static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static int ParseGuid(const char* s, GUID_* g) {   // {xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx}
    u8 b[16]; int k = 0;
    for (; *s && k < 32; s++) { int v = hexv(*s); if (v < 0) continue; if (k & 1) b[k / 2] |= (u8)v; else b[k / 2] = (u8)(v << 4); k++; }
    if (k != 32) return 0;
    g->d1 = (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
    g->d2 = (u16)(b[4] << 8 | b[5]); g->d3 = (u16)(b[6] << 8 | b[7]);
    for (int i = 0; i < 8; i++) g->d4[i] = b[8 + i];
    return 1;
}
static int GuidEq(const GUID_* a, const GUID_* b) { const u8* x = (const u8*)a; const u8* y = (const u8*)b; for (int i = 0; i < 16; i++) if (x[i] != y[i]) return 0; return 1; }
static float ParseF(const char* s) { float v = 0, f = 0.1f; int dot = 0; for (; *s; s++) { if (*s == '.') dot = 1; else if (*s >= '0' && *s <= '9') { if (dot) { v += (*s - '0') * f; f *= 0.1f; } else v = v * 10 + (*s - '0'); } } return v; }

static void trim(char* s) { int n = s_len(s); while (n && (s[n-1] == ' ' || s[n-1] == '\t' || s[n-1] == '\r')) s[--n] = 0; int i = 0; while (s[i] == ' ' || s[i] == '\t') i++; if (i) { int j = 0; while ((s[j] = s[j + i])) j++; } }

static void ToUtf8(const u16* w, char* o, int cap);
static void LoadConfig(void) {
    u16 p[520]; int n = 0; while (g_dir[n]) { p[n] = g_dir[n]; n++; }
    const char* f = "\\music\\music.txt"; for (int i = 0; f[i]; i++) p[n++] = (u16)f[i]; p[n] = 0;
    HANDLE h = CreateFileW(p, 0x80000000, 1, 0, 3, 0, 0);
    if (h == (HANDLE)(long long)-1) { Log("music\\music.txt 없음 - 꺼짐"); return; }
    static char buf[8192]; DWORD r = 0; ReadFile(h, buf, sizeof buf - 1, &r, 0); CloseHandle(h); buf[r] = 0;
    char* s = buf; if ((u8)s[0] == 0xEF) s += 3;
    while (*s && g_nd < MAXD) {
        char* e = s; while (*e && *e != '\n') e++; char c = *e; *e = 0;
        char line[600]; int L = 0; while (s[L] && L < 599) { line[L] = s[L]; L++; } line[L] = 0; trim(line);
        if (line[0] && line[0] != '#') {
            char* parts[5] = { line, 0, 0, 0, 0 }; int np = 1;
            for (char* q = line; *q && np < 5; q++) if (*q == '|') { *q = 0; parts[np++] = q + 1; }
            for (int i = 0; i < np; i++) trim(parts[i]);
            Desc* d = &g_desc[g_nd]; memset(d, 0, sizeof *d);
            if (np >= 2 && ParseGuid(parts[0], &d->id)) {
                int m = 0; while (g_dir[m]) { d->path[m] = g_dir[m]; m++; }
                const char* sub = "\\music\\"; for (int i = 0; sub[i]; i++) d->path[m++] = (u16)sub[i];
                for (int i = 0; parts[1][i] && m < 510; i++) d->path[m++] = (u16)(u8)parts[1][i];   // 파일 이름은 영문
                d->path[m] = 0;
                d->vol = np >= 3 ? ParseF(parts[2]) : 0.8f;
                int k = 0; if (np >= 4) for (; parts[3][k] && k < 63; k++) d->name[k] = parts[3][k]; d->name[k] = 0;
                // 5번째 칸 'vo: 5.46, 8.46, ...' = 선조 음성. 숫자 = 다음 자막으로 넘길 시각(초) -> 게임 자막 'Next' 신호
                if (np >= 5 && parts[4][0] == 'v' && parts[4][1] == 'o') {
                    d->vo = 1; char* q = parts[4] + 2;
                    while (*q && d->nmk < 24) {
                        while (*q && !(*q >= '0' && *q <= '9')) q++;
                        if (!*q) break;
                        char num[32]; int t = 0; while (((*q >= '0' && *q <= '9') || *q == '.') && t < 31) num[t++] = *q++; num[t] = 0;
                        d->mk[d->nmk++] = ParseF(num);
                    }
                }
                if (GetFileAttributesW(d->path) == 0xFFFFFFFF) Log2("  음악 파일 없음: ", parts[1]);
                else { ToUtf8(d->path, d->path8, sizeof d->path8); Log2("  등록: ", d->path8); g_nd++; }
            }
        }
        if (!c) break; s = e + 1;
    }
    LogNum("음악 교체 ", g_nd);
}

static void ToUtf8(const u16* w, char* o, int cap) {   // FMOD 2.x 는 경로를 UTF-8 로 받음 (FMOD_UNICODE 없음)
    int n = 0;
    for (; *w && n < cap - 4; w++) {
        u32 c = *w;
        if (c >= 0xD800 && c <= 0xDBFF && w[1] >= 0xDC00 && w[1] <= 0xDFFF) { c = 0x10000 + ((c - 0xD800) << 10) + (w[1] - 0xDC00); w++; }
        if (c < 0x80) o[n++] = (char)c;
        else if (c < 0x800) { o[n++] = (char)(0xC0 | c >> 6); o[n++] = (char)(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { o[n++] = (char)(0xE0 | c >> 12); o[n++] = (char)(0x80 | ((c >> 6) & 0x3F)); o[n++] = (char)(0x80 | (c & 0x3F)); }
        else { o[n++] = (char)(0xF0 | c >> 18); o[n++] = (char)(0x80 | ((c >> 12) & 0x3F)); o[n++] = (char)(0x80 | ((c >> 6) & 0x3F)); o[n++] = (char)(0x80 | (c & 0x3F)); }
    }
    o[n] = 0;
}
static Desc* AsDesc(void* p) { Desc* d = (Desc*)p; return (d >= g_desc && d < g_desc + MAXD) ? d : 0; }
static Inst* AsInst(void* p) { Inst* i = (Inst*)p; return (i >= g_inst && i < g_inst + MAXI && i->used) ? i : 0; }

static void EnsureCore(void) {
    if (g_core) return;
    void* sys = *(void**)(g_base + RVA_STUDIO_SYS);
    if (sys && p_getCore && p_getCore(sys, &g_core) != 0) g_core = 0;
    if (!g_vcaTried && sys && p_getVCA) { g_vcaTried = 1; if (p_getVCA(sys, "vca:/music", &g_vca) != 0) { g_vca = 0; Log("vca:/music 못 찾음 - 게임 음악 볼륨 미적용"); }
        if (p_getVCA(sys, "vca:/vo", &g_vcaVo) != 0) { g_vcaVo = 0; Log("vca:/vo 못 찾음 - 음성 볼륨 미적용"); } }
}
static float MusicVol(void) {
    float v = 1, fv = 1;
    if (g_vca && p_vcaGetVol && p_vcaGetVol(g_vca, &v, &fv) == 0) return v < 0 ? 0 : v > 1 ? 1 : v;
    return 1;
}
static float VoVol(void) {
    float v = 1, fv = 1;
    if (g_vcaVo && p_vcaGetVol && p_vcaGetVol(g_vcaVo, &v, &fv) == 0) return v < 0 ? 0 : v > 1 ? 1 : v;
    return 1;
}
static void ApplyVol(Inst* in) { if (in->ch) p_chSetVol(in->ch, g_desc[in->d].vol * (g_desc[in->d].vo ? VoVol() : MusicVol()) * in->fade); }
// 게임 자막은 FMOD 타임라인 표식 콜백(0x800)의 이름 'Next'(다음 줄)·'Stop'(숨김)으로 넘어감 (exe+0x402E80)
static void FireMarker(Inst* in, const char* name, int ms) {
    if (!in->cb || !(in->mask & 0x800)) return;
    struct { const char* name; int position; } p = { name, ms };
    in->cb(0x800, in, &p);
}

// ---------------- 가로채는 함수들 ----------------
static int H_getEventByID(void* sys, const GUID_* id, void** out) {
    if (id && out) for (int i = 0; i < g_nd; i++) if (GuidEq(id, &g_desc[i].id)) { *out = &g_desc[i]; return 0; }
    return o_getEventByID(sys, id, out);
}
static int H_getID(void* d, GUID_* g) { Desc* x = AsDesc(d); if (x) { if (g) *g = x->id; return 0; } return o_getID(d, g); }
static int H_getSampleLS(void* d, int* s) { if (AsDesc(d)) { if (s) *s = 3; return 0; } return o_getSampleLS(d, s); }
static int H_getInstCount(void* d, int* n) {
    Desc* x = AsDesc(d); if (!x) return o_getInstCount(d, n);
    int c = 0; for (int i = 0; i < MAXI; i++) if (g_inst[i].used && g_desc + g_inst[i].d == x && !g_inst[i].released) c++;
    if (n) *n = c; return 0;
}
static int H_getInstList(void* d, void** arr, int cap, int* n) {
    Desc* x = AsDesc(d); if (!x) return o_getInstList(d, arr, cap, n);
    int c = 0; for (int i = 0; i < MAXI && c < cap; i++) if (g_inst[i].used && g_desc + g_inst[i].d == x && !g_inst[i].released) arr[c++] = &g_inst[i];
    if (n) *n = c; return 0;
}
static int H_releaseAll(void* d) {
    Desc* x = AsDesc(d); if (!x) return o_releaseAll(d);
    for (int i = 0; i < MAXI; i++) if (g_inst[i].used && g_desc + g_inst[i].d == x) g_inst[i].released = 1;
    return 0;
}
static int H_createInst(void* d, void** out) {
    Desc* x = AsDesc(d); if (!x) return o_createInst(d, out);
    for (int i = 0; i < MAXI; i++) if (!g_inst[i].used) {
        Inst* in = &g_inst[i]; memset(in, 0, sizeof *in);
        in->used = 1; in->d = (int)(x - g_desc); in->state = PB_STOPPED;
        if (out) *out = in; return 0;
    }
    Log("인스턴스 자리가 모자람"); return 30; /* FMOD_ERR_MEMORY 비슷하게 */
}
static int H_getDesc(void* p, void** d) { Inst* in = AsInst(p); if (in) { if (d) *d = &g_desc[in->d]; return 0; } return o_getDesc(p, d); }
static int H_start(void* p) {
    Inst* in = AsInst(p); if (!in) return o_start(p);
    EnsureCore(); Desc* x = &g_desc[in->d];
    if (!g_core) { Log("FMOD 코어를 못 찾음"); return 0; }
    for (int i = 0; i < MAXI; i++) if (&g_inst[i] != in && g_inst[i].used && g_inst[i].d == in->d && g_inst[i].ch) { p_chStop(g_inst[i].ch); g_inst[i].ch = 0; g_inst[i].state = PB_STOPPED; }  // 스트림은 한 번에 하나
    if (!x->sound) {
        int r = p_createSound(g_core, x->path8, (x->vo ? 0x1 : 0x2) | 0x8 | 0x80 /*LOOP_OFF 또는 LOOP_NORMAL|2D|CREATESTREAM*/, 0, &x->sound);
        if (r != 0) { LogNum("음악 열기 실패, FMOD 오류 ", r); Log2("  경로: ", x->path8); x->sound = 0; return 0; }
    }
    if (in->ch) { p_chStop(in->ch); in->ch = 0; }
    int r = p_playSound(g_core, x->sound, 0, 1, &in->ch);
    if (r != 0) { LogNum("음악 재생 실패, FMOD 오류 ", r); in->ch = 0; return 0; }
    in->fade = x->vo ? 1.0f : 0; in->stopping = 0; in->state = PB_PLAYING; in->mkNext = 0;
    if (x->vo) LogNum("  음성 자막 신호 받는지(콜백 mask 에 0x800): ", (in->cb && (in->mask & 0x800)) ? 1 : 0);
    ApplyVol(in); p_chSetPaused(in->ch, 0);
    Log2("재생 시작: ", x->name[0] ? x->name : "음악");
    return 0;
}
static int H_stop(void* p, int mode) {
    Inst* in = AsInst(p); if (!in) return o_stop(p, mode);
    if (in->state == PB_STOPPED) return 0;
    if (mode == 1 || !in->ch) { if (in->ch) p_chStop(in->ch); in->ch = 0; in->state = PB_STOPPED; }
    else { in->stopping = 1; in->state = PB_STOPPING; }
    Log(mode == 1 ? "음악 바로 멈춤" : "음악 서서히 멈춤");
    return 0;
}
static int H_getPbState(void* p, int* s) { Inst* in = AsInst(p); if (in) { if (s) *s = in->state; return 0; } return o_getPbState(p, s); }
static int H_release(void* p) { Inst* in = AsInst(p); if (in) { in->released = 1; return 0; } return o_release(p); }
static int H_setParam(void* p, const char* n, float v, int ig) { if (AsInst(p)) return 0; return o_setParam(p, n, v, ig); }
static int H_setCallback(void* p, void* cb, u32 mask) { Inst* in = AsInst(p); if (in) { in->cb = (F_cb)cb; in->mask = mask; return 0; } return o_setCallback(p, cb, mask); }
static int H_getUserData(void* p, void** u) { Inst* in = AsInst(p); if (in) { if (u) *u = in->user; return 0; } return o_getUserData(p, u); }
static int H_setUserData(void* p, void* u) { Inst* in = AsInst(p); if (in) { in->user = u; return 0; } return o_setUserData(p, u); }

static int PatchIAT(u32 rva, void* hook, void** orig) {
    void** slot = (void**)(g_base + rva);
    DWORD old; if (!VirtualProtect(slot, 8, 0x04, &old)) return 0;
    *orig = *slot; *slot = hook;
    VirtualProtect(slot, 8, old, &old);
    return *orig != 0;
}

static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    Log("음악 교체 플러그인 시작");
    if (*(u32*)(g_base + lfanew + 8) != EXE_STAMP) { Log("Darkest.exe 빌드가 달라 꺼짐"); return; }
    static const u16 wst[] = { 'f','m','o','d','s','t','u','d','i','o','.','d','l','l',0 }, wco[] = { 'f','m','o','d','.','d','l','l',0 };
    void* st = GetModuleHandleW(wst); void* co = GetModuleHandleW(wco);
    if (!st || !co) { Log("fmodstudio.dll / fmod.dll 이 안 보임"); return; }
    p_getCore = (F_getCore)GetProcAddress(st, "?getCoreSystem@System@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAPEAV13@@Z");
    p_getVCA = (F_getVCA)GetProcAddress(st, "?getVCA@System@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEBDPEAPEAVVCA@23@@Z");
    p_vcaGetVol = (F_vcaGetVol)GetProcAddress(st, "?getVolume@VCA@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAM0@Z");
    p_createSound = (F_createSound)GetProcAddress(co, "?createSound@System@FMOD@@QEAA?AW4FMOD_RESULT@@PEBDIPEAUFMOD_CREATESOUNDEXINFO@@PEAPEAVSound@2@@Z");
    p_playSound = (F_playSound)GetProcAddress(co, "?playSound@System@FMOD@@QEAA?AW4FMOD_RESULT@@PEAVSound@2@PEAVChannelGroup@2@_NPEAPEAVChannel@2@@Z");
    p_chSetVol = (F_chSetVol)GetProcAddress(co, "?setVolume@ChannelControl@FMOD@@QEAA?AW4FMOD_RESULT@@M@Z");
    p_chSetPaused = (F_chSetPaused)GetProcAddress(co, "?setPaused@ChannelControl@FMOD@@QEAA?AW4FMOD_RESULT@@_N@Z");
    p_chStop = (F_chStop)GetProcAddress(co, "?stop@ChannelControl@FMOD@@QEAA?AW4FMOD_RESULT@@XZ");
    p_chIsPlaying = (F_chIsPlaying)GetProcAddress(co, "?isPlaying@ChannelControl@FMOD@@QEAA?AW4FMOD_RESULT@@PEA_N@Z");
    p_chGetPos = (F_chGetPos)GetProcAddress(co, "?getPosition@Channel@FMOD@@QEAA?AW4FMOD_RESULT@@PEAII@Z");
    if (!p_chGetPos) Log("Channel::getPosition 못 찾음 - 음성 자막 넘김 꺼짐");
    if (!p_getCore || !p_createSound || !p_playSound || !p_chSetVol || !p_chSetPaused || !p_chStop || !p_chIsPlaying) { Log("FMOD 함수를 못 찾음"); return; }
    LoadConfig();
    if (!g_nd) return;
    int ok = 1;
    ok &= PatchIAT(IAT_getEventByID, (void*)H_getEventByID, (void**)&o_getEventByID);
    ok &= PatchIAT(IAT_createInst, (void*)H_createInst, (void**)&o_createInst);
    ok &= PatchIAT(IAT_getID, (void*)H_getID, (void**)&o_getID);
    ok &= PatchIAT(IAT_getSampleLS, (void*)H_getSampleLS, (void**)&o_getSampleLS);
    ok &= PatchIAT(IAT_getInstCount, (void*)H_getInstCount, (void**)&o_getInstCount);
    ok &= PatchIAT(IAT_getInstList, (void*)H_getInstList, (void**)&o_getInstList);
    ok &= PatchIAT(IAT_releaseAll, (void*)H_releaseAll, (void**)&o_releaseAll);
    ok &= PatchIAT(IAT_getDesc, (void*)H_getDesc, (void**)&o_getDesc);
    ok &= PatchIAT(IAT_start, (void*)H_start, (void**)&o_start);
    ok &= PatchIAT(IAT_stop, (void*)H_stop, (void**)&o_stop);
    ok &= PatchIAT(IAT_getPbState, (void*)H_getPbState, (void**)&o_getPbState);
    ok &= PatchIAT(IAT_release, (void*)H_release, (void**)&o_release);
    ok &= PatchIAT(IAT_setParam, (void*)H_setParam, (void**)&o_setParam);
    ok &= PatchIAT(IAT_setCallback, (void*)H_setCallback, (void**)&o_setCallback);
    ok &= PatchIAT(IAT_getUserData, (void*)H_getUserData, (void**)&o_getUserData);
    ok &= PatchIAT(IAT_setUserData, (void*)H_setUserData, (void**)&o_setUserData);
    g_ready = ok;
    Log(ok ? "준비 완료" : "import 표 가로채기 실패");
}

__declspec(dllexport) void DDPLUG_OnFrame(void* window) {
    (void)window;
    if (!g_tried) Init();
    if (!g_ready) return;
    static u64 last; u64 now = GetTickCount64(); float dt = last ? (float)(now - last) / 1000.0f : 0; last = now;
    if (dt > 0.25f) dt = 0.25f;
    for (int i = 0; i < MAXI; i++) {
        Inst* in = &g_inst[i]; if (!in->used) continue;
        if (in->ch) {
            if (g_desc[in->d].vo && !in->stopping && p_chGetPos) {
                u32 ms = 0; Desc* x = &g_desc[in->d];
                if (p_chGetPos(in->ch, &ms, 1 /*FMOD_TIMEUNIT_MS*/) == 0)
                    while (in->mkNext < x->nmk && (float)ms >= x->mk[in->mkNext] * 1000.0f) { FireMarker(in, "Next", (int)ms); in->mkNext++; }
            }
            if (in->stopping) { in->fade -= dt / (g_desc[in->d].vo ? 0.3f : 2.0f); if (in->fade <= 0) { in->fade = 0; p_chStop(in->ch); in->ch = 0; in->state = PB_STOPPED; in->stopping = 0; } }
            else if (in->fade < 1) { in->fade += dt / 0.6f; if (in->fade > 1) in->fade = 1; }
            if (in->ch) { u8 pl = 0; if (p_chIsPlaying(in->ch, &pl) != 0 || !pl) { in->ch = 0; in->state = PB_STOPPED; if (g_desc[in->d].vo) { FireMarker(in, "Stop", 0); Log("음성 끝"); } } else ApplyVol(in); }
        }
        if (in->released && in->state == PB_STOPPED) {
            F_cb cb = in->cb; u32 mask = in->mask;
            in->used = 0;                                  // 먼저 비우고
            if (cb && (mask & 0x2)) cb(0x2, in, 0);         // DESTROYED 알림 (게임의 인스턴스 목록에서 빠짐)
        }
    }
}
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { (void)ev; return 0; }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameW(h, g_dir, 500);
        int n = 0; while (g_dir[n]) n++;
        while (n && g_dir[n - 1] != '\\' && g_dir[n - 1] != '/') n--;
        if (n) g_dir[n - 1] = 0;
        GetModuleFileNameW(0, g_log, 500);
        n = 0; while (g_log[n]) n++;
        while (n && g_log[n - 1] != '\\') n--;
        const char* f = "hb_music.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
    }
    return 1;
}
