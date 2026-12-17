#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#define __STDC_WANT_LIB_EXT1__ 1
/*
 * dse-lgpd-zeroize-c17 — Reference Artifact for ZND-16 (v1.2.0)
 * Dead-Store Elimination (DSE) in Optimizing C17 Compilers vs. Deterministic RAM Erasure
 * Author: R. Morbeck (Merun Labs, Brasilia, DF, Brazil) | ORCID: 0009-0009-8291-4263
 * License: MIT
 */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32) && (defined(__GLIBC__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__))
#include <strings.h>
#endif

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define NOINLINE __declspec(noinline)
static double now_ns(void) {
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER t;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1e9 / (double)freq.QuadPart;
}
#else
#include <time.h>
#define NOINLINE __attribute__((noinline))
static double now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}
#endif

/* Deterministic portable volatile-pointer memory scrubber (zero OS dependency) */
static inline void secure_zero_volatile(void *ptr, size_t len) {
    volatile uint8_t *p = (volatile uint8_t *)ptr;
    while (len--) {
        *p++ = 0u;
    }
}

/* Word-sized volatile scrubber (64-bit aligned fast path + byte tail) */
static inline void secure_zero_volatile_u64(void *ptr, size_t len) {
    volatile uint64_t *p64 = (volatile uint64_t *)ptr;
    size_t n64 = len >> 3;
    while (n64--) {
        *p64++ = 0ull;
    }
    volatile uint8_t *p8 = (volatile uint8_t *)p64;
    size_t rem = len & 7u;
    while (rem--) {
        *p8++ = 0u;
    }
}

/* Portable OS-backed erasure wrapper (SecureZeroMemory / explicit_bzero / memset_s / volatile fallback) */
static inline void secure_zero_os(void *ptr, size_t len) {
#ifdef _WIN32
    SecureZeroMemory(ptr, len);
#elif defined(__GLIBC__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
    explicit_bzero(ptr, len);
#elif defined(__STDC_LIB_EXT1__)
    memset_s(ptr, len, 0, len);
#else
    secure_zero_volatile(ptr, len);
#endif
}

/* Guaranteed non-zero secret byte pattern (range 0x21..0xFC, never 0x00 -> zero false hits on zeroed RAM) */
static inline uint8_t secret_byte(uint32_t seed, size_t i) {
    return (uint8_t)(0x21u + (((seed + (uint32_t)i * 37u) ^ 0xA5u) % 0xDCu));
}

/* Simple deterministic mixing workload representing PII/key digest on stack */
static inline uint32_t mix_secret_buffer(const uint8_t *buf, size_t n, uint32_t seed) {
    uint32_t h = seed ^ 0x811c9dc5u;
    for (size_t i = 0; i < n; i++) {
        h ^= (uint32_t)buf[i];
        h *= 0x01000193u;
    }
    return h;
}

/* Case 1: Naive memset on dead stack buffer -> susceptible to compiler DSE */
NOINLINE uint32_t erase_naive_memset_64(uint32_t seed) {
    uint8_t secret[64];
    for (size_t i = 0; i < sizeof(secret); i++) {
        secret[i] = secret_byte(seed, i);
    }
    uint32_t out = mix_secret_buffer(secret, sizeof(secret), seed);
    memset(secret, 0, sizeof(secret)); /* DEAD STORE: compiler may elide completely */
    return out;
}

/* Case 2: Byte-wise volatile barrier */
NOINLINE uint32_t erase_volatile_u8_64(uint32_t seed) {
    uint8_t secret[64];
    for (size_t i = 0; i < sizeof(secret); i++) {
        secret[i] = secret_byte(seed, i);
    }
    uint32_t out = mix_secret_buffer(secret, sizeof(secret), seed);
    secure_zero_volatile(secret, sizeof(secret));
    return out;
}

/* Case 3: Word-wise 64-bit volatile barrier (8x fewer stores) */
NOINLINE uint32_t erase_volatile_u64_64(uint32_t seed) {
    uint64_t secret_aligned[8];
    uint8_t *secret = (uint8_t *)secret_aligned;
    for (size_t i = 0; i < 64u; i++) {
        secret[i] = secret_byte(seed, i);
    }
    uint32_t out = mix_secret_buffer(secret, 64u, seed);
    secure_zero_volatile_u64(secret_aligned, sizeof(secret_aligned));
    return out;
}

