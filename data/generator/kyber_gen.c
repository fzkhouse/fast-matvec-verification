/* Derived from AC26 kyber512_brlt/src/gen_data_kyber512.c; text output only. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "params.h"
#include "poly.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define KYB_RINV 169

typedef struct {
    uint64_t s;
} rng64_t;

static uint64_t rng_next(rng64_t *r) {
    uint64_t x = r->s;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    r->s = x;
    return x * 2685821657736338717ULL;
}

static int rng_mod(rng64_t *r, int mod) {
    return (int)(rng_next(r) % (uint64_t)mod);
}

static int mod_q(int x) {
    int v = x % KYBER_Q;
    return (v < 0) ? (v + KYBER_Q) : v;
}

static int16_t mul_mod_q_i16(int16_t a, int16_t b) {
    int32_t x = (int32_t)a * (int32_t)b;
    int32_t v = x % KYBER_Q;
    if (v < 0) v += KYBER_Q;
    return (int16_t)v;
}

static void poly_scale_rinv(poly *p) {
    for (int i = 0; i < KYBER_N; i++) {
        p->coeffs[i] = mul_mod_q_i16(p->coeffs[i], (int16_t)KYB_RINV);
    }
}

static void poly_zero(poly *p) {
    memset(p, 0, sizeof(*p));
}

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static uint64_t current_rss_kb(void) {
    FILE *fp = fopen("/proc/self/status", "r");
    if (!fp) return 0;

    char line[256];
    uint64_t rss = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "VmRSS:", 6) == 0) {
            unsigned long long tmp = 0;
            if (sscanf(line + 6, "%llu", &tmp) == 1) {
                rss = (uint64_t)tmp;
            }
            break;
        }
    }

    fclose(fp);
    return rss;
}

static void rand_poly_q(poly *p, rng64_t *rng) {
    for (int i = 0; i < KYBER_N; i++) {
        p->coeffs[i] = (int16_t)rng_mod(rng, KYBER_Q);
    }
}

static int mkdir_p(const char *dir) {
    char tmp[PATH_MAX];
    size_t len = strlen(dir);
    if (len == 0 || len >= sizeof(tmp)) return -1;
    memcpy(tmp, dir, len + 1);

    if (tmp[len - 1] == '/') tmp[len - 1] = '\0';

    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0777) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, 0777) != 0 && errno != EEXIST) return -1;
    return 0;
}

static int write_poly_line(FILE *f, const poly *p) {
    for (int i = 0; i < KYBER_N; i++) {
        int v = mod_q((int)p->coeffs[i]);
        if (i + 1 == KYBER_N) {
            if (fprintf(f, "%d\n", v) < 0) return -1;
        } else {
            if (fprintf(f, "%d ", v) < 0) return -1;
        }
    }
    return 0;
}

static int write_grid(const char *path, int rows, int cols, const poly *arr) {
    FILE *f = fopen(path, "w");
    if (!f) return -1;

    if (fprintf(f, "%d %d %d %d\n", KYBER_Q, KYBER_N, rows, cols) < 0) {
        fclose(f);
        return -1;
    }

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            const poly *p = &arr[r * cols + c];
            if (write_poly_line(f, p) != 0) {
                fclose(f);
                return -1;
            }
        }
    }

    fclose(f);
    return 0;
}

static int write_table(
    const char *path,
    int R, int T,
    int K, int L,
    const poly *A_ntt,
    rng64_t *rng,
    uint64_t *table_elapsed_ns,
    double *table_avg_rss_kb,
    uint64_t *table_peak_rss_kb
) {
    FILE *f = fopen(path, "w");
    if (!f) return -1;

    uint64_t t0 = now_ns();
    uint64_t rss_sum = 0;
    uint64_t rss_cnt = 0;
    uint64_t rss_peak = 0;

    if (table_avg_rss_kb) {
        uint64_t rss = current_rss_kb();
        rss_sum += rss;
        rss_cnt += 1;
        if (rss > rss_peak) rss_peak = rss;
    }

    if (fprintf(f, "%d %d %d %d %d %d\n", KYBER_Q, KYBER_N, R, T, K, L) < 0) {
        fclose(f);
        return -1;
    }

    for (int row = 0; row < R; row++) {
        for (int i = 0; i < T; i++) {
            int v = rng_mod(rng, KYBER_Q);
            if (i + 1 == T) {
                if (fprintf(f, "%d\n", v) < 0) { fclose(f); return -1; }
            } else {
                if (fprintf(f, "%d ", v) < 0) { fclose(f); return -1; }
            }
        }

        poly *gamma_ntt = NULL;
        if (posix_memalign((void **)&gamma_ntt, 32, (size_t)K * sizeof(poly)) != 0) {
            fclose(f);
            return -1;
        }

        for (int k = 0; k < K; k++) {
            poly g;
            rand_poly_q(&g, rng);
            gamma_ntt[k] = g;
            poly_ntt(&gamma_ntt[k]);
            poly_reduce(&gamma_ntt[k]);

            if (write_poly_line(f, &gamma_ntt[k]) != 0) {
                free(gamma_ntt);
                fclose(f);
                return -1;
            }
        }

        for (int l = 0; l < L; l++) {
            poly acc;
            poly_zero(&acc);

            for (int k = 0; k < K; k++) {
                poly tmp;
                const poly *Akl = &A_ntt[k * L + l];
                poly_basemul_montgomery(&tmp, Akl, &gamma_ntt[k]);
                poly_add(&acc, &acc, &tmp);
                poly_reduce(&acc);
            }

            if (write_poly_line(f, &acc) != 0) {
                free(gamma_ntt);
                fclose(f);
                return -1;
            }
        }

        free(gamma_ntt);

        if (table_avg_rss_kb) {
            uint64_t rss = current_rss_kb();
            rss_sum += rss;
            rss_cnt += 1;
            if (rss > rss_peak) rss_peak = rss;
        }
    }

    fclose(f);

    if (table_elapsed_ns) *table_elapsed_ns = now_ns() - t0;
    if (table_avg_rss_kb) {
        *table_avg_rss_kb = (rss_cnt == 0) ? 0.0 : (double)rss_sum / (double)rss_cnt;
    }
    if (table_peak_rss_kb) *table_peak_rss_kb = rss_peak;
    return 0;
}

static void usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s <out_dir> <azu_rows> <table_rows> <table_t> <K> <L> <seed> [suffix]\n"
        "Example:\n"
        "  %s data/generated/kyber512 8 19 256 5 9 2026 5_9_8\n",
        prog, prog);
}

int main(int argc, char **argv) {
    if (argc != 8 && argc != 9) {
        usage(argv[0]);
        return 1;
    }

    const char *out_dir = argv[1];
    int azu_rows   = atoi(argv[2]);
    int table_rows = atoi(argv[3]);
    int table_t    = atoi(argv[4]);
    int K          = atoi(argv[5]);
    int L          = atoi(argv[6]);
    uint64_t seed  = (uint64_t)strtoull(argv[7], NULL, 10);

    char suffix_buf[64];
    const char *suffix = NULL;
    if (argc == 9) {
        suffix = argv[8];
    } else {
        snprintf(suffix_buf, sizeof(suffix_buf), "%d", azu_rows);
        suffix = suffix_buf;
    }

    if (azu_rows <= 0 || table_rows <= 0 || table_t <= 0 || K <= 0 || L <= 0) {
        fprintf(stderr, "invalid args: azu_rows/table_rows/table_t/K/L must be > 0\n");
        return 1;
    }

    if (mkdir_p(out_dir) != 0) {
        fprintf(stderr, "mkdir_p failed: %s (%s)\n", out_dir, strerror(errno));
        return 1;
    }

    rng64_t rng = { .s = (seed == 0 ? 0x9e3779b97f4a7c15ULL : seed) };

    poly *A_coeff = NULL;
    poly *A_ntt = NULL;
    if (posix_memalign((void **)&A_coeff, 32, (size_t)K * L * sizeof(poly)) != 0 ||
        posix_memalign((void **)&A_ntt, 32, (size_t)K * L * sizeof(poly)) != 0) {
        fprintf(stderr, "aligned alloc failed\n");
        free(A_coeff);
        free(A_ntt);
        return 1;
    }

    for (int i = 0; i < K * L; i++) {
        rand_poly_q(&A_coeff[i], &rng);
        A_ntt[i] = A_coeff[i];
        poly_ntt(&A_ntt[i]);
        poly_reduce(&A_ntt[i]);
    }

    char pAcoeff[PATH_MAX], pAntt[PATH_MAX], pz[PATH_MAX], pu[PATH_MAX], ptab[PATH_MAX];
    snprintf(pAcoeff, sizeof(pAcoeff), "%s/mat_A_coeff_%s.txt", out_dir, suffix);
    snprintf(pAntt,   sizeof(pAntt),   "%s/mat_A_ntt_%s.txt",   out_dir, suffix);
    snprintf(pz,      sizeof(pz),      "%s/mat_z_%s.txt",       out_dir, suffix);
    snprintf(pu,      sizeof(pu),      "%s/mat_u_%s.txt",       out_dir, suffix);
    snprintf(ptab,    sizeof(ptab),    "%s/table_%s.txt",       out_dir, suffix);

    if (write_grid(pAcoeff, K, L, A_coeff) != 0) {
        fprintf(stderr, "write failed: A_coeff\n");
        return 1;
    }
    if (write_grid(pAntt, K, L, A_ntt) != 0) {
        fprintf(stderr, "write failed: A_ntt\n");
        return 1;
    }

    uint64_t table_elapsed_ns = 0;
    double table_avg_rss_kb = 0.0;
    uint64_t table_peak_rss_kb = 0;

    printf("[table_begin]\n");
    fflush(stdout);

    if (write_table(ptab, table_rows, table_t, K, L, A_ntt, &rng,
                    &table_elapsed_ns, &table_avg_rss_kb, &table_peak_rss_kb) != 0) {
        fprintf(stderr, "write failed: table\n");
        return 1;
    }

    printf("table_time=%.6f s table_avg_rss_kb=%.0f table_peak_rss_kb=%llu\n",
           (double)table_elapsed_ns / 1e9,
           table_avg_rss_kb,
           (unsigned long long)table_peak_rss_kb);
    printf("[table_end]\n");
    fflush(stdout);

    size_t z_count = (size_t)azu_rows * L;
    size_t u_count = (size_t)azu_rows * K;
    poly *z = NULL;
    poly *u = NULL;

    if (posix_memalign((void **)&z, 32, z_count * sizeof(poly)) != 0 ||
        posix_memalign((void **)&u, 32, u_count * sizeof(poly)) != 0) {
        fprintf(stderr, "aligned alloc failed\n");
        free(z);
        free(u);
        return 1;
    }
    memset(z, 0, z_count * sizeof(poly));
    memset(u, 0, u_count * sizeof(poly));

    for (int r = 0; r < azu_rows; r++) {
        poly *z_ntt = NULL;
        if (posix_memalign((void **)&z_ntt, 32, (size_t)L * sizeof(poly)) != 0) {
            fprintf(stderr, "aligned alloc failed\n");
            free(z);
            free(u);
            return 1;
        }

        for (int l = 0; l < L; l++) {
            rand_poly_q(&z[r * L + l], &rng);
            z_ntt[l] = z[r * L + l];
            poly_ntt(&z_ntt[l]);
            poly_reduce(&z_ntt[l]);
        }

        for (int k = 0; k < K; k++) {
            poly acc;
            poly_zero(&acc);

            for (int l = 0; l < L; l++) {
                poly tmp;
                const poly *Akl = &A_ntt[k * L + l];
                poly_basemul_montgomery(&tmp, Akl, &z_ntt[l]);
                poly_add(&acc, &acc, &tmp);
                poly_reduce(&acc);
            }

            u[r * K + k] = acc;
            poly_invntt_tomont(&u[r * K + k]);
            poly_scale_rinv(&u[r * K + k]);
            poly_reduce(&u[r * K + k]);
        }

        free(z_ntt);
    }

    // 输出文本格式
    if (write_grid(pz, azu_rows, L, z) != 0) {
        fprintf(stderr, "write failed: z\n");
        free(z);
        free(u);
        return 1;
    }
    if (write_grid(pu, azu_rows, K, u) != 0) {
        fprintf(stderr, "write failed: u\n");
        free(z);
        free(u);
        return 1;
    }
    free(z);
    free(u);
    free(A_coeff);
    free(A_ntt);

    printf("generated:\n%s\n%s\n%s\n%s\n%s\n", pAcoeff, pAntt, pz, pu, ptab);
    return 0;
}
