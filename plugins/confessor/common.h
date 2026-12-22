// 원작 효과 적용 함수 호출 도우미 (Darkest.exe 0x6AE4C882)
#define RVA_FIND_EFFECT  0x4F3E50u   // Effect* FindEffect(?, const char* name)  (rcx 안 씀)
#define RVA_EFFECT_APPLY 0x4CB4D0u   // EffectApply(result*, prng*, performer, target, Effect*, float roll, bool, float mul, int, uint, bool, bool)
#define RVA_PRNG         0x2ADD250u  // 전투 prng_minstd 전역
#define RVA_PRNG_FLOAT   0x28FCD0u   // float prng(prng*) 0~1
#define RVA_RES_FREE     0x243C40u   // 결과 구조체 +8 의 vector 해제
typedef void* (*FindEffectFn)(void*, const char*);
typedef void* (*EffectApplyFn)(void* res, void* prng, void* perf, void* targ, void* eff, float roll, char b1, float mul, int src, u32 u, char b2, char b3);
typedef float (*PrngFloatFn)(void*);
typedef void (*ResFreeFn)(void*);
