/*
 * Length-agnostic SIMD vectorization library
 *
 * Supported extensions:
 *  - x86: SSE2, AVX2, AVX512F
 *  - ARM: NEON (v7), SVE
 *  - RISC-V: RVV (V)
 *  - WASM: SIMD128 (relaxed)
 */

#ifndef STRIDE_H
#define STRIDE_H

#include <SDL3/SDL.h>

#ifdef __SSE2__
#include <immintrin.h>
#endif

#ifdef __ARM_FEATURE_SVE
#include <arm_sve.h>
#endif

#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

#ifdef __riscv_v_intrinsic
#include <riscv_vector.h>
#endif

#ifdef __wasm_relaxed_simd__
#include <wasm_simd128.h>
#endif

#ifdef __x86_64__
#if defined(__clang__) || defined(__INTEL_LLVM_COMPILER)
    #define SD_CALL  __regcall
#endif
#endif

#ifndef SD_CALL
    #define SD_CALL
#endif

#define SD_DEFINE_TYPES_FIXED(suffix,float_type,int_type,mask_type)  \
    typedef float_type sd_float_##suffix;                            \
    typedef int_type sd_int_##suffix;                                \
    typedef mask_type sd_mask_##suffix;                              \
                                                                     \
    typedef struct sd_vec2_##suffix {                                \
        sd_float_##suffix x, y;                                      \
    } sd_vec2_##suffix;                                              \
                                                                     \
    typedef struct sd_vec3_##suffix {                                \
        sd_float_##suffix x, y, z;                                   \
    } sd_vec3_##suffix;                                              \
                                                                     \
    typedef struct sd_vec4_##suffix {                                \
        sd_float_##suffix x, y, z, w;                                \
    } sd_vec4_##suffix;

#define SD_DEFINE_TYPES_SCALABLE(suffix,float_type,floatx2_type,floatx3_type,floatx4_type,int_type,mask_type)  \
    typedef float_type sd_float_##suffix;                                                                      \
    typedef floatx2_type sd_vec2_##suffix;                                                                     \
    typedef floatx3_type sd_vec3_##suffix;                                                                     \
    typedef floatx4_type sd_vec4_##suffix;                                                                     \
    typedef int_type sd_int_##suffix;                                                                          \
    typedef mask_type sd_mask_##suffix;

#define SD_TYPEDEFS(suffix)              \
    typedef sd_mask_##suffix sd_mask;    \
    typedef sd_int_##suffix sd_int;      \
    typedef sd_float_##suffix sd_float;  \
    typedef sd_vec2_##suffix sd_vec2;    \
    typedef sd_vec3_##suffix sd_vec3;    \
    typedef sd_vec4_##suffix sd_vec4;

SD_DEFINE_TYPES_FIXED(scalar, float, int32_t, bool)

#ifdef __AVX512F__
    #define SD_VARIANT(fnname)  fnname##_avx512f
    SD_DEFINE_TYPES_FIXED(avx512f, __m512, __m512i, __mmask16)
    SD_TYPEDEFS(avx512f)
#elifdef __AVX2__
    #define SD_VARIANT(fnname)  fnname##_avx2
    SD_DEFINE_TYPES_FIXED(avx2, __m256, __m256i, __m256i)
    SD_TYPEDEFS(avx2)
#elifdef __SSE2__
    #define SD_VARIANT(fnname)  fnname##_sse2
    SD_DEFINE_TYPES_FIXED(sse2, __m128, __m128i, __m128i)
    SD_TYPEDEFS(sse2)
#elifdef __ARM_FEATURE_SVE
    #define SD_VARIANT(fnname)  fnname##_sve
    SD_DEFINE_TYPES_SCALABLE(sve, svfloat32_t, svfloat32x2_t, svfloat32x3_t, svfloat32x4_t, svint32_t, svbool_t)
    SD_TYPEDEFS(sve)
#elifdef __ARM_NEON
    #define SD_VARIANT(fnname)  fnname##_neon
    SD_DEFINE_TYPES_FIXED(neon, float32x4_t, int32x4_t, uint32x4_t)
    SD_TYPEDEFS(neon)
#elifdef __riscv_v
    /* LMUL=2 will be used for all internal RVV types, which is the maximum allowed for NFIELD=4 tuples used by sd_vec4 */
    /* vbool16_t is used as the mask type to account for the length multipler */
    #define SD_VARIANT(fnname)  fnname##_rvv
    SD_DEFINE_TYPES_SCALABLE(rvv, vfloat32m2_t, vfloat32m2x2_t, vfloat32m2x3_t, vfloat32m2x4_t, vint32m2_t, vbool16_t)
    SD_TYPEDEFS(rvv)
#elifdef __wasm_relaxed_simd__
    #define SD_VARIANT(fnname)  fnname##_simd128
    SD_DEFINE_TYPES_FIXED(simd128, v128_t, v128_t, v128_t)
    SD_TYPEDEFS(simd128)
#else
    #define SD_SCALAR
    #define SD_VARIANT(fnname)  fnname##_scalar
    SD_TYPEDEFS(scalar)
#endif

#define SD_PARAMS(...)                 __VA_OPT__(SD_PARAM1(__VA_ARGS__))
#define SD_PARAM1(type,name,...)       typeof(type) name __VA_OPT__(, SD_PARAM2(__VA_ARGS__))
#define SD_PARAM2(type,name,...)       typeof(type) name __VA_OPT__(, SD_PARAM3(__VA_ARGS__))
#define SD_PARAM3(type,name,...)       typeof(type) name __VA_OPT__(, SD_PARAM4(__VA_ARGS__))
#define SD_PARAM4(type,name,...)       typeof(type) name __VA_OPT__(, SD_PARAM5(__VA_ARGS__))
#define SD_PARAM5(type,name,...)       typeof(type) name __VA_OPT__(, SD_PARAM6(__VA_ARGS__))
#define SD_PARAM6(type,name,...)       typeof(type) name __VA_OPT__(, SD_PARAM7(__VA_ARGS__))
#define SD_PARAM7(type,name,...)       typeof(type) name __VA_OPT__(, SD_PARAM8(__VA_ARGS__))
#define SD_PARAM8(type,name,...)       typeof(type) name

#define SD_PARAM_NAMES(...)            __VA_OPT__(SD_PARAM_NAME1(__VA_ARGS__))
#define SD_PARAM_NAME1(type,name,...)  name __VA_OPT__(, SD_PARAM_NAME2(__VA_ARGS__))
#define SD_PARAM_NAME2(type,name,...)  name __VA_OPT__(, SD_PARAM_NAME3(__VA_ARGS__))
#define SD_PARAM_NAME3(type,name,...)  name __VA_OPT__(, SD_PARAM_NAME4(__VA_ARGS__))
#define SD_PARAM_NAME4(type,name,...)  name __VA_OPT__(, SD_PARAM_NAME5(__VA_ARGS__))
#define SD_PARAM_NAME5(type,name,...)  name __VA_OPT__(, SD_PARAM_NAME6(__VA_ARGS__))
#define SD_PARAM_NAME6(type,name,...)  name __VA_OPT__(, SD_PARAM_NAME7(__VA_ARGS__))
#define SD_PARAM_NAME7(type,name,...)  name __VA_OPT__(, SD_PARAM_NAME8(__VA_ARGS__))
#define SD_PARAM_NAME8(type,name,...)  name

#ifdef SD_DISPATCH_STATIC

#ifdef __AVX512F__
    #define SD_SELECT(fnname)  ( fnname##_avx512f )
#elifdef __AVX2__
    #define SD_SELECT(fnname)  ( fnname##_avx2 )
#elifdef __SSE2__
    #define SD_SELECT(fnname)  ( fnname##_sse2 )
#elifdef __ARM_FEATURE_SVE
    #define SD_SELECT(fnname)  ( fnname##_sve )
#elifdef __ARM_NEON
    #define SD_SELECT(fnname)  ( fnname##_neon )
#elifdef __riscv_v
    #define SD_SELECT(fnname)  ( fnname##_rvv )
#elifdef __wasm_relaxed_simd__
    #define SD_SELECT(fnname)  ( fnname##_simd128 )
#else
    #define SD_SELECT(fnname)  ( fnname##_scalar )
#endif

#elifdef SD_DISPATCH_DYNAMIC

#ifdef __x86_64__
#ifdef __AVX512F__
    #define SD_SELECT(fnname)  ( fnname##_avx512f )
#elifdef __AVX2__
    #define SD_SELECT(fnname)  ( SDL_HasAVX512F() ? fnname##_avx512f : fnname##_avx2 )
#else
    #define SD_SELECT(fnname)  ( SDL_HasAVX512F() ? fnname##_avx512f : SDL_HasAVX2() ? fnname##_avx2 : fnname##_sse2 )
#endif
#endif /* __x86_64__ */

#ifdef __i386__
#ifdef __SSE2__
    #define SD_SELECT(fnname)  ( fnname##_sse2 )
#else
    #define SD_SELECT(fnname)  ( SDL_HasSSE2() ? fnname##_sse2 : fnname##_scalar )
#endif
#endif /* __i386__ */

#ifdef __aarch64__
#ifdef __ARM_FEATURE_SVE
    #define SD_SELECT(fnname)  ( fnname##_sve )
#else
    #define SD_SELECT(fnname)  ( __builtin_cpu_supports("sve") ? fnname##_sve : fnname##_neon )
#endif
#endif /* __aarch64__ */

#ifdef __arm__
#ifdef __ARM_NEON
    #define SD_SELECT(fnname)  ( fnname##_neon )
#else
    #define SD_SELECT(fnname)  ( SDL_HasNEON() ? fnname##_neon : fnname##_scalar )
#endif
#endif /* __arm__ */

#ifdef __riscv
    #error "Dynamic dispatch for RISC-V is not supported yet. Please configure static dispatch for RISC-V targets"
#endif /* __riscv */

#ifdef __wasm_relaxed_simd__
    #define SD_SELECT(fnname)  ( fnname##_simd128 )
#endif /* __wasm_relaxed_simd__ */

#ifndef SD_SELECT
    #define SD_SELECT(fnname)  ( fnname##_scalar )
#endif /* Unknown architecture */

#else
    #error "Vectorization dispatch method not defined. Define either SD_DISPATCH_STATIC or SD_DISPATCH_DYNAMIC"

#endif /* SD_DISPATCH */

