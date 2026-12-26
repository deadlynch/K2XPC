// Compares runtime/include/kz/avx1_compat.h with plain C++. clang++ -std=c++20 -O2 -march=bdver2 -Iruntime/include tests/avx1/test.cpp
#include "kz/avx1_compat.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#ifdef __AVX2__
#error "build this without AVX2"
#endif
using u8 = uint8_t; using u16 = uint16_t; using u32 = uint32_t; using u64 = uint64_t;
union Q { __m128i v; u8 b[16]; u16 h[8]; u32 w[4]; }; union Y { __m256i v; u8 b[32]; u32 w[8]; u64 d[4]; };
static long bad;
template <class T> static void same(const char* n, const T& got, const T& want) { if (memcmp(&got, &want, sizeof(T)) && bad++ < 20) printf("FAIL %s\n", n); }
int main() {
    std::mt19937_64 g(1); const u32 edge[] = { 0, 1, 31, 32, 33, 63, 64, 127, 128, 255, 256, 0x7fffffff, 0x80000000u, 0xffffffffu };
    for (long t = 0; t < 1000000; t++) {
        Q a, n, r, x; for (int i = 0; i < 4; i++) { a.w[i] = (u32)g(); u64 k = g(); n.w[i] = k & 1 ? edge[(k >> 8) % 14] : (u32)(k >> 8) & 63; }
        for (int i = 0; i < 4; i++) x.w[i] = n.w[i] > 31 ? 0 : a.w[i] << n.w[i]; r.v = _mm_sllv_epi32(a.v, n.v); same("sllv", r, x);
        for (int i = 0; i < 4; i++) x.w[i] = n.w[i] > 31 ? 0 : a.w[i] >> n.w[i]; r.v = _mm_srlv_epi32(a.v, n.v); same("srlv", r, x);
        for (int i = 0; i < 4; i++) x.w[i] = (u32)((int32_t)a.w[i] >> (n.w[i] > 31 ? 31 : n.w[i])); r.v = _mm_srav_epi32(a.v, n.v); same("srav", r, x);
        for (int i = 0; i < 4; i++) x.w[i] = 0b1010 >> i & 1 ? n.w[i] : a.w[i]; r.v = _mm_blend_epi32(a.v, n.v, 0b1010); same("blend32", r, x);
        Y p, q, m, o, e; for (int i = 0; i < 4; i++) { p.d[i] = g(); q.d[i] = g() & 1 ? p.d[i] : g(); m.d[i] = g(); }
#define EACH(name, call, N, f, expr) for (int i = 0; i < N; i++) e.f[i] = expr; o.v = call; same(name, o, e)
        EACH("or", _mm256_or_si256(p.v, q.v), 4, d, p.d[i] | q.d[i]); EACH("and", _mm256_and_si256(p.v, q.v), 4, d, p.d[i] & q.d[i]);
        EACH("andnot", _mm256_andnot_si256(p.v, q.v), 4, d, ~p.d[i] & q.d[i]); EACH("xor", _mm256_xor_si256(p.v, q.v), 4, d, p.d[i] ^ q.d[i]);
        EACH("add64", _mm256_add_epi64(p.v, q.v), 4, d, p.d[i] + q.d[i]); EACH("sub64", _mm256_sub_epi64(p.v, q.v), 4, d, p.d[i] - q.d[i]);
        EACH("cmpgt64", _mm256_cmpgt_epi64(p.v, q.v), 4, d, (int64_t)p.d[i] > (int64_t)q.d[i] ? ~0ull : 0); EACH("cmpeq32", _mm256_cmpeq_epi32(p.v, q.v), 8, w, p.w[i] == q.w[i] ? ~0u : 0);
        EACH("minu32", _mm256_min_epu32(p.v, q.v), 8, w, p.w[i] < q.w[i] ? p.w[i] : q.w[i]); EACH("maxu32", _mm256_max_epu32(p.v, q.v), 8, w, p.w[i] > q.w[i] ? p.w[i] : q.w[i]);
        EACH("sub32", _mm256_sub_epi32(p.v, q.v), 8, w, p.w[i] - q.w[i]);
        { Y s = p; for (int i = 0; i < 8; i++) if (m.w[i] & 1) s.w[i] &= 0x1ffff; union { __m256i v; u16 h[16]; } k, z; // signed input, unsigned 16-bit result, by halves
          for (int i = 0; i < 16; i++) { int32_t c = (int32_t)((i & 4) ? q : s).w[(i & 8 ? 4 : 0) + (i & 3)]; z.h[i] = c < 0 ? 0 : c > 65535 ? 65535 : c; } k.v = _mm256_packus_epi32(s.v, q.v); same("packus32", k, z); }
        EACH("permute64 D8", _mm256_permute4x64_epi64(p.v, 0xD8), 4, d, p.d[0xD8 >> 2 * i & 3]); EACH("permute64 1B", _mm256_permute4x64_epi64(p.v, 0x1B), 4, d, p.d[0x1B >> 2 * i & 3]);
        EACH("shuffle8", _mm256_shuffle_epi8(p.v, m.v), 32, b, m.b[i] & 0x80 ? 0 : p.b[(i & 16) + (m.b[i] & 15)]);
        EACH("slli64", _mm256_slli_epi64(p.v, 29), 4, d, p.d[i] << 29); EACH("srli64", _mm256_srli_epi64(p.v, 63), 4, d, p.d[i] >> 63);
        EACH("blendv8", _mm256_blendv_epi8(p.v, q.v, m.v), 32, b, m.b[i] & 0x80 ? q.b[i] : p.b[i]);
        EACH("sx32_64", _mm256_cvtepi32_epi64(a.v), 4, d, (u64)(int64_t)(int32_t)a.w[i]); EACH("zx32_64", _mm256_cvtepu32_epi64(a.v), 4, d, a.w[i]);
        EACH("zx16_32", _mm256_cvtepu16_epi32(a.v), 8, w, a.h[i]); EACH("permute32", _mm256_permutevar8x32_epi32(p.v, m.v), 8, w, p.w[m.w[i] & 7]);
    }
    printf(bad ? "%ld failures\n" : "all correct\n", bad); return bad != 0;
}
