// AVX2 operations for processors that only have AVX (AMD FX). Include after immintrin.h. Does nothing in an AVX2 build.
// Names of the intrinsics are redirected, so the code that uses them stays as it is. Checked by tests/avx1/test.cpp.
#pragma once
#include <immintrin.h>
#if defined(__XOP__)
#include <x86intrin.h>
#endif
#if !defined(__AVX2__)
#define KZ_A1 static inline __attribute__((always_inline, unused))
namespace kz_avx1 {
// ---- shifts by a count per element: counts above 31 give 0, or the sign for sra, as AVX2 does
KZ_A1 __m128i small_count(__m128i n) { return _mm_cmpeq_epi32(_mm_srli_epi32(n, 5), _mm_setzero_si128()); }
#if defined(__XOP__)
KZ_A1 __m128i sllv(__m128i a, __m128i n) { return _mm_and_si128(_mm_shl_epi32(a, _mm_and_si128(n, _mm_set1_epi32(31))), small_count(n)); }
KZ_A1 __m128i srlv(__m128i a, __m128i n) { return _mm_and_si128(_mm_shl_epi32(a, _mm_sub_epi32(_mm_setzero_si128(), _mm_and_si128(n, _mm_set1_epi32(31)))), small_count(n)); }
KZ_A1 __m128i srav(__m128i a, __m128i n) { return _mm_sha_epi32(a, _mm_sub_epi32(_mm_setzero_si128(), _mm_min_epu32(n, _mm_set1_epi32(31)))); }
#else
#define KZ_A1_STEP(op, k) r = _mm_castps_si128(_mm_blendv_ps(_mm_castsi128_ps(r), _mm_castsi128_ps(op(r, 1 << k)), _mm_castsi128_ps(_mm_slli_epi32(n, 31 - k))))
#define KZ_A1_STEPS(op) KZ_A1_STEP(op, 0); KZ_A1_STEP(op, 1); KZ_A1_STEP(op, 2); KZ_A1_STEP(op, 3); KZ_A1_STEP(op, 4)
KZ_A1 __m128i sllv(__m128i a, __m128i n) { __m128i r = a; KZ_A1_STEPS(_mm_slli_epi32); return _mm_and_si128(r, small_count(n)); }
KZ_A1 __m128i srlv(__m128i a, __m128i n) { __m128i r = a; KZ_A1_STEPS(_mm_srli_epi32); return _mm_and_si128(r, small_count(n)); }
KZ_A1 __m128i srav(__m128i a, __m128i n) { n = _mm_min_epu32(n, _mm_set1_epi32(31)); __m128i r = a; KZ_A1_STEPS(_mm_srai_epi32); return r; }
#undef KZ_A1_STEPS
#undef KZ_A1_STEP
#endif
// ---- 256 bits: bitwise through the float unit, the rest in two halves
KZ_A1 __m128i lo(__m256i a) { return _mm256_castsi256_si128(a); }
KZ_A1 __m128i hi(__m256i a) { return _mm256_extractf128_si256(a, 1); }
KZ_A1 __m256i two(__m128i l, __m128i h) { return _mm256_insertf128_si256(_mm256_castsi128_si256(l), h, 1); }
#define KZ_A1_BIT(name, op) KZ_A1 __m256i name(__m256i a, __m256i b) { return _mm256_castps_si256(op(_mm256_castsi256_ps(a), _mm256_castsi256_ps(b))); }
KZ_A1_BIT(or_, _mm256_or_ps) KZ_A1_BIT(and_, _mm256_and_ps) KZ_A1_BIT(andnot_, _mm256_andnot_ps) KZ_A1_BIT(xor_, _mm256_xor_ps)
#undef KZ_A1_BIT
#define KZ_A1_HALVES(name, op) KZ_A1 __m256i name(__m256i a, __m256i b) { return two(op(lo(a), lo(b)), op(hi(a), hi(b))); }
KZ_A1_HALVES(add64, _mm_add_epi64) KZ_A1_HALVES(sub64, _mm_sub_epi64) KZ_A1_HALVES(gt64, _mm_cmpgt_epi64) KZ_A1_HALVES(eq32, _mm_cmpeq_epi32)
KZ_A1_HALVES(minu32, _mm_min_epu32) KZ_A1_HALVES(maxu32, _mm_max_epu32) KZ_A1_HALVES(shuf8, _mm_shuffle_epi8)
KZ_A1_HALVES(sub32, _mm_sub_epi32) KZ_A1_HALVES(packus32, _mm_packus_epi32)
#undef KZ_A1_HALVES
template <int M> KZ_A1 __m256i perm64(__m256i a) { // the four 64-bit elements in any order
    alignas(32) long long s[4]; _mm256_store_si256((__m256i*)s, a); return _mm256_setr_epi64x(s[M & 3], s[M >> 2 & 3], s[M >> 4 & 3], s[M >> 6 & 3]);
}
template <> __attribute__((always_inline, unused)) inline __m256i perm64<0xD8>(__m256i a) { return two(_mm_unpacklo_epi64(lo(a), hi(a)), _mm_unpackhi_epi64(lo(a), hi(a))); }
KZ_A1 __m256i sll64(__m256i a, int n) { return two(_mm_slli_epi64(lo(a), n), _mm_slli_epi64(hi(a), n)); }
KZ_A1 __m256i srl64(__m256i a, int n) { return two(_mm_srli_epi64(lo(a), n), _mm_srli_epi64(hi(a), n)); }
KZ_A1 __m256i blendv8(__m256i a, __m256i b, __m256i m) { return two(_mm_blendv_epi8(lo(a), lo(b), lo(m)), _mm_blendv_epi8(hi(a), hi(b), hi(m))); }
KZ_A1 __m256i sx32_64(__m128i a) { return two(_mm_cvtepi32_epi64(a), _mm_cvtepi32_epi64(_mm_unpackhi_epi64(a, a))); }
KZ_A1 __m256i zx32_64(__m128i a) { return two(_mm_cvtepu32_epi64(a), _mm_cvtepu32_epi64(_mm_unpackhi_epi64(a, a))); }
KZ_A1 __m256i zx16_32(__m128i a) { return two(_mm_cvtepu16_epi32(a), _mm_cvtepu16_epi32(_mm_unpackhi_epi64(a, a))); }
KZ_A1 __m256i perm32(__m256i a, __m256i idx) { // any element from either half: both halves are looked up, bit 2 of the index picks
    const __m256 v = _mm256_castsi256_ps(a), l = _mm256_permute2f128_ps(v, v, 0x00), h = _mm256_permute2f128_ps(v, v, 0x11);
    const __m256 pick = _mm256_castsi256_ps(two(_mm_slli_epi32(lo(idx), 29), _mm_slli_epi32(hi(idx), 29)));
    return _mm256_castps_si256(_mm256_blendv_ps(_mm256_permutevar_ps(l, idx), _mm256_permutevar_ps(h, idx), pick));
}
}
#undef KZ_A1
#undef _mm_blend_epi32
#undef _mm256_slli_epi64
#undef _mm256_permute4x64_epi64
#undef _mm256_srli_epi64
#define _mm_sllv_epi32 ::kz_avx1::sllv
#define _mm_srlv_epi32 ::kz_avx1::srlv
#define _mm_srav_epi32 ::kz_avx1::srav
#define _mm_blend_epi32(a, b, m) _mm_castps_si128(_mm_blend_ps(_mm_castsi128_ps(a), _mm_castsi128_ps(b), (m)))
#define _mm256_or_si256 ::kz_avx1::or_
#define _mm256_and_si256 ::kz_avx1::and_
#define _mm256_andnot_si256 ::kz_avx1::andnot_
#define _mm256_xor_si256 ::kz_avx1::xor_
#define _mm256_add_epi64 ::kz_avx1::add64
#define _mm256_sub_epi64 ::kz_avx1::sub64
#define _mm256_sub_epi32 ::kz_avx1::sub32
#define _mm256_packus_epi32 ::kz_avx1::packus32
#define _mm256_permute4x64_epi64(a, m) ::kz_avx1::perm64<(m)>(a)
#define _mm256_cmpgt_epi64 ::kz_avx1::gt64
#define _mm256_cmpeq_epi32 ::kz_avx1::eq32
#define _mm256_min_epu32 ::kz_avx1::minu32
#define _mm256_max_epu32 ::kz_avx1::maxu32
#define _mm256_shuffle_epi8 ::kz_avx1::shuf8
#define _mm256_slli_epi64 ::kz_avx1::sll64
#define _mm256_srli_epi64 ::kz_avx1::srl64
#define _mm256_blendv_epi8 ::kz_avx1::blendv8
#define _mm256_cvtepi32_epi64 ::kz_avx1::sx32_64
#define _mm256_cvtepu32_epi64 ::kz_avx1::zx32_64
#define _mm256_cvtepu16_epi32 ::kz_avx1::zx16_32
#define _mm256_permutevar8x32_epi32 ::kz_avx1::perm32
#endif