#define SD_DECLARE_ATTR(attr,rettype,fnname,...)                         \
    attr typeof(rettype) fnname##_avx512f(SD_PARAMS(__VA_ARGS__));       \
    attr typeof(rettype) fnname##_avx2(SD_PARAMS(__VA_ARGS__));          \
    attr typeof(rettype) fnname##_sse2(SD_PARAMS(__VA_ARGS__));          \
    attr typeof(rettype) fnname##_sve(SD_PARAMS(__VA_ARGS__));           \
    attr typeof(rettype) fnname##_neon(SD_PARAMS(__VA_ARGS__));          \
    attr typeof(rettype) fnname##_rvv(SD_PARAMS(__VA_ARGS__));           \
    attr typeof(rettype) fnname##_simd128(SD_PARAMS(__VA_ARGS__));       \
    attr typeof(rettype) fnname##_scalar(SD_PARAMS(__VA_ARGS__));        \
    attr static inline typeof(rettype) fnname(SD_PARAMS(__VA_ARGS__)) {  \
        typeof(&fnname) sd_fn = SD_SELECT(fnname);                       \
        return sd_fn(SD_PARAM_NAMES(__VA_ARGS__));                       \
    }

#define SD_DECLARE(rettype,fnname,...)  SD_DECLARE_ATTR(, rettype, fnname, __VA_ARGS__)

#define SD_DECLARE_VOID_RETURN(fnname,...)               \
    void fnname##_avx512f(SD_PARAMS(__VA_ARGS__));       \
    void fnname##_avx2(SD_PARAMS(__VA_ARGS__));          \
    void fnname##_sse2(SD_PARAMS(__VA_ARGS__));          \
    void fnname##_sve(SD_PARAMS(__VA_ARGS__));           \
    void fnname##_neon(SD_PARAMS(__VA_ARGS__));          \
    void fnname##_rvv(SD_PARAMS(__VA_ARGS__));           \
    void fnname##_simd128(SD_PARAMS(__VA_ARGS__));       \
    void fnname##_scalar(SD_PARAMS(__VA_ARGS__));        \
    static inline void fnname(SD_PARAMS(__VA_ARGS__)) {  \
        typeof(&fnname) sd_fn = SD_SELECT(fnname);       \
        sd_fn(SD_PARAM_NAMES(__VA_ARGS__));              \
    }

#ifdef __ARM_FEATURE_SVE
    #define sd_vx(v)  _Generic((v),  \
        sd_vec2: svget2,             \
        sd_vec3: svget3,             \
        sd_vec4: svget4              \
    )(v, 0)
    
    #define sd_vy(v)  _Generic((v),  \
        sd_vec2: svget2,             \
        sd_vec3: svget3,             \
        sd_vec4: svget4              \
    )(v, 1)
    
    #define sd_vz(v)  _Generic((v),  \
        sd_vec3: svget3,             \
        sd_vec4: svget4              \
    )(v, 2)
    
    #define sd_vw(v)  _Generic((v),  \
        sd_vec4: svget4              \
    )(v, 3)
#elifdef __riscv_v
    #define sd_vx(v)  __riscv_vget_f32m2((v), 0)
    #define sd_vy(v)  __riscv_vget_f32m2((v), 1)
    #define sd_vz(v)  __riscv_vget_f32m2((v), 2)
    #define sd_vw(v)  __riscv_vget_f32m2((v), 3)
#else
    #define sd_vx(v)  (v).x
    #define sd_vy(v)  (v).y
    #define sd_vz(v)  (v).z
    #define sd_vw(v)  (v).w
#endif

#define sd_vxy(v)   ( sd_vec2_create(sd_vx(v), sd_vy(v)) )
#define sd_vxyz(v)  ( sd_vec3_create(sd_vx(v), sd_vy(v), sd_vz(v)) )

#define sd_vec2_create         sd_vec2_create2

#define sd_vec3_create(x,...)  _Generic((x),  \
    sd_float: sd_vec3_create3,                \
    sd_vec2: sd_vec3_create2                  \
)(x, __VA_ARGS__)

#define sd_vec4_create(x,...)  _Generic((x),  \
    sd_float: sd_vec4_create4,                \
    sd_vec2: sd_vec4_create3,                 \
    sd_vec3: sd_vec4_create2                  \
)(x, __VA_ARGS__)

#define SD_DEFINE_VECFNS_TERNARY_VVV(name,base)                              \
    static inline sd_vec2 sd_vec2_##name(sd_vec2 a, sd_vec2 b, sd_vec2 c) {  \
        return sd_vec2_create(                                               \
            sd_float_##base(sd_vx(a), sd_vx(b), sd_vx(c)),                   \
            sd_float_##base(sd_vy(a), sd_vy(b), sd_vy(c))                    \
        );                                                                   \
    }                                                                        \
                                                                             \
    static inline sd_vec3 sd_vec3_##name(sd_vec3 a, sd_vec3 b, sd_vec3 c) {  \
        return sd_vec3_create(                                               \
            sd_float_##base(sd_vx(a), sd_vx(b), sd_vx(c)),                   \
            sd_float_##base(sd_vy(a), sd_vy(b), sd_vy(c)),                   \
            sd_float_##base(sd_vz(a), sd_vz(b), sd_vz(c))                    \
        );                                                                   \
    }                                                                        \
                                                                             \
    static inline sd_vec4 sd_vec4_##name(sd_vec4 a, sd_vec4 b, sd_vec4 c) {  \
        return sd_vec4_create(                                               \
            sd_float_##base(sd_vx(a), sd_vx(b), sd_vx(c)),                   \
            sd_float_##base(sd_vy(a), sd_vy(b), sd_vy(c)),                   \
            sd_float_##base(sd_vz(a), sd_vz(b), sd_vz(c)),                   \
            sd_float_##base(sd_vw(a), sd_vw(b), sd_vw(c))                    \
        );                                                                   \
    }

#define SD_DEFINE_VECFNS_TERNARY_VVS(name,base)                               \
    static inline sd_vec2 sd_vec2_##name(sd_vec2 a, sd_vec2 b, sd_float c) {  \
        return sd_vec2_create(                                                \
            sd_float_##base(sd_vx(a), sd_vx(b), c),                           \
            sd_float_##base(sd_vy(a), sd_vy(b), c)                            \
        );                                                                    \
    }                                                                         \
                                                                              \
    static inline sd_vec3 sd_vec3_##name(sd_vec3 a, sd_vec3 b, sd_float c) {  \
        return sd_vec3_create(                                                \
            sd_float_##base(sd_vx(a), sd_vx(b), c),                           \
            sd_float_##base(sd_vy(a), sd_vy(b), c),                           \
            sd_float_##base(sd_vz(a), sd_vz(b), c)                            \
        );                                                                    \
    }                                                                         \
                                                                              \
    static inline sd_vec4 sd_vec4_##name(sd_vec4 a, sd_vec4 b, sd_float c) {  \
        return sd_vec4_create(                                                \
            sd_float_##base(sd_vx(a), sd_vx(b), c),                           \
            sd_float_##base(sd_vy(a), sd_vy(b), c),                           \
            sd_float_##base(sd_vz(a), sd_vz(b), c),                           \
            sd_float_##base(sd_vw(a), sd_vw(b), c)                            \
        );                                                                    \
    }

#define SD_DEFINE_VECFNS_TERNARY_VSS(name,base)                                \
    static inline sd_vec2 sd_vec2_##name(sd_vec2 a, sd_float b, sd_float c) {  \
        return sd_vec2_create(                                                 \
            sd_float_##base(sd_vx(a), b, c),                                   \
            sd_float_##base(sd_vy(a), b, c)                                    \
        );                                                                     \
    }                                                                          \
                                                                               \
    static inline sd_vec3 sd_vec3_##name(sd_vec3 a, sd_float b, sd_float c) {  \
        return sd_vec3_create(                                                 \
            sd_float_##base(sd_vx(a), b, c),                                   \
            sd_float_##base(sd_vy(a), b, c),                                   \
            sd_float_##base(sd_vz(a), b, c)                                    \
        );                                                                     \
    }                                                                          \
                                                                               \
    static inline sd_vec4 sd_vec4_##name(sd_vec4 a, sd_float b, sd_float c) {  \
        return sd_vec4_create(                                                 \
            sd_float_##base(sd_vx(a), b, c),                                   \
            sd_float_##base(sd_vy(a), b, c),                                   \
            sd_float_##base(sd_vz(a), b, c),                                   \
            sd_float_##base(sd_vw(a), b, c)                                    \
        );                                                                     \
    }

#define SD_DEFINE_VECFNS_BINARY_VV(name,base)                         \
    static inline sd_vec2 sd_vec2_##name(sd_vec2 lhs, sd_vec2 rhs) {  \
        return sd_vec2_create(                                        \
            sd_float_##base(sd_vx(lhs), sd_vx(rhs)),                  \
            sd_float_##base(sd_vy(lhs), sd_vy(rhs))                   \
        );                                                            \
    }                                                                 \
                                                                      \
    static inline sd_vec3 sd_vec3_##name(sd_vec3 lhs, sd_vec3 rhs) {  \
        return sd_vec3_create(                                        \
            sd_float_##base(sd_vx(lhs), sd_vx(rhs)),                  \
            sd_float_##base(sd_vy(lhs), sd_vy(rhs)),                  \
            sd_float_##base(sd_vz(lhs), sd_vz(rhs))                   \
        );                                                            \
    }                                                                 \
                                                                      \
    static inline sd_vec4 sd_vec4_##name(sd_vec4 lhs, sd_vec4 rhs) {  \
        return sd_vec4_create(                                        \
            sd_float_##base(sd_vx(lhs), sd_vx(rhs)),                  \
            sd_float_##base(sd_vy(lhs), sd_vy(rhs)),                  \
            sd_float_##base(sd_vz(lhs), sd_vz(rhs)),                  \
            sd_float_##base(sd_vw(lhs), sd_vw(rhs))                   \
        );                                                            \
    }

#define SD_DEFINE_VECFNS_BINARY_VS(name,base)                          \
    static inline sd_vec2 sd_vec2_##name(sd_vec2 lhs, sd_float rhs) {  \
        return sd_vec2_create(                                         \
            sd_float_##base(sd_vx(lhs), rhs),                          \
            sd_float_##base(sd_vy(lhs), rhs)                           \
        );                                                             \
    }                                                                  \
                                                                       \
    static inline sd_vec3 sd_vec3_##name(sd_vec3 lhs, sd_float rhs) {  \
        return sd_vec3_create(                                         \
            sd_float_##base(sd_vx(lhs), rhs),                          \
            sd_float_##base(sd_vy(lhs), rhs),                          \
            sd_float_##base(sd_vz(lhs), rhs)                           \
        );                                                             \
    }                                                                  \
                                                                       \
    static inline sd_vec4 sd_vec4_##name(sd_vec4 lhs, sd_float rhs) {  \
        return sd_vec4_create(                                         \
            sd_float_##base(sd_vx(lhs), rhs),                          \
            sd_float_##base(sd_vy(lhs), rhs),                          \
            sd_float_##base(sd_vz(lhs), rhs),                          \
            sd_float_##base(sd_vw(lhs), rhs)                           \
        );                                                             \
    }