/* Case 4: OS primitive (SecureZeroMemory on Windows / explicit_bzero on Linux/BSD) */
NOINLINE uint32_t erase_os_primitive_64(uint32_t seed) {
    uint8_t secret[64];
    for (size_t i = 0; i < sizeof(secret); i++) {
        secret[i] = secret_byte(seed, i);
    }
    uint32_t out = mix_secret_buffer(secret, sizeof(secret), seed);
    secure_zero_os(secret, sizeof(secret));
    return out;
}

/* Heuristic stack residual probe (reads previous frame area via volatile pointer without zero-byte false hits) */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wuninitialized"
#endif
NOINLINE uint32_t probe_stack_residue(uint32_t expected_seed, size_t *nonzero_bytes) {
    volatile uint8_t probe[96];
    const volatile uint8_t *vp = probe;
    size_t matches = 0;
    size_t nz = 0;
    for (size_t i = 0; i < sizeof(probe); i++) {
        uint8_t b = vp[i];
        if (b != 0u) {
            nz++;
            for (size_t k = 0; k < 64u; k++) {
                if (b == secret_byte(expected_seed, k)) { matches++; break; }
            }
        }
    }
    *nonzero_bytes = nz;
    return (uint32_t)matches;
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif

static int cmp_dbl(const void *a, const void *b) {
    double da = *(const double *)a, db = *(const double *)b;
    return (da > db) - (da < db);
}

typedef struct { double median; double riqr_pct; } Stat;

static Stat compute_stat(double *vals, int n) {
    qsort(vals, (size_t)n, sizeof(double), cmp_dbl);
    double med = (n & 1) ? vals[n / 2] : 0.5 * (vals[n / 2 - 1] + vals[n / 2]);
    double q1 = vals[n / 4];
    double q3 = vals[(3 * n) / 4];
    Stat s;
    s.median = med;
    s.riqr_pct = (med > 0.0) ? ((q3 - q1) / med) * 100.0 : 0.0;
    return s;
}

typedef uint32_t (*fn_t)(uint32_t);

static double run_batch(fn_t fn, int iters, uint32_t *sink) {
    uint32_t acc = 0;
    double t0 = now_ns();
    for (int i = 0; i < iters; i++) {
        acc ^= fn((uint32_t)i);
    }
    double t1 = now_ns();
    *sink ^= acc;
    return (t1 - t0) / (double)iters;
}

static void abba_compare(const char *label, fn_t base, fn_t cand, int rounds, int iters, uint32_t *sink) {
    double ratios[32], t_base[64], t_cand[64];
    int nb = 0, nc = 0;
    /* Warmup */
    (void)run_batch(base, iters / 4, sink);
    (void)run_batch(cand, iters / 4, sink);
    for (int r = 0; r < rounds; r++) {
        double a1 = run_batch(base, iters, sink);
        double b1 = run_batch(cand, iters, sink);
        double b2 = run_batch(cand, iters, sink);
        double a2 = run_batch(base, iters, sink);
        t_base[nb++] = a1; t_base[nb++] = a2;
        t_cand[nc++] = b1; t_cand[nc++] = b2;
        double ma = 0.5 * (a1 + a2);
        double mb = 0.5 * (b1 + b2);
        ratios[r] = mb / ma; /* overhead ratio: cand / base */
    }
    Stat sb = compute_stat(t_base, nb);
    Stat sc = compute_stat(t_cand, nc);
    Stat sr = compute_stat(ratios, rounds);
    printf("%-28s | base=%6.2f ns | cand=%6.2f ns | ratio=%5.3fx | delta=%+6.2f ns | rIQR=%4.2f%%\n",
           label, sb.median, sc.median, sr.median, sc.median - sb.median, sr.riqr_pct);
}

/* Throughput benchmark for buffers (64 B .. 64 KiB, including 512 B & 768 B crossover points) */
static void bench_buffer_sizes(uint32_t *sink) {
    const size_t sizes[] = {64, 256, 512, 768, 1024, 4096, 16384, 65536};
    uint8_t *buf = (uint8_t *)calloc(65536, 1);
    if (!buf) return;
    printf("\n=== Buffer Erasure Scaling (Symmetric ABBA r=15: volatile_u8 vs volatile_u64 vs OS) ===\n");
    for (size_t si = 0; si < sizeof(sizes) / sizeof(sizes[0]); si++) {
        size_t sz = sizes[si];
        int iters = (sz <= 512) ? 200000 : (sz <= 4096 ? 40000 : 4000);
        double u8_ns[15], u64_ns[15], os_ns[15], spd_u64[15];
        for (int r = 0; r < 15; r++) {
            double t0 = now_ns();
            for (int i = 0; i < iters; i++) { buf[0] = (uint8_t)i; secure_zero_volatile(buf, sz); }
            double a1 = (now_ns() - t0) / (double)iters;

            t0 = now_ns();
            for (int i = 0; i < iters; i++) { buf[0] = (uint8_t)i; secure_zero_volatile_u64(buf, sz); }
            double b1 = (now_ns() - t0) / (double)iters;

            t0 = now_ns();
            for (int i = 0; i < iters; i++) { buf[0] = (uint8_t)i; secure_zero_os(buf, sz); }
            double c1 = (now_ns() - t0) / (double)iters;

            t0 = now_ns();
            for (int i = 0; i < iters; i++) { buf[0] = (uint8_t)i; secure_zero_os(buf, sz); }
            double c2 = (now_ns() - t0) / (double)iters;

            t0 = now_ns();
            for (int i = 0; i < iters; i++) { buf[0] = (uint8_t)i; secure_zero_volatile_u64(buf, sz); }
            double b2 = (now_ns() - t0) / (double)iters;

            t0 = now_ns();
            for (int i = 0; i < iters; i++) { buf[0] = (uint8_t)i; secure_zero_volatile(buf, sz); }
            double a2 = (now_ns() - t0) / (double)iters;

            u8_ns[r] = 0.5 * (a1 + a2);
            u64_ns[r] = 0.5 * (b1 + b2);
            os_ns[r] = 0.5 * (c1 + c2);
            spd_u64[r] = u8_ns[r] / u64_ns[r];
            *sink ^= buf[sz - 1];
        }
        Stat s8 = compute_stat(u8_ns, 15);
        Stat s64 = compute_stat(u64_ns, 15);
        Stat sos = compute_stat(os_ns, 15);
        Stat ssp = compute_stat(spd_u64, 15);
        printf("size=%5zu B | vol_u8=%8.2f ns | vol_u64=%7.2f ns (%4.2fx, rIQR=%4.2f%%) | OS=%7.2f ns | BW_u64=%5.2f GB/s\n",
               sz, s8.median, s64.median, ssp.median, ssp.riqr_pct, sos.median, (double)sz / s64.median);
    }
    free(buf);
}

int main(void) {
    uint32_t sink = 0;
    /* 1. Bit-exact parity verification */
    uint32_t r1 = erase_naive_memset_64(0x12345678u);
    uint32_t r2 = erase_volatile_u8_64(0x12345678u);
    uint32_t r3 = erase_volatile_u64_64(0x12345678u);
    uint32_t r4 = erase_os_primitive_64(0x12345678u);
    if (r1 != r2 || r2 != r3 || r3 != r4) {
        fprintf(stderr, "PARITY FAIL\n");
        return 1;
    }
    printf("PARITY_OK: hash=0x%08x (all 4 erasure strategies bit-identical)\n", r1);

    /* 2. Live stack forensics check */
    size_t nz1 = 0, nz2 = 0, nz3 = 0, nz4 = 0;
    (void)erase_naive_memset_64(0xCAFEBABEu);
    uint32_t m1 = probe_stack_residue(0xCAFEBABEu, &nz1);
    (void)erase_volatile_u8_64(0xCAFEBABEu);
    uint32_t m2 = probe_stack_residue(0xCAFEBABEu, &nz2);
    (void)erase_volatile_u64_64(0xCAFEBABEu);
    uint32_t m3 = probe_stack_residue(0xCAFEBABEu, &nz3);
    (void)erase_os_primitive_64(0xCAFEBABEu);
    uint32_t m4 = probe_stack_residue(0xCAFEBABEu, &nz4);
    printf("STACK_PROBE: naive_memset(nz=%zu,hits=%u) | vol_u8(nz=%zu,hits=%u) | vol_u64(nz=%zu,hits=%u) | os_prim(nz=%zu,hits=%u)\n",
           nz1, m1, nz2, m2, nz3, m3, nz4, m4);

    /* 3. ABBA microbenchmark (64 B secret workload, r=15) */
    printf("\n=== 64-Byte Secret Lifecycle Overhead (ABBA r=15, iters=300000) ===\n");
    abba_compare("vol_u8  vs naive_memset", erase_naive_memset_64, erase_volatile_u8_64, 15, 300000, &sink);
    abba_compare("vol_u64 vs naive_memset", erase_naive_memset_64, erase_volatile_u64_64, 15, 300000, &sink);
    abba_compare("os_prim vs naive_memset", erase_naive_memset_64, erase_os_primitive_64, 15, 300000, &sink);

    /* 4. Scaling across buffer sizes */
    bench_buffer_sizes(&sink);
    printf("\nSINK=0x%08x\n", sink);
    return 0;
}