#define SD_DEFINE_VECFNS_UNARY(name,base)              \
    static inline sd_vec2 sd_vec2_##name(sd_vec2 v) {  \
        return sd_vec2_create(                         \
            sd_float_##base(sd_vx(v)),                 \
            sd_float_##base(sd_vy(v))                  \
        );                                             \
    }                                                  \
                                                       \
    static inline sd_vec3 sd_vec3_##name(sd_vec3 v) {  \
        return sd_vec3_create(                         \
            sd_float_##base(sd_vx(v)),                 \
            sd_float_##base(sd_vy(v)),                 \
            sd_float_##base(sd_vz(v))                  \
        );                                             \
    }                                                  \
                                                       \
    static inline sd_vec4 sd_vec4_##name(sd_vec4 v) {  \
        return sd_vec4_create(                         \
            sd_float_##base(sd_vx(v)),                 \
            sd_float_##base(sd_vy(v)),                 \
            sd_float_##base(sd_vz(v)),                 \
            sd_float_##base(sd_vw(v))                  \
        );                                             \
    }

#define SD_DEFINE_VECFNS_NULLARY(name,base)       \
    static inline sd_vec2 sd_vec2_##name(void) {  \
        return sd_vec2_create(                    \
            sd_float_##base(),                    \
            sd_float_##base()                     \
        );                                        \
    }                                             \
                                                  \
    static inline sd_vec3 sd_vec3_##name(void) {  \
        return sd_vec3_create(                    \
            sd_float_##base(),                    \
            sd_float_##base(),                    \
            sd_float_##base()                     \
        );                                        \
    }                                             \
                                                  \
    static inline sd_vec4 sd_vec4_##name(void) {  \
        return sd_vec4_create(                    \
            sd_float_##base(),                    \
            sd_float_##base(),                    \
            sd_float_##base(),                    \
            sd_float_##base()                     \
        );                                        \
    }

#if defined(__ARM_FEATURE_SVE) || defined(__riscv_v)
    static constexpr size_t SD_ALIGN = alignof(float);
#else
    static constexpr size_t SD_ALIGN = alignof(sd_float);
#endif

static inline size_t sd_length(void) {
#ifdef __ARM_FEATURE_SVE
    return svcntw();
#elifdef __riscv_v
    return __riscv_vsetvlmax_e32m2();
#else
    return sizeof(sd_float) / 4;
#endif
}

static inline size_t sd_log_length(void) {
#ifdef __AVX512F__
    return 4;
#elifdef __AVX2__
    return 3;
#elifdef __SSE2__
    return 2;
#elifdef __ARM_FEATURE_SVE
    return __builtin_ctz(svcntw());
#elifdef __ARM_NEON
    return 2;
#elifdef __riscv_v
    return __builtin_ctz(sd_length());
#elifdef __wasm_relaxed_simd__
    return 2;
#else
    return 0;
#endif
}

static inline size_t sd_qot(size_t n) {
    return n >> sd_log_length();
}

static inline size_t sd_rem(size_t n) {
    return n & (sd_length() - 1);
}

static inline size_t sd_bounding_length(size_t n) {
    return sd_qot(n + sd_length() - 1);
}

static inline size_t sd_bounding_size(size_t n) {
    return ((n + sd_length() - 1) & -sd_length()) * 4;
}

static inline sd_vec2 sd_vec2_create2(sd_float x, sd_float y) {
#ifdef __ARM_FEATURE_SVE
    return svcreate2(x, y);
#elifdef __riscv_v
    return __riscv_vcreate_v_f32m2x2(x, y);
#else
    return (sd_vec2) { x, y };
#endif
}

static inline sd_vec3 sd_vec3_create3(sd_float x, sd_float y, sd_float z) {
#ifdef __ARM_FEATURE_SVE
    return svcreate3(x, y, z);
#elifdef __riscv_v
    return __riscv_vcreate_v_f32m2x3(x, y, z);
#else
    return (sd_vec3) { x, y, z };
#endif
}

static inline sd_vec3 sd_vec3_create2(sd_vec2 xy, sd_float z) {
    return sd_vec3_create3(sd_vx(xy), sd_vy(xy), z);
}

static inline sd_vec4 sd_vec4_create4(sd_float x, sd_float y, sd_float z, sd_float w) {
#ifdef __ARM_FEATURE_SVE
    return svcreate4(x, y, z, w);
#elifdef __riscv_v
    return __riscv_vcreate_v_f32m2x4(x, y, z, w);
#else
    return (sd_vec4) { x, y, z, w };
#endif
}

static inline sd_vec4 sd_vec4_create3(sd_vec2 xy, sd_float z, sd_float w) {
    return sd_vec4_create4(sd_vx(xy), sd_vy(xy), z, w);
}

static inline sd_vec4 sd_vec4_create2(sd_vec3 xyz, sd_float w) {
    return sd_vec4_create4(sd_vx(xyz), sd_vy(xyz), sd_vz(xyz), w);
}

static inline sd_mask sd_mask_set(bool b) {
#ifdef __AVX512F__
    return _mm512_int2mask(-b);
#elifdef __AVX2__
    return _mm256_set1_epi32(-b);
#elifdef __SSE2__
    return _mm_set1_epi32(-b);
#elifdef __ARM_FEATURE_SVE
    return svdup_b32(b);
#elifdef __ARM_NEON
    uint32x4_t tst = vdupq_n_u32(b);
    return vtstq_u32(tst, tst);
#elifdef __riscv_v
    return __riscv_vreinterpret_b16(__riscv_vmv_v_x_u16m1(-b, sd_length()));
#elifdef __wasm_relaxed_simd__
    return wasm_u32x4_splat(-b);
#else
    return b;
#endif
}

static inline sd_mask sd_mask_and(sd_mask lhs, sd_mask rhs) {
#ifdef __AVX512F__
    return _mm512_kand(lhs, rhs);
#elifdef __AVX2__
    return _mm256_and_si256(lhs, rhs);
#elifdef __SSE2__
    return _mm_and_si128(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svand_z(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vandq_u32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmand(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_and(lhs, rhs);
#else
    return lhs && rhs;
#endif
}

static inline sd_mask sd_mask_or(sd_mask lhs, sd_mask rhs) {
#ifdef __AVX512F__
    return _mm512_kor(lhs, rhs);
#elifdef __AVX2__
    return _mm256_or_si256(lhs, rhs);
#elifdef __SSE2__
    return _mm_or_si128(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svorr_z(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vorrq_u32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmor(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_or(lhs, rhs);
#else
    return lhs || rhs;
#endif
}

static inline sd_mask sd_mask_not(sd_mask m) {
#ifdef __AVX512F__
    return _mm512_knot(m);
#elifdef __AVX2__
    return _mm256_xor_si256(m, _mm256_set1_epi32(-1));
#elifdef __SSE2__
    return _mm_xor_si128(m, _mm_set1_epi32(-1));
#elifdef __ARM_FEATURE_SVE
    return svnot_z(svptrue_b32(), m);
#elifdef __ARM_NEON
    return vmvnq_u32(m);
#elifdef __riscv_v
    return __riscv_vmnot(m, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_not(m);
#else
    return !m;
#endif
}

static inline sd_mask sd_mask_andn(sd_mask lhs, sd_mask rhs) {
#ifdef __AVX512F__
    return _mm512_kandn(rhs, lhs);
#elifdef __AVX2__
    return _mm256_andnot_si256(rhs, lhs);
#elifdef __SSE2__
    return _mm_andnot_si128(rhs, lhs);
#elifdef __ARM_FEATURE_SVE
    return svbic_z(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vbicq_u32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmandn(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_andnot(lhs, rhs);
#else
    return lhs && !rhs;
#endif
}

static inline sd_int sd_int_set(int32_t i) {
#ifdef __AVX512F__
    return _mm512_set1_epi32(i);
#elifdef __AVX2__
    return _mm256_set1_epi32(i);
#elifdef __SSE2__
    return _mm_set1_epi32(i);
#elifdef __ARM_FEATURE_SVE
    return svdup_s32(i);
#elifdef __ARM_NEON
    return vdupq_n_s32(i);
#elifdef __riscv_v
    return __riscv_vmv_v_x_i32m2(i, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_splat(i);
#else
    return i;
#endif
}

static inline sd_int sd_int_add(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_add_epi32(lhs, rhs);
#elifdef __AVX2__
    return _mm256_add_epi32(lhs, rhs);
#elifdef __SSE2__
    return _mm_add_epi32(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svadd_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vaddq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vadd(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_add(lhs, rhs);
#else
    return lhs + rhs;
#endif
}

static inline sd_int sd_int_sub(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_sub_epi32(lhs, rhs);
#elifdef __AVX2__
    return _mm256_sub_epi32(lhs, rhs);
#elifdef __SSE2__
    return _mm_sub_epi32(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svsub_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vsubq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vsub(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_sub(lhs, rhs);
#else
    return lhs - rhs;
#endif
}

static inline sd_int sd_int_mul(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_mullo_epi32(lhs, rhs);
#elifdef __AVX2__
    return _mm256_mullo_epi32(lhs, rhs);
#elifdef __SSE2__
    __m128i lhs31 = _mm_shuffle_epi32(lhs, 0b00'11'00'01);
    __m128i rhs31 = _mm_shuffle_epi32(rhs, 0b00'11'00'01);

    __m128i mul20 = _mm_mul_epu32(lhs, rhs);
            mul20 = _mm_shuffle_epi32(mul20, 0b00'00'10'00);
    __m128i mul31 = _mm_mul_epu32(lhs31, rhs31);
            mul31 = _mm_shuffle_epi32(mul31, 0b00'00'10'00);

    return _mm_unpacklo_epi32(mul20, mul31);
#elifdef __ARM_FEATURE_SVE
    return svmul_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vmulq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmul(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_mul(lhs, rhs);
#else
    return lhs * rhs;
#endif
}

static inline sd_int sd_int_mla(sd_int addend, sd_int multiplicand, sd_int multiplier) {
#ifdef __ARM_FEATURE_SVE
    return svmla_x(svptrue_b32(), addend, multiplicand, multiplier);
#elifdef __ARM_NEON
    return vmlaq_s32(addend, multiplicand, multiplier);
#elifdef __riscv_v
    return __riscv_vmacc(addend, multiplicand, multiplier, sd_length());
#else
    return sd_int_add(addend, sd_int_mul(multiplier, multiplicand));
#endif
}

static inline sd_int sd_int_mls(sd_int minumend, sd_int multiplicand, sd_int multiplier) {
#ifdef __ARM_FEATURE_SVE
    return svmls_x(svptrue_b32(), minumend, multiplicand, multiplier);
#elifdef __ARM_NEON
    return vmlsq_s32(minumend, multiplicand, multiplier);
#elifdef __riscv_v
    return __riscv_vnmsac(minumend, multiplicand, multiplier, sd_length());
#else
    return sd_int_sub(minumend, sd_int_mul(multiplier, multiplicand));
#endif
}

static inline sd_mask sd_int_lt(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_cmplt_epi32_mask(lhs, rhs);
#elifdef __AVX2__
    return _mm256_cmpgt_epi32(rhs, lhs);
#elifdef __SSE2__
    return _mm_cmplt_epi32(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svcmplt(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vcltq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmslt(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_lt(lhs, rhs);
#else
    return lhs < rhs;
#endif
}

static inline sd_mask sd_int_le(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_cmple_epi32_mask(lhs, rhs);
#elifdef __AVX2__
    return _mm256_xor_si256(_mm256_cmpgt_epi32(lhs, rhs), _mm256_set1_epi32(-1));
#elifdef __SSE2__
    return _mm_xor_si128(_mm_cmpgt_epi32(lhs, rhs), _mm_set1_epi32(-1));
#elifdef __ARM_FEATURE_SVE
    return svcmple(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vcleq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmsle(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_le(lhs, rhs);
#else
    return lhs <= rhs;
#endif
}

static inline sd_mask sd_int_eq(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_cmpeq_epi32_mask(lhs, rhs);
#elifdef __AVX2__
    return _mm256_cmpeq_epi32(lhs, rhs);
#elifdef __SSE2__
    return _mm_cmpeq_epi32(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svcmpeq(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vceqq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmseq(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_eq(lhs, rhs);
#else
    return lhs == rhs;
#endif
}

static inline sd_mask sd_int_ne(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_cmpneq_epi32_mask(lhs, rhs);
#elifdef __AVX2__
    return _mm256_xor_si256(_mm256_cmpeq_epi32(lhs, rhs), _mm256_set1_epi32(-1));
#elifdef __SSE2__
    return _mm_xor_si128(_mm_cmpeq_epi32(lhs, rhs), _mm_set1_epi32(-1));
#elifdef __ARM_FEATURE_SVE
    return svcmpne(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vmvnq_u32(vceqq_s32(lhs, rhs));
#elifdef __riscv_v
    return __riscv_vmsne(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_ne(lhs, rhs);
#else
    return lhs != rhs;
#endif
}

static inline sd_mask sd_int_ge(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_cmpge_epi32_mask(lhs, rhs);
#elifdef __AVX2__
    return _mm256_xor_si256(_mm256_cmpgt_epi32(rhs, lhs), _mm256_set1_epi32(-1));
#elifdef __SSE2__
    return _mm_xor_si128(_mm_cmplt_epi32(lhs, rhs), _mm_set1_epi32(-1));
#elifdef __ARM_FEATURE_SVE
    return svcmpge(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vcgeq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmsge(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_ge(lhs, rhs);
#else
    return lhs >= rhs;
#endif
}

static inline sd_mask sd_int_gt(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_cmpgt_epi32_mask(lhs, rhs);
#elifdef __AVX2__
    return _mm256_cmpgt_epi32(lhs, rhs);
#elifdef __SSE2__
    return _mm_cmpgt_epi32(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svcmpgt(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vcgtq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmsgt(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_gt(lhs, rhs);
#else
    return lhs > rhs;
#endif
}

static inline sd_int sd_int_and(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_and_si512(lhs, rhs);
#elifdef __AVX2__
    return _mm256_and_si256(lhs, rhs);
#elifdef __SSE2__
    return _mm_and_si128(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svand_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vandq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vand(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_and(lhs, rhs);
#else
    return lhs & rhs;
#endif
}

static inline sd_int sd_int_or(sd_int lhs, sd_int rhs) {
#ifdef __AVX512F__
    return _mm512_or_si512(lhs, rhs);
#elifdef __AVX2__
    return _mm256_or_si256(lhs, rhs);
#elifdef __SSE2__
    return _mm_or_si128(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svorr_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vorrq_s32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vor(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_or(lhs, rhs);
#else
    return lhs | rhs;
#endif
}

static inline sd_int sd_int_not(sd_int i) {
#ifdef __AVX512F__
    return _mm512_xor_si512(i, _mm512_set1_epi32(-1));
#elifdef __AVX2__
    return _mm256_xor_si256(i, _mm256_set1_epi32(-1));
#elifdef __SSE2__
    return _mm_xor_si128(i, _mm_set1_epi32(-1));
#elifdef __ARM_FEATURE_SVE
    return svnot_x(svptrue_b32(), i);
#elifdef __ARM_NEON
    return vmvnq_s32(i);
#elifdef __riscv_v
    return __riscv_vnot(i, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_not(i);
#else
    return ~i;
#endif
}

static inline sd_int sd_int_shl(sd_int i, int shift) {
#ifdef __AVX512F__
    return _mm512_slli_epi32(i, shift);
#elifdef __AVX2__
    return _mm256_slli_epi32(i, shift);
#elifdef __SSE2__
    return _mm_slli_epi32(i, shift);
#elifdef __ARM_FEATURE_SVE
    return svlsl_x(svptrue_b32(), i, shift);
#elifdef __ARM_NEON
    int32x4_t shiftv = vdupq_n_s32(shift);
    return vshlq_s32(i, shiftv);
#elifdef __riscv_v
    return __riscv_vsll(i, shift, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_shl(i, shift);
#else
    return i << shift;
#endif
}

static inline sd_int sd_int_shr(sd_int i, int shift) {
#ifdef __AVX512F__
    return _mm512_srai_epi32(i, shift);
#elifdef __AVX2__
    return _mm256_srai_epi32(i, shift);
#elifdef __SSE2__
    return _mm_srai_epi32(i, shift);
#elifdef __ARM_FEATURE_SVE
    return svasr_x(svptrue_b32(), i, shift);
#elifdef __ARM_NEON
    int32x4_t shiftv = vdupq_n_s32(-shift);
    return vshlq_s32(i, shiftv);
#elifdef __riscv_v
    return __riscv_vsra(i, shift, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_shr(i, shift);
#else
    return i >> shift;
#endif
}

static inline sd_int sd_int_sel(sd_mask mask, sd_int fg, sd_int bg) {
#ifdef __AVX512F__
    return _mm512_mask_blend_epi32(mask, bg, fg);
#elifdef __AVX2__
    return _mm256_castps_si256(_mm256_blendv_ps(
        _mm256_castsi256_ps(bg),
        _mm256_castsi256_ps(fg),
        _mm256_castsi256_ps(mask)
    ));
#elifdef __SSE2__
    __m128i select_bg = _mm_andnot_si128(mask, bg);
    __m128i select_fg = _mm_and_si128(mask, fg);
    return _mm_or_si128(select_bg, select_fg);
#elifdef __ARM_FEATURE_SVE
    return svsel(mask, fg, bg);
#elifdef __ARM_NEON
    return vbslq_s32(mask, fg, bg);
#elifdef __riscv_v
    return __riscv_vmerge(bg, fg, mask, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_bitselect(fg, bg, mask);
#else
    return mask ? fg : bg;
#endif
}

static inline sd_int sd_int_gather(int32_t *src, sd_int index) {
#ifdef __AVX512F__
    return _mm512_i32gather_epi32(index, src, 4);
#elifdef __AVX2__
    return _mm256_i32gather_epi32(src, index, 4);
#elifdef __SSE2__
    alignas(SD_ALIGN) int32_t idxs[4];
    SDL_memcpy(idxs, &index, sizeof(sd_int));
    return _mm_set_epi32(src[idxs[3]], src[idxs[2]], src[idxs[1]], src[idxs[0]]);
#elifdef __ARM_FEATURE_SVE
    return svld1_gather_index(svptrue_b32(), src, index);
#elifdef __ARM_NEON
    return (sd_int) { src[index[0]], src[index[1]], src[index[2]], src[index[3]] };
#elifdef __riscv_v
    vuint32m2_t byte_offset = __riscv_vsll(__riscv_vreinterpret_u32m2(index), 2, sd_length());
    return __riscv_vluxei32(src, byte_offset, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_make(
        src[wasm_i32x4_extract_lane(index, 0)],
        src[wasm_i32x4_extract_lane(index, 1)],
        src[wasm_i32x4_extract_lane(index, 2)],
        src[wasm_i32x4_extract_lane(index, 3)]
    );
#else
    return src[index];
#endif
}

static inline sd_int sd_int_gather_u8(const uint8_t *src, sd_int index) {
#ifdef __AVX512F__
    return _mm512_i32gather_epi32(index, src, 1);
#elifdef __AVX2__
    return _mm256_i32gather_epi32((const int *)src, index, 1);
#elifdef __SSE2__
    alignas(SD_ALIGN) int32_t idxs[4];
    SDL_memcpy(idxs, &index, sizeof(sd_int));
    return _mm_set_epi32(src[idxs[3]], src[idxs[2]], src[idxs[1]], src[idxs[0]]);
#elifdef __ARM_FEATURE_SVE
    return svld1ub_gather_offset_s32(svptrue_b32(), src, index);
#elifdef __ARM_NEON
    return (sd_int) { src[index[0]], src[index[1]], src[index[2]], src[index[3]] };
#elifdef __riscv_v
    vuint8mf2_t u8 = __riscv_vluxei32(src, __riscv_vreinterpret_u32m2(index), sd_length());
    return __riscv_vreinterpret_i32m2(__riscv_vzext_vf4(u8, sd_length()));
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_make(
        src[wasm_i32x4_extract_lane(index, 0)],
        src[wasm_i32x4_extract_lane(index, 1)],
        src[wasm_i32x4_extract_lane(index, 2)],
        src[wasm_i32x4_extract_lane(index, 3)]
    );
#else
    return src[index];
#endif
}

static inline int32_t sd_int_first(sd_int i) {
#ifdef __AVX512F__
    return _mm512_cvtsi512_si32(i);
#elifdef __AVX2__
    return _mm256_cvtsi256_si32(i);
#elifdef __SSE2__
    return _mm_cvtsi128_si32(i);
#elifdef __ARM_FEATURE_SVE
    return svlasta(svptrue_b32(), i);
#elifdef __ARM_NEON
    return vgetq_lane_s32(i, 0);
#elifdef __riscv_v
    return __riscv_vmv_x(i);
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_extract_lane(i, 0);
#else
    return i;
#endif
}

static inline sd_int sd_int_load(sd_int *src, size_t index) {
#ifdef __AVX512F__
    return _mm512_load_si512(src + index);
#elifdef __AVX2__
    return _mm256_load_si256(src + index);
#elifdef __SSE2__
    return _mm_load_si128(src + index);
#elifdef __ARM_FEATURE_SVE
    return svld1_vnum(svptrue_b32(), (int32_t *)src, index);
#elifdef __ARM_NEON
    return vld1q_s32((int32_t *)src + index * sd_length());
#elifdef __riscv_v
    return __riscv_vle32_v_i32m2((int32_t *)src + index * sd_length(), sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_load(src + index);
#else
    return src[index];
#endif
}

static inline void sd_int_store(sd_int *dst, size_t index, sd_int i) {
#ifdef __AVX512F__
    _mm512_store_si512(dst + index, i);
#elifdef __AVX2__
    _mm256_store_si256(dst + index, i);
#elifdef __SSE2__
    _mm_store_si128(dst + index, i);
#elifdef __ARM_FEATURE_SVE
    svst1_vnum(svptrue_b32(), (int32_t *)dst, index, i);
#elifdef __ARM_NEON
    vst1q_s32((int32_t *)dst + index * sd_length(), i);
#elifdef __riscv_v
    __riscv_vse32((int32_t *)dst + index * sd_length(), i, sd_length());
#elifdef __wasm_relaxed_simd__
    wasm_v128_store(dst + index, i);
#else
    dst[index] = i;
#endif
}

static inline void sd_int_storeu(int32_t *dst, sd_int i) {
#ifdef __AVX512F__
    _mm512_storeu_si512(dst, i);
#elifdef __AVX2__
    _mm256_storeu_si256((__m256i *)dst, i);
#elifdef __SSE2__
    _mm_storeu_si128((__m128i *)dst, i);
#elifdef __ARM_FEATURE_SVE
    svst1(svptrue_b32(), dst, i);
#elifdef __ARM_NEON
    vst1q_s32(dst, i);
#elifdef __riscv_v
    __riscv_vse32(dst, i, sd_length());
#elifdef __wasm_relaxed_simd__
    wasm_v128_store(dst, i);
#else
    *dst = i;
#endif
}

static inline int32_t sd_int_loads(sd_int *src, size_t index) {
    return ((int32_t *)src)[index];
}

static inline void sd_int_stores(sd_int *dst, size_t index, int32_t i) {
    ((int32_t *)dst)[index] = i;
}

static inline sd_int sd_float_toi(sd_float f) {
#ifdef __AVX512F__
    return _mm512_cvttps_epi32(f);
#elifdef __AVX2__
    return _mm256_cvttps_epi32(f);
#elifdef __SSE2__
    return _mm_cvttps_epi32(f);
#elifdef __ARM_FEATURE_SVE
    return svcvt_s32_x(svptrue_b32(), f);
#elifdef __ARM_NEON
    return vcvtq_s32_f32(f);
#elifdef __riscv_v
    return __riscv_vfcvt_rtz_x(f, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_i32x4_relaxed_trunc_f32x4(f);
#else
    return (int32_t)f;
#endif
}

static inline sd_int sd_float_asi(sd_float f) {
#ifdef __AVX512F__
    return _mm512_castps_si512(f);
#elifdef __AVX2__
    return _mm256_castps_si256(f);
#elifdef __SSE2__
    return _mm_castps_si128(f);
#elifdef __ARM_FEATURE_SVE
    return svreinterpret_s32(f);
#elifdef __ARM_NEON
    return vreinterpretq_s32_f32(f);
#elifdef __riscv_v
    return __riscv_vreinterpret_i32m2(f);
#elifdef __wasm_relaxed_simd__
    return f;
#else
    int32_t i;
    SDL_memcpy(&i, &f, sizeof(int32_t));
    return i;
#endif
}

static inline sd_float sd_int_tof(sd_int i) {
#ifdef __AVX512F__
    return _mm512_cvtepi32_ps(i);
#elifdef __AVX2__
    return _mm256_cvtepi32_ps(i);
#elifdef __SSE2__
    return _mm_cvtepi32_ps(i);
#elifdef __ARM_FEATURE_SVE
    return svcvt_f32_x(svptrue_b32(), i);
#elifdef __ARM_NEON
    return vcvtq_f32_s32(i);
#elifdef __riscv_v
    return __riscv_vfcvt_f(i, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_convert_i32x4(i);
#else
    return (float)i;
#endif
}

static inline sd_float sd_int_asf(sd_int i) {
#ifdef __AVX512F__
    return _mm512_castsi512_ps(i);
#elifdef __AVX2__
    return _mm256_castsi256_ps(i);
#elifdef __SSE2__
    return _mm_castsi128_ps(i);
#elifdef __ARM_FEATURE_SVE
    return svreinterpret_f32(i);
#elifdef __ARM_NEON
    return vreinterpretq_f32_s32(i);
#elifdef __riscv_v
    return __riscv_vreinterpret_f32m2(i);
#elifdef __wasm_relaxed_simd__
    return i;
#else
    float f;
    SDL_memcpy(&f, &i, sizeof(float));
    return f;
#endif
}

static inline sd_float sd_float_set(float f) {
#ifdef __AVX512F__
    return _mm512_set1_ps(f);
#elifdef __AVX2__
    return _mm256_set1_ps(f);
#elifdef __SSE2__
    return _mm_set1_ps(f);
#elifdef __ARM_FEATURE_SVE
    return svdup_f32(f);
#elifdef __ARM_NEON
    return vdupq_n_f32(f);
#elifdef __riscv_v
    return __riscv_vfmv_v_f_f32m2(f, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_splat(f);
#else
    return f;
#endif
}

static inline sd_vec2 sd_vec2_set(float x, float y) {
    return sd_vec2_create(
        sd_float_set(x),
        sd_float_set(y)
    );
}

static inline sd_vec3 sd_vec3_set(float x, float y, float z) {
    return sd_vec3_create(
        sd_float_set(x),
        sd_float_set(y),
        sd_float_set(z)
    );
}

static inline sd_vec4 sd_vec4_set(float x, float y, float z, float w) {
    return sd_vec4_create(
        sd_float_set(x),
        sd_float_set(y),
        sd_float_set(z),
        sd_float_set(w)
    );
}

static inline sd_float sd_float_zero(void) {
    return sd_float_set(0);
}

SD_DEFINE_VECFNS_NULLARY(zero, zero)

static inline sd_float sd_float_one(void) {
    return sd_float_set(1);
}

SD_DEFINE_VECFNS_NULLARY(one, one)

static inline sd_float sd_float_add(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_add_ps(lhs, rhs);
#elifdef __AVX2__
    return _mm256_add_ps(lhs, rhs);
#elifdef __SSE2__
    return _mm_add_ps(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svadd_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vaddq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vfadd(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_add(lhs, rhs);
#else
    return lhs + rhs;
#endif
}

SD_DEFINE_VECFNS_BINARY_VV(add, add)
SD_DEFINE_VECFNS_BINARY_VS(adds, add)

static inline sd_float sd_float_sub(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_sub_ps(lhs, rhs);
#elifdef __AVX2__
    return _mm256_sub_ps(lhs, rhs);
#elifdef __SSE2__
    return _mm_sub_ps(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svsub_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vsubq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vfsub(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_sub(lhs, rhs);
#else
    return lhs - rhs;
#endif
}

SD_DEFINE_VECFNS_BINARY_VV(sub, sub)
SD_DEFINE_VECFNS_BINARY_VS(subs, sub)

static inline sd_float sd_float_mul(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_mul_ps(lhs, rhs);
#elifdef __AVX2__
    return _mm256_mul_ps(lhs, rhs);
#elifdef __SSE2__
    return _mm_mul_ps(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svmul_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vmulq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vfmul(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_mul(lhs, rhs);
#else
    return lhs * rhs;
#endif
}

SD_DEFINE_VECFNS_BINARY_VV(mul, mul)
SD_DEFINE_VECFNS_BINARY_VS(muls, mul)

static inline sd_float sd_float_rcp(sd_float f) {
#ifdef __AVX512F__
    __m512 est = _mm512_rcp14_ps(f);
    __m512 two = _mm512_set1_ps(2);
    return _mm512_mul_ps(est, _mm512_fnmadd_ps(f, est, two));
#elifdef __AVX2__
    __m256 est = _mm256_rcp_ps(f);
    __m256 two = _mm256_set1_ps(2);
    return _mm256_mul_ps(est, _mm256_fnmadd_ps(f, est, two));
#elifdef __SSE2__
    __m128 est = _mm_rcp_ps(f);
    __m128 rhs = _mm_mul_ps(f, _mm_mul_ps(est, est));
    return _mm_sub_ps(_mm_add_ps(est, est), rhs);
#elifdef __ARM_FEATURE_SVE
    svfloat32_t est = svrecpe(f);
    return svmul_x(svptrue_b32(), est, svrecps(f, est));
#elifdef __ARM_NEON
    float32x4_t est = vrecpeq_f32(f);
    return vmulq_f32(est, vrecpsq_f32(f, est));
#elifdef __riscv_v
    vfloat32m2_t est = __riscv_vfrec7(f, sd_length());
    vfloat32m2_t two = sd_float_set(2);
    return __riscv_vfmul(est, __riscv_vfnmsub(f, est, two, sd_length()), sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_div(wasm_f32x4_splat(1), f);
#else
    return 1 / f;
#endif
}

SD_DEFINE_VECFNS_UNARY(rcp, rcp)

static inline sd_float sd_float_rsqrt(sd_float f) {
#ifdef __AVX512F__
    __m512 est = _mm512_rsqrt14_ps(f);
    __m512 hlfest = _mm512_mul_ps(est, _mm512_set1_ps(0.5));
    __m512 sqrest = _mm512_mul_ps(est, est);
    __m512 three = _mm512_set1_ps(3);
    return _mm512_mul_ps(hlfest, _mm512_fnmadd_ps(f, sqrest, three));
#elifdef __AVX2__
    __m256 est = _mm256_rsqrt_ps(f);
    __m256 hlfest = _mm256_mul_ps(est, _mm256_set1_ps(0.5));
    __m256 sqrest = _mm256_mul_ps(est, est);
    __m256 three = _mm256_set1_ps(3);
    return _mm256_mul_ps(hlfest, _mm256_fnmadd_ps(f, sqrest, three));
#elifdef __SSE2__
    __m128 est = _mm_rsqrt_ps(f);
    __m128 hlfest = _mm_mul_ps(est, _mm_set1_ps(0.5));
    __m128 sqrest = _mm_mul_ps(est, est);
    __m128 three = _mm_set1_ps(3);
    __m128 rhs = _mm_sub_ps(three, _mm_mul_ps(f, sqrest));
    return _mm_mul_ps(hlfest, rhs);
#elifdef __ARM_FEATURE_SVE
    svfloat32_t est = svrsqrte(f);
    svfloat32_t sqrest = svmul_x(svptrue_b32(), est, est);
    return svmul_x(svptrue_b32(), est, svrsqrts(f, sqrest));
#elifdef __ARM_NEON
    float32x4_t est = vrsqrteq_f32(f);
    float32x4_t sqrest = vmulq_f32(est, est);
    return vmulq_f32(est, vrsqrtsq_f32(f, sqrest));
#elifdef __riscv_v
    vfloat32m2_t est = __riscv_vfrsqrt7(f, sd_length());
    vfloat32m2_t hlfest = __riscv_vfmul(est, sd_float_set(0.5), sd_length());
    vfloat32m2_t sqrest = __riscv_vfmul(est, est, sd_length());
    vfloat32m2_t three = sd_float_set(3);
    return __riscv_vfmul(hlfest, __riscv_vfnmsub(f, sqrest, three, sd_length()), sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_div(wasm_f32x4_splat(1), wasm_f32x4_sqrt(f));
#else
    return 1 / SDL_sqrtf(f);
#endif
}

SD_DEFINE_VECFNS_UNARY(rsqrt, rsqrt)

static inline sd_float sd_float_div(sd_float lhs, sd_float rhs) {
#ifdef __wasm_relaxed_simd__
    return wasm_f32x4_div(lhs, rhs);
#elifdef SD_SCALAR
    return lhs / rhs;
#else
    return sd_float_mul(lhs, sd_float_rcp(rhs));
#endif
}

SD_DEFINE_VECFNS_BINARY_VV(div, div)
SD_DEFINE_VECFNS_BINARY_VS(divs, div)

static inline sd_float sd_float_dsqrt(sd_float lhs, sd_float rhs) {
#ifdef __wasm_relaxed_simd__
    return wasm_f32x4_div(lhs, wasm_f32x4_sqrt(rhs));
#elifdef SD_SCALAR
    return lhs / SDL_sqrtf(rhs);
#else
    return sd_float_mul(lhs, sd_float_rsqrt(rhs));
#endif
}

SD_DEFINE_VECFNS_BINARY_VV(dsqrt, dsqrt)
SD_DEFINE_VECFNS_BINARY_VS(dsqrts, dsqrt)

static inline sd_float sd_float_sqrt(sd_float f) {
#ifdef __wasm_relaxed_simd__
    return wasm_f32x4_sqrt(f);
#elifdef SD_SCALAR
    return SDL_sqrtf(f);
#else
    return sd_float_mul(f, sd_float_rsqrt(f));
#endif
}

SD_DEFINE_VECFNS_UNARY(sqrt, sqrt)

static inline sd_float sd_float_abs(sd_float f) {
#ifdef __AVX512F__
    return _mm512_abs_ps(f);
#elifdef __AVX2__
    __m256i minus_one = _mm256_set1_epi32(-1);
    __m256 abs_mask = _mm256_castsi256_ps(_mm256_srli_epi32(minus_one, 1));
    return _mm256_and_ps(f, abs_mask);
#elifdef __SSE2__
    __m128i minus_one = _mm_set1_epi32(-1);
    __m128 abs_mask = _mm_castsi128_ps(_mm_srli_epi32(minus_one, 1));
    return _mm_and_ps(f, abs_mask);
#elifdef __ARM_FEATURE_SVE
    return svabs_x(svptrue_b32(), f);
#elifdef __ARM_NEON
    return vabsq_f32(f);
#elifdef __riscv_v
    return __riscv_vfabs(f, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_abs(f);
#else
    return SDL_fabsf(f);
#endif
}

SD_DEFINE_VECFNS_UNARY(abs, abs)

static inline sd_float sd_float_negate(sd_float f) {
#ifdef __AVX512F__
    return _mm512_mul_ps(f, _mm512_set1_ps(-1));
#elifdef __AVX2__
    return _mm256_mul_ps(f, _mm256_set1_ps(-1));
#elifdef __SSE2__
    return _mm_mul_ps(f, _mm_set1_ps(-1));
#elifdef __ARM_FEATURE_SVE
    return svneg_x(svptrue_b32(), f);
#elifdef __ARM_NEON
    return vnegq_f32(f);
#elifdef __riscv_v
    return __riscv_vfneg(f, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_neg(f);
#else
    return -f;
#endif
}

SD_DEFINE_VECFNS_UNARY(negate, negate)

static inline sd_float sd_float_trunc(sd_float f) {
#ifdef __AVX512F__
    return _mm512_roundscale_ps(f, _MM_FROUND_TO_ZERO);
#elifdef __AVX2__
    return _mm256_round_ps(f, _MM_FROUND_TO_ZERO | _MM_FROUND_NO_EXC);
#elifdef __ARM_FEATURE_SVE
    return svrintz_x(svptrue_b32(), f);
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_trunc(f);
#else
    return sd_int_tof(sd_float_toi(f));
#endif
}

SD_DEFINE_VECFNS_UNARY(trunc, trunc)

static inline sd_float sd_float_frac(sd_float f) {
    return sd_float_sub(f, sd_float_trunc(f));
}

SD_DEFINE_VECFNS_UNARY(frac, frac)

static inline sd_float sd_float_mla(sd_float addend, sd_float multiplicand, sd_float multiplier) {
#ifdef __AVX512F__
    return _mm512_fmadd_ps(multiplicand, multiplier, addend);
#elifdef __AVX2__
    return _mm256_fmadd_ps(multiplicand, multiplier, addend);
#elifdef __ARM_FEATURE_SVE
    return svmla_x(svptrue_b32(), addend, multiplicand, multiplier);
#elifdef __ARM_NEON
    return vmlaq_f32(addend, multiplicand, multiplier);
#elifdef __riscv_v
    return __riscv_vfmacc(addend, multiplicand, multiplier, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_relaxed_madd(multiplicand, multiplier, addend);
#else
    return sd_float_add(addend, sd_float_mul(multiplicand, multiplier));
#endif
}

SD_DEFINE_VECFNS_TERNARY_VVS(mlsa, mla)
SD_DEFINE_VECFNS_TERNARY_VVV(mla, mla)

static inline sd_float sd_float_mls(sd_float minuend, sd_float multiplicand, sd_float multiplier) {
#ifdef __AVX512F__
    return _mm512_fnmadd_ps(multiplicand, multiplier, minuend);
#elifdef __AVX2__
    return _mm256_fnmadd_ps(multiplicand, multiplier, minuend);
#elifdef __ARM_FEATURE_SVE
    return svmls_x(svptrue_b32(), minuend, multiplicand, multiplier);
#elifdef __ARM_NEON
    return vmlsq_f32(minuend, multiplicand, multiplier);
#elifdef __riscv_v
    return __riscv_vfnmsub(minuend, multiplicand, multiplier, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_relaxed_nmadd(multiplicand, multiplier, minuend);
#else
    return sd_float_sub(minuend, sd_float_mul(multiplicand, multiplier));
#endif
}

SD_DEFINE_VECFNS_TERNARY_VVS(mlss, mls)
SD_DEFINE_VECFNS_TERNARY_VVV(mls, mls)

static inline sd_float sd_float_blend(sd_float bg, sd_float fg, sd_float coeff) {
    return sd_float_mla(bg, sd_float_sub(fg, bg), coeff);
}

SD_DEFINE_VECFNS_TERNARY_VVS(blends, blend)
SD_DEFINE_VECFNS_TERNARY_VVV(blend, blend)

static inline sd_float sd_float_min(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_min_ps(lhs, rhs);
#elifdef __AVX2__
    return _mm256_min_ps(lhs, rhs);
#elifdef __SSE2__
    return _mm_min_ps(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svmin_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vminq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vfmin(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_relaxed_min(lhs, rhs);
#else
    return SDL_min(lhs, rhs);
#endif
}

SD_DEFINE_VECFNS_BINARY_VV(min, min)
SD_DEFINE_VECFNS_BINARY_VS(mins, min)

static inline sd_float sd_float_max(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_max_ps(lhs, rhs);
#elifdef __AVX2__
    return _mm256_max_ps(lhs, rhs);
#elifdef __SSE2__
    return _mm_max_ps(lhs, rhs);
#elifdef __ARM_FEATURE_SVE
    return svmax_x(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vmaxq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vfmax(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_relaxed_max(lhs, rhs);
#else
    return SDL_max(lhs, rhs);
#endif
}

SD_DEFINE_VECFNS_BINARY_VV(max, max)
SD_DEFINE_VECFNS_BINARY_VS(maxs, max)

static inline sd_float sd_float_clamp(sd_float f, sd_float min, sd_float max) {
    return sd_float_min(sd_float_max(f, min), max);
}

SD_DEFINE_VECFNS_TERNARY_VVV(clamp, clamp)
SD_DEFINE_VECFNS_TERNARY_VSS(clamps, clamp)

static inline sd_mask sd_float_lt(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_cmp_ps_mask(lhs, rhs, _CMP_LT_OQ);
#elifdef __AVX2__
    return _mm256_castps_si256(_mm256_cmp_ps(lhs, rhs, _CMP_LT_OQ));
#elifdef __SSE2__
    return _mm_castps_si128(_mm_cmplt_ps(lhs, rhs));
#elifdef __ARM_FEATURE_SVE
    return svcmplt(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vcltq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmflt(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_lt(lhs, rhs);
#else
    return lhs < rhs;
#endif
}

static inline sd_mask sd_float_le(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_cmp_ps_mask(lhs, rhs, _CMP_LE_OQ);
#elifdef __AVX2__
    return _mm256_castps_si256(_mm256_cmp_ps(lhs, rhs, _CMP_LE_OQ));
#elifdef __SSE2__
    return _mm_castps_si128(_mm_cmple_ps(lhs, rhs));
#elifdef __ARM_FEATURE_SVE
    return svcmple(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vcleq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmfle(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_le(lhs, rhs);
#else
    return lhs <= rhs;
#endif
}

static inline sd_mask sd_float_eq(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_cmp_ps_mask(lhs, rhs, _CMP_EQ_OQ);
#elifdef __AVX2__
    return _mm256_castps_si256(_mm256_cmp_ps(lhs, rhs, _CMP_EQ_OQ));
#elifdef __SSE2__
    return _mm_castps_si128(_mm_cmpeq_ps(lhs, rhs));
#elifdef __ARM_FEATURE_SVE
    return svcmpeq(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vceqq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmfeq(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_eq(lhs, rhs);
#else
    return lhs == rhs;
#endif
}

static inline sd_mask sd_float_ne(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_cmp_ps_mask(lhs, rhs, _CMP_NEQ_OQ);
#elifdef __AVX2__
    return _mm256_castps_si256(_mm256_cmp_ps(lhs, rhs, _CMP_NEQ_OQ));
#elifdef __SSE2__
    return _mm_castps_si128(_mm_cmpneq_ps(lhs, rhs));
#elifdef __ARM_FEATURE_SVE
    return svcmpne(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vmvnq_u32(vceqq_f32(lhs, rhs));
#elifdef __riscv_v
    return __riscv_vmfne(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_ne(lhs, rhs);
#else
    return lhs != rhs;
#endif
}

static inline sd_mask sd_float_ge(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_cmp_ps_mask(lhs, rhs, _CMP_GE_OQ);
#elifdef __AVX2__
    return _mm256_castps_si256(_mm256_cmp_ps(lhs, rhs, _CMP_GE_OQ));
#elifdef __SSE2__
    return _mm_castps_si128(_mm_cmpge_ps(lhs, rhs));
#elifdef __ARM_FEATURE_SVE
    return svcmpge(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vcgeq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmfge(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_ge(lhs, rhs);
#else
    return lhs >= rhs;
#endif
}

static inline sd_mask sd_float_gt(sd_float lhs, sd_float rhs) {
#ifdef __AVX512F__
    return _mm512_cmp_ps_mask(lhs, rhs, _CMP_GT_OQ);
#elifdef __AVX2__
    return _mm256_castps_si256(_mm256_cmp_ps(lhs, rhs, _CMP_GT_OQ));
#elifdef __SSE2__
    return _mm_castps_si128(_mm_cmpgt_ps(lhs, rhs));
#elifdef __ARM_FEATURE_SVE
    return svcmpgt(svptrue_b32(), lhs, rhs);
#elifdef __ARM_NEON
    return vcgtq_f32(lhs, rhs);
#elifdef __riscv_v
    return __riscv_vmfgt(lhs, rhs, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_gt(lhs, rhs);
#else
    return lhs > rhs;
#endif
}

static inline sd_mask sd_float_between(sd_float f, sd_float min, sd_float max) {
    return sd_mask_and(sd_float_gt(f, min), sd_float_lt(f, max));
}

static inline sd_float sd_float_sel(sd_mask mask, sd_float fg, sd_float bg) {
#ifdef __AVX512F__
    return _mm512_mask_blend_ps(mask, bg, fg);
#elifdef __AVX2__
    return _mm256_blendv_ps(bg, fg, _mm256_castsi256_ps(mask));
#elifdef __SSE2__
    __m128 select_bg = _mm_andnot_ps(_mm_castsi128_ps(mask), bg);
    __m128 select_fg = _mm_and_ps(_mm_castsi128_ps(mask), fg);
    return _mm_or_ps(select_bg, select_fg);
#elifdef __ARM_FEATURE_SVE
    return svsel(mask, fg, bg);
#elifdef __ARM_NEON
    return vbslq_f32(mask, fg, bg);
#elifdef __riscv_v
    return __riscv_vmerge(bg, fg, mask, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_bitselect(fg, bg, mask);
#else
    return mask ? fg : bg;
#endif
}

static inline sd_vec2 sd_vec2_sel(sd_mask mask, sd_vec2 fg, sd_vec2 bg) {
    return sd_vec2_create(
        sd_float_sel(mask, sd_vx(fg), sd_vx(bg)),
        sd_float_sel(mask, sd_vy(fg), sd_vy(bg))
    );
}

static inline sd_vec3 sd_vec3_sel(sd_mask mask, sd_vec3 fg, sd_vec3 bg) {
    return sd_vec3_create(
        sd_float_sel(mask, sd_vx(fg), sd_vx(bg)),
        sd_float_sel(mask, sd_vy(fg), sd_vy(bg)),
        sd_float_sel(mask, sd_vz(fg), sd_vz(bg))
    );
}

static inline sd_vec4 sd_vec4_sel(sd_mask mask, sd_vec4 fg, sd_vec4 bg) {
    return sd_vec4_create(
        sd_float_sel(mask, sd_vx(fg), sd_vx(bg)),
        sd_float_sel(mask, sd_vy(fg), sd_vy(bg)),
        sd_float_sel(mask, sd_vz(fg), sd_vz(bg)),
        sd_float_sel(mask, sd_vw(fg), sd_vw(bg))
    );
}

static inline sd_float sd_float_range(void) {
#ifdef __AVX512F__
    return _mm512_set_ps(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
#elifdef __AVX2__
    return _mm256_set_ps(7, 6, 5, 4, 3, 2, 1, 0);
#elifdef __SSE2__
    return _mm_set_ps(3, 2, 1, 0);
#elifdef __ARM_FEATURE_SVE
    return svcvt_f32_x(svptrue_b32(), svindex_s32(0, 1));
#elifdef __ARM_NEON
    return (sd_float) { 0, 1, 2, 3 };
#elifdef __riscv_v
    return __riscv_vfcvt_f(__riscv_vid_v_u32m2(sd_length()), sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_make(0, 1, 2, 3);
#else
    return 0;
#endif
}

SD_DEFINE_VECFNS_NULLARY(range, range)

static inline sd_float sd_float_gather(float *src, sd_int index) {
#ifdef __AVX512F__
    return _mm512_i32gather_ps(index, src, 4);
#elifdef __AVX2__
    return _mm256_i32gather_ps(src, index, 4);
#elifdef __SSE2__
    alignas(SD_ALIGN) int32_t idxs[4];
    SDL_memcpy(idxs, &index, sizeof(sd_int));
    return _mm_set_ps(src[idxs[3]], src[idxs[2]], src[idxs[1]], src[idxs[0]]);
#elifdef __ARM_FEATURE_SVE
    return svld1_gather_index(svptrue_b32(), src, index);
#elifdef __ARM_NEON
    return (sd_float) { src[index[0]], src[index[1]], src[index[2]], src[index[3]] };
#elifdef __riscv_v
    vuint32m2_t byte_offset = __riscv_vsll(__riscv_vreinterpret_u32m2(index), 2, sd_length());
    return __riscv_vluxei32(src, byte_offset, sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_make(
        src[wasm_i32x4_extract_lane(index, 0)],
        src[wasm_i32x4_extract_lane(index, 1)],
        src[wasm_i32x4_extract_lane(index, 2)],
        src[wasm_i32x4_extract_lane(index, 3)]
    );
#else
    return src[index];
#endif
}

static inline sd_vec2 sd_vec2_gather(float *src, sd_int index) {
#ifdef __riscv_v
    vuint32m2_t byte_offset = __riscv_vsll(__riscv_vreinterpret_u32m2(index), 3, sd_length());
    return __riscv_vluxseg2ei32_v_f32m2x2(src, byte_offset, sd_length());
#else
    sd_int base = sd_int_shl(index, 1);

    return sd_vec2_create(
        sd_float_gather(src + 0, base),
        sd_float_gather(src + 1, base)
    );
#endif
}

static inline sd_vec3 sd_vec3_gather(float *src, sd_int index) {
#ifdef __riscv_v
    vuint32m2_t byte_offset = __riscv_vmul(__riscv_vreinterpret_u32m2(index), 12, sd_length());
    return __riscv_vluxseg3ei32_v_f32m2x3(src, byte_offset, sd_length());
#else
    sd_int base = sd_int_add(index, sd_int_shl(index, 1));

    return sd_vec3_create(
        sd_float_gather(src + 0, base),
        sd_float_gather(src + 1, base),
        sd_float_gather(src + 2, base)
    );
#endif
}

static inline sd_vec4 sd_vec4_gather(float *src, sd_int index) {
#ifdef __riscv_v
    vuint32m2_t byte_offset = __riscv_vsll(__riscv_vreinterpret_u32m2(index), 4, sd_length());
    return __riscv_vluxseg4ei32_v_f32m2x4(src, byte_offset, sd_length());
#else
    sd_int base = sd_int_shl(index, 2);

    return sd_vec4_create(
        sd_float_gather(src + 0, base),
        sd_float_gather(src + 1, base),
        sd_float_gather(src + 2, base),
        sd_float_gather(src + 3, base)
    );
#endif
}

static inline sd_vec2 sd_vec2_gather_strided(sd_vec2 *src, sd_int index) {
    sd_int rem_mask = sd_int_set(sd_length() - 1);
    sd_int rem = sd_int_and(index, rem_mask);
    sd_int idx = sd_int_and(index, sd_int_not(rem_mask));
           idx = sd_int_shl(idx, 1);
           idx = sd_int_add(idx, rem);

    return sd_vec2_create(
        sd_float_gather((float *)src + sd_length() * 0, idx),
        sd_float_gather((float *)src + sd_length() * 1, idx)
    );
}

static inline sd_vec3 sd_vec3_gather_strided(sd_vec3 *src, sd_int index) {
    sd_int rem_mask = sd_int_set(sd_length() - 1);
    sd_int rem = sd_int_and(index, rem_mask);
    sd_int idx = sd_int_and(index, sd_int_not(rem_mask));
           idx = sd_int_add(idx, sd_int_shl(idx, 1));
           idx = sd_int_add(idx, rem);

    return sd_vec3_create(
        sd_float_gather((float *)src + sd_length() * 0, idx),
        sd_float_gather((float *)src + sd_length() * 1, idx),
        sd_float_gather((float *)src + sd_length() * 2, idx)
    );
}

static inline sd_vec4 sd_vec4_gather_strided(sd_vec4 *src, sd_int index) {
    sd_int rem_mask = sd_int_set(sd_length() - 1);
    sd_int rem = sd_int_and(index, rem_mask);
    sd_int idx = sd_int_and(index, sd_int_not(rem_mask));
           idx = sd_int_shl(idx, 2);
           idx = sd_int_add(idx, rem);

    return sd_vec4_create(
        sd_float_gather((float *)src + sd_length() * 0, idx),
        sd_float_gather((float *)src + sd_length() * 1, idx),
        sd_float_gather((float *)src + sd_length() * 2, idx),
        sd_float_gather((float *)src + sd_length() * 3, idx)
    );
}

static inline float sd_float_first(sd_float f) {
#ifdef __AVX512F__
    return _mm512_cvtss_f32(f);
#elifdef __AVX2__
    return _mm256_cvtss_f32(f);
#elifdef __SSE2__
    return _mm_cvtss_f32(f);
#elifdef __ARM_FEATURE_SVE
    return svlasta(svptrue_b32(), f);
#elifdef __ARM_NEON
    return vgetq_lane_f32(f, 0);
#elifdef __riscv_v
    return __riscv_vfmv_f(f);
#elifdef __wasm_relaxed_simd__
    return wasm_f32x4_extract_lane(f, 0);
#else
    return f;
#endif
}

static inline sd_vec2_scalar sd_vec2_first(sd_vec2 v) {
    return (sd_vec2_scalar) {
        .x = sd_float_first(sd_vx(v)),
        .y = sd_float_first(sd_vy(v))
    };
}

static inline sd_vec3_scalar sd_vec3_first(sd_vec3 v) {
    return (sd_vec3_scalar) {
        .x = sd_float_first(sd_vx(v)),
        .y = sd_float_first(sd_vy(v)),
        .z = sd_float_first(sd_vz(v))
    };
}

static inline sd_vec4_scalar sd_vec4_first(sd_vec4 v) {
    return (sd_vec4_scalar) {
        .x = sd_float_first(sd_vx(v)),
        .y = sd_float_first(sd_vy(v)),
        .z = sd_float_first(sd_vz(v)),
        .w = sd_float_first(sd_vw(v))
    };
}

static inline sd_float sd_float_load(sd_float *src, size_t index) {
#ifdef __AVX512F__
    return _mm512_load_ps(src + index);
#elifdef __AVX2__
    return _mm256_load_ps((float *)src + index * sd_length());
#elifdef __SSE2__
    return _mm_load_ps((float *)src + index * sd_length());
#elifdef __ARM_FEATURE_SVE
    return svld1_vnum(svptrue_b32(), (float *)src, index);
#elifdef __ARM_NEON
    return vld1q_f32((float *)src + index * sd_length());
#elifdef __riscv_v
    return __riscv_vle32_v_f32m2((float *)src + index * sd_length(), sd_length());
#elifdef __wasm_relaxed_simd__
    return wasm_v128_load(src + index);
#else
    return src[index];
#endif
}

static inline sd_vec2 sd_vec2_load(sd_vec2 *src, size_t index) {
    float *base = (float *)src + index * sd_length() * 2;

    return sd_vec2_create(
        sd_float_load((sd_float *)base, 0),
        sd_float_load((sd_float *)base, 1)
    );
}

static inline sd_vec3 sd_vec3_load(sd_vec3 *src, size_t index) {
    float *base = (float *)src + index * sd_length() * 3;

    return sd_vec3_create(
        sd_float_load((sd_float *)base, 0),
        sd_float_load((sd_float *)base, 1),
        sd_float_load((sd_float *)base, 2)
    );
}

static inline sd_vec4 sd_vec4_load(sd_vec4 *src, size_t index) {
    float *base = (float *)src + index * sd_length() * 4;

    return sd_vec4_create(
        sd_float_load((sd_float *)base, 0),
        sd_float_load((sd_float *)base, 1),
        sd_float_load((sd_float *)base, 2),
        sd_float_load((sd_float *)base, 3)
    );
}

static inline void sd_float_store(sd_float *dst, size_t index, sd_float f) {
#ifdef __AVX512F__
    _mm512_store_ps(dst + index, f);
#elifdef __AVX2__
    _mm256_store_ps((float *)dst + index * sd_length(), f);
#elifdef __SSE2__
    _mm_store_ps((float *)dst + index * sd_length(), f);
#elifdef __ARM_FEATURE_SVE
    svst1_vnum(svptrue_b32(), (float *)dst, index, f);
#elifdef __ARM_NEON
    vst1q_f32((float *)dst + index * sd_length(), f);
#elifdef __riscv_v
    __riscv_vse32((float *)dst + index * sd_length(), f, sd_length());
#elifdef __wasm_relaxed_simd__
    wasm_v128_store(dst + index, f);
#else
    dst[index] = f;
#endif
}

static inline void sd_vec2_store(sd_vec2 *src, size_t index, sd_vec2 v) {
    float *sd_base = (float *)src + index * sd_length() * 2;
    sd_float_store((sd_float *)sd_base, 0, sd_vx(v));
    sd_float_store((sd_float *)sd_base, 1, sd_vy(v));
}

static inline void sd_vec3_store(sd_vec3 *src, size_t index, sd_vec3 v) {
    float *sd_base = (float *)src + index * sd_length() * 3;
    sd_float_store((sd_float *)sd_base, 0, sd_vx(v));
    sd_float_store((sd_float *)sd_base, 1, sd_vy(v));
    sd_float_store((sd_float *)sd_base, 2, sd_vz(v));
}

static inline void sd_vec4_store(sd_vec4 *src, size_t index, sd_vec4 v) {
    float *sd_base = (float *)src + index * sd_length() * 4;
    sd_float_store((sd_float *)sd_base, 0, sd_vx(v));
    sd_float_store((sd_float *)sd_base, 1, sd_vy(v));
    sd_float_store((sd_float *)sd_base, 2, sd_vz(v));
    sd_float_store((sd_float *)sd_base, 3, sd_vw(v));
}

static inline float sd_float_loads(sd_float *src, size_t index) {
    return ((float *)src)[index];
}

static inline sd_vec2_scalar sd_vec2_loads(sd_vec2 *src, size_t index) {
    float *sd_base = (float *)src + sd_qot(index) * sd_length() * 2;

    return (sd_vec2_scalar) {
        .x = sd_base[0 * sd_length() + sd_rem(index)],
        .y = sd_base[1 * sd_length() + sd_rem(index)]
    };
}

static inline sd_vec3_scalar sd_vec3_loads(sd_vec3 *src, size_t index) {
    float *sd_base = (float *)src + sd_qot(index) * sd_length() * 3;

    return (sd_vec3_scalar) {
        .x = sd_base[0 * sd_length() + sd_rem(index)],
        .y = sd_base[1 * sd_length() + sd_rem(index)],
        .z = sd_base[2 * sd_length() + sd_rem(index)]
    };
}

static inline sd_vec4_scalar sd_vec4_loads(sd_vec4 *src, size_t index) {
    float *sd_base = (float *)src + sd_qot(index) * sd_length() * 4;
    
    return (sd_vec4_scalar) {
        .x = sd_base[0 * sd_length() + sd_rem(index)],
        .y = sd_base[1 * sd_length() + sd_rem(index)],
        .z = sd_base[2 * sd_length() + sd_rem(index)],
        .w = sd_base[3 * sd_length() + sd_rem(index)]
    };
}

static inline void sd_float_stores(sd_float *dst, size_t index, float x) {
    ((float *)dst)[index] = x;
}

static inline void sd_vec2_stores(sd_vec2 *dst, size_t index, float x, float y) {
    float *sd_base = (float *)dst + sd_qot(index) * sd_length() * 2;
    sd_base[0 * sd_length() + sd_rem(index)] = x;
    sd_base[1 * sd_length() + sd_rem(index)] = y;
}

static inline void sd_vec3_stores(sd_vec3 *dst, size_t index, float x, float y, float z) {
    float *sd_base = (float *)dst + sd_qot(index) * sd_length() * 3;
    sd_base[0 * sd_length() + sd_rem(index)] = x;
    sd_base[1 * sd_length() + sd_rem(index)] = y;
    sd_base[2 * sd_length() + sd_rem(index)] = z;
}

static inline void sd_vec4_stores(sd_vec4 *dst, size_t index, float x, float y, float z, float w) {
    float *sd_base = (float *)dst + sd_qot(index) * sd_length() * 4;
    sd_base[0 * sd_length() + sd_rem(index)] = x;
    sd_base[1 * sd_length() + sd_rem(index)] = y;
    sd_base[2 * sd_length() + sd_rem(index)] = z;
    sd_base[3 * sd_length() + sd_rem(index)] = w;
}

static inline sd_float sd_vec2_dot(sd_vec2 lhs, sd_vec2 rhs) {
    sd_float acc = sd_float_mul(sd_vx(lhs), sd_vx(rhs));
    return sd_float_mla(acc, sd_vy(lhs), sd_vy(rhs));
}

static inline sd_float sd_vec3_dot(sd_vec3 lhs, sd_vec3 rhs) {
    sd_float acc = sd_float_mul(sd_vx(lhs), sd_vx(rhs));
    acc = sd_float_mla(acc, sd_vy(lhs), sd_vy(rhs));
    return sd_float_mla(acc, sd_vz(lhs), sd_vz(rhs));
}

static inline sd_float sd_vec2_length(sd_vec2 v) {
    return sd_float_sqrt(sd_vec2_dot(v, v));
}

static inline sd_float sd_vec3_length(sd_vec3 v) {
    return sd_float_sqrt(sd_vec3_dot(v, v));
}

static inline sd_vec3 sd_vec3_cross(sd_vec3 lhs, sd_vec3 rhs) {
    return sd_vec3_create(
        sd_float_mls(sd_float_mul(sd_vy(lhs), sd_vz(rhs)), sd_vz(lhs), sd_vy(rhs)),
        sd_float_mls(sd_float_mul(sd_vz(lhs), sd_vx(rhs)), sd_vx(lhs), sd_vz(rhs)),
        sd_float_mls(sd_float_mul(sd_vx(lhs), sd_vy(rhs)), sd_vy(lhs), sd_vx(rhs))
    );
}

static inline sd_vec2 sd_vec2_normalize(sd_vec2 v) {
    return sd_vec2_dsqrts(v, sd_vec2_dot(v, v));
}

static inline sd_vec3 sd_vec3_normalize(sd_vec3 v) {
    return sd_vec3_dsqrts(v, sd_vec3_dot(v, v));
}

static inline sd_vec2 sd_vec2_reflect(sd_vec2 v, sd_vec2 nrml) {
    sd_vec2 prj = sd_vec2_muls(nrml, sd_vec2_dot(v, nrml));
    return sd_vec2_mlss(v, prj, sd_float_set(2));
}

static inline sd_vec3 sd_vec3_reflect(sd_vec3 v, sd_vec3 nrml) {
    sd_vec3 prj = sd_vec3_muls(nrml, sd_vec3_dot(v, nrml));
    return sd_vec3_mlss(v, prj, sd_float_set(2));
}

#endif /* STRIDE_H */
