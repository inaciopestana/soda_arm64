/* prof SECONDS OUTFILE NAME... : samples every CPU with perf_event_open and says where the programs whose command line has NAME spend it.
 * Only addresses inside libraries are written: no text, no names of documents. Also "prof stats NAME": FEX's own counters (/dev/shm). */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#define PAGES 256
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static int cmd_has(int pid, char **names, int n, char *out)
{
    char p[64], b[2048]; FILE *f; size_t r, i; snprintf(p, sizeof p, "/proc/%d/cmdline", pid); if (!(f = fopen(p, "r"))) return 0;
    r = fread(b, 1, sizeof b - 1, f); fclose(f); b[r] = 0; for (i = 0; i < r; i++) if (!b[i]) b[i] = ' ';
    if (strstr(b, "begin.sh") || strstr(b, "watchdog.py") || strstr(b, "launch.sh") || strstr(b, "/prof ") || strstr(b, "tee ")) return 0;
    for (int k = 0; k < n; k++) if (strcasestr(b, names[k])) { snprintf(out, 40, "%s", names[k]); return 1; }
    return 0;
}
/* ---- counters of FEX */
struct head { uint8_t ver, type; uint16_t size; char fex[48]; uint32_t head, bytes, pad; };
struct st { uint32_t next, tid; uint64_t jit, sig, bus, smc, flt, miss, rl, wl, count, hit, dmiss, look, pad; };
static int stats(char **names, int nn)
{
    DIR *d = opendir("/dev/shm"); struct dirent *e; static char b[1 << 20]; uint64_t hz = 1000000000; int any = 0;
#ifdef __aarch64__
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(hz));
#endif
    while (d && (e = readdir(d))) { int pid, th = 0; char p[300], who[40]; FILE *f; size_t r; struct head *h = (void *)b; struct st s = {0}; uint64_t top = 0;
        if (sscanf(e->d_name, "fex-%d-stats", &pid) != 1 || !cmd_has(pid, names, nn, who)) continue;
        snprintf(p, sizeof p, "/dev/shm/%s", e->d_name); if (!(f = fopen(p, "r"))) continue; r = fread(b, 1, sizeof b, f); fclose(f); if (r < sizeof *h || !h->size) continue;
        for (uint32_t o = h->head, k = 0; o && o + h->size <= r && k < 5000; k++) { struct st *t = (void *)(b + o); th++; s.jit += t->jit; s.count += t->count; s.hit += t->hit; s.dmiss += t->dmiss; s.look += t->look; s.sig += t->sig; s.smc += t->smc; if (t->jit > top) top = t->jit; o = t->next; }
        printf("translation %s: threads=%d ms=%.0f (busiest thread %.0f) blocks_translated=%lu blocks_from_disk=%lu disk_ms=%.0f invalidations=%lu\n", who, th, s.jit * 1000.0 / hz, top * 1000.0 / hz, (long)s.count, (long)s.hit, s.look * 1000.0 / hz, (long)s.smc); any = 1; }
    if (d) closedir(d); if (!any) printf("translation: no counters in /dev/shm\n"); return 0;
}
/* ---- samples */
struct sample { int pid, tid; uint64_t ip, user, caller, up[4], r[4]; uint8_t kernel; };
/* registers: x9 and x17 (target of a call), x22 (address that FEX looks for in ContextImpl::CompileBlock), x30 */
#ifdef __aarch64__
static const int regs[4] = {9, 17, 22, 30};
#else
static const int regs[4] = {0, 1, 2, 8};
#endif
static struct sample *S; static size_t nS, mS;
static struct { int pid, want; char name[40]; } *P; static int nP; static struct { int pid; long n; } others[4096]; static int nO; static long total, idle;
static char **N; static int nN;
static int wanted(int pid)
{
    for (int i = nP - 1; i >= 0; i--) if (P[i].pid == pid) return P[i].want ? i + 1 : 0;
    P = realloc(P, (nP + 1) * sizeof *P); P[nP].pid = pid; P[nP].want = cmd_has(pid, N, nN, P[nP].name); return P[nP++].want ? nP : 0;
}
static void forget(void) { for (int i = 0; i < nP; i++) if (!P[i].want) P[i--] = P[--nP]; }
struct ring { int fd; struct perf_event_mmap_page *m; };
static void drain(struct ring *r)
{
    uint64_t head = __atomic_load_n(&r->m->data_head, __ATOMIC_ACQUIRE), tail = r->m->data_tail, size = (uint64_t)PAGES * sysconf(_SC_PAGESIZE); char *base = (char *)r->m + sysconf(_SC_PAGESIZE); static char buf[1 << 16];
    while (tail < head) { struct perf_event_header h; uint64_t o = tail % size, i; for (i = 0; i < sizeof h; i++) ((char *)&h)[i] = base[(o + i) % size]; if (!h.size) break;
        for (i = 0; i < h.size; i++) buf[i] = base[(o + i) % size]; tail += h.size;
        if (h.type != PERF_RECORD_SAMPLE) continue;
        uint64_t *q = (uint64_t *)(buf + sizeof h), ip = q[0]; uint32_t *id = (uint32_t *)(q + 1); int pid = id[0], tid = id[1]; uint64_t n = q[2], *c = q + 3; total++;
        if (!pid) { idle++; continue; }
        if (!wanted(pid)) { int k; for (k = 0; k < nO; k++) if (others[k].pid == pid) break; if (k < 4096) { if (k == nO) others[nO++].pid = pid; others[k].n++; } continue; }
        if (nS == mS) S = realloc(S, (mS = mS ? mS * 2 : 65536) * sizeof *S);
        struct sample *s = &S[nS++]; memset(s, 0, sizeof *s); s->pid = pid; s->tid = tid; s->ip = ip; s->kernel = (h.misc & PERF_RECORD_MISC_CPUMODE_MASK) == PERF_RECORD_MISC_KERNEL;
        int user = !s->kernel, got = 0; for (i = 0; i < n && got < 6; i++) { if (c[i] == PERF_CONTEXT_USER) { user = 1; continue; } if (c[i] >= PERF_CONTEXT_MAX) { user = 0; continue; } if (user) { if (!got) s->user = c[i]; else if (got == 1) s->caller = c[i]; else s->up[got - 2] = c[i]; got++; } }
        uint64_t *rg = c + n; if ((char *)(rg + 1) <= buf + h.size && *rg++) for (i = 0; i < 4 && (char *)(rg + 1) <= buf + h.size; i++) s->r[i] = *rg++;
        if (!s->kernel && !s->user) s->user = ip; }
    __atomic_store_n(&r->m->data_tail, tail, __ATOMIC_RELEASE);
}
struct map { uint64_t a, b, off; char *file; int pe; };
static int maps(int pid, struct map **out)
{
    char p[64], l[1400]; FILE *f; struct map *m = NULL; int n = 0; snprintf(p, sizeof p, "/proc/%d/maps", pid); if (!(f = fopen(p, "r"))) { *out = NULL; return 0; }
    while (fgets(l, sizeof l, f)) { unsigned long a, b, off; int k = 0; if (sscanf(l, "%lx-%lx %*s %lx %*s %*s %n", &a, &b, &off, &k) < 3) continue; l[strcspn(l, "\n")] = 0; m = realloc(m, (n + 1) * sizeof *m); m[n].a = a; m[n].b = b; m[n].off = off; m[n].pe = 0; m[n].file = strdup(k ? l + k : "");
        char *x = strrchr(m[n].file, '.'); if (x && !off && (!strcasecmp(x, ".dll") || !strcasecmp(x, ".exe") || !strcasecmp(x, ".drv"))) { unsigned char h[1024]; int fd = open(m[n].file, O_RDONLY); if (fd >= 0) { if (pread(fd, h, sizeof h, 0) == sizeof h) { uint32_t e = *(uint32_t *)(h + 60); if (e < 900) { m[n].pe = 1; m[n].b = a + *(uint32_t *)(h + e + 80); } } close(fd); } }
        n++; }
    fclose(f); *out = m; return n;
}
static void place(struct map *m, int n, uint64_t ip, char *out)
{
    for (int i = 0; i < n; i++) if (m[i].pe && ip >= m[i].a && ip < m[i].b) { char *s = strrchr(m[i].file, '/'); snprintf(out, 200, "%s %lx", s ? s + 1 : m[i].file, (long)(ip - m[i].a)); return; }
    for (int i = 0; i < n; i++) if (!m[i].pe && ip >= m[i].a && ip < m[i].b) { char *s = strrchr(m[i].file, '/'); if (m[i].file[0] == '/') snprintf(out, 200, "%s %lx", s + 1, (long)(ip - m[i].a + m[i].off)); else snprintf(out, 200, "%s -", m[i].file[0] ? m[i].file : "[anonymous]"); for (char *q = out; q < out + strlen(out) - 1; q++) if (*q == ' ' && strchr(q + 1, ' ')) *q = '_'; return; }
    strcpy(out, ip ? "? -" : "- -");
}
static struct { uint64_t a; char n[56]; } *K; static int nK;
static void kernel_names(void)
{
    FILE *f = fopen("/proc/kallsyms", "r"); char l[400], n[300], t; unsigned long a; while (f && fgets(l, sizeof l, f)) if (sscanf(l, "%lx %c %299s", &a, &t, n) == 3 && a && (t | 32) == 't') { if (!(nK & 4095)) K = realloc(K, (nK + 4096) * sizeof *K); K[nK].a = a; snprintf(K[nK++].n, 56, "%s", n); }
    if (f) fclose(f);
}
static const char *kname(uint64_t ip) { int lo = 0, hi = nK - 1; if (!nK) return "kernel"; while (lo < hi) { int m = (lo + hi + 1) / 2; if (K[m].a <= ip) lo = m; else hi = m - 1; } return K[lo].n; }
static int cmpk(const void *a, const void *b) { uint64_t x = *(uint64_t *)a, y = *(uint64_t *)b; return x < y ? -1 : x > y; }
struct line { char s[700]; long n; }; static struct line *Ls; static int nL, mL;
static int cmps(const void *a, const void *b) { return strcmp(*(char **)a, *(char **)b); }
static int cmpl(const void *a, const void *b) { long x = ((struct line *)a)->n, y = ((struct line *)b)->n; return x > y ? -1 : x < y; }
static void table(FILE *o, const char *tag, char **v, size_t n, int max)
{
    qsort(v, n, sizeof *v, cmps); nL = 0; for (size_t i = 0; i < n;) { size_t j = i; while (j < n && !strcmp(v[i], v[j])) j++; if (nL == mL) Ls = realloc(Ls, (mL = mL ? mL * 2 : 4096) * sizeof *Ls); snprintf(Ls[nL].s, sizeof Ls[nL].s, "%s", v[i]); Ls[nL++].n = j - i; i = j; }
    qsort(Ls, nL, sizeof *Ls, cmpl); for (int i = 0; i < nL && i < max; i++) fprintf(o, "%s %ld %s\n", tag, Ls[i].n, Ls[i].s);
}
int main(int c, char **v)
{
    if (c > 2 && !strcmp(v[1], "stats")) return stats(v + 2, c - 2);
    if (c < 4) return 2;
    double sec = atof(v[1]); N = v + 3; nN = c - 3; int cpus = sysconf(_SC_NPROCESSORS_CONF), n = 0, soft = 0; struct ring *r = calloc(cpus, sizeof *r); struct pollfd *pf = calloc(cpus, sizeof *pf);
    struct perf_event_attr a = {.size = sizeof a, .type = PERF_TYPE_HARDWARE, .config = PERF_COUNT_HW_CPU_CYCLES, .freq = 1, .sample_freq = 1000, .sample_type = PERF_SAMPLE_IP | PERF_SAMPLE_TID | PERF_SAMPLE_CALLCHAIN | PERF_SAMPLE_REGS_USER, .disabled = 1, .exclude_hv = 1, .watermark = 1, .wakeup_watermark = 1 << 18, .sample_max_stack = 40};
    a.type = PERF_TYPE_SOFTWARE; a.config = PERF_COUNT_SW_CPU_CLOCK; soft = 1; /* time, not cycles: the cores have different speeds */
    for (int i = 0; i < cpus; i++) { if (!i) for (int k = 0; k < 4; k++) a.sample_regs_user |= 1ull << regs[k];
        int fd = syscall(SYS_perf_event_open, &a, -1, i, -1, PERF_FLAG_FD_CLOEXEC); if (fd < 0) { if (!i) { printf("prof: the kernel refused: %s\n", strerror(errno)); return 1; } continue; }
        r[n].m = mmap(NULL, (size_t)(PAGES + 1) * sysconf(_SC_PAGESIZE), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0); if (r[n].m == MAP_FAILED) { printf("prof: no memory for the samples: %s\n", strerror(errno)); return 1; } r[n].fd = fd; pf[n].fd = fd; pf[n].events = POLLIN; n++; }
    for (int i = 0; i < n; i++) ioctl(r[i].fd, PERF_EVENT_IOC_ENABLE, 0);
    double t0 = now(), tf = t0; while (now() - t0 < sec * 1000) { poll(pf, n, 100); for (int i = 0; i < n; i++) drain(&r[i]); if (now() - tf > 300) { forget(); tf = now(); } }
    for (int i = 0; i < n; i++) { ioctl(r[i].fd, PERF_EVENT_IOC_DISABLE, 0); drain(&r[i]); }
    FILE *o = fopen(v[2], "a"); if (!o) return 1; kernel_names(); qsort(K, nK, sizeof *K, cmpk);
    fprintf(o, "PROFILE seconds %.1f cpus %d samples %ld idle %ld kept %zu clock %s kernel_names %d\n", sec, n, total, idle, nS, soft ? "time" : "cycles", nK);
    for (int k = 0; k < nO; k++) { char p[64], b[64] = "?"; FILE *f; snprintf(p, sizeof p, "/proc/%d/comm", others[k].pid); if ((f = fopen(p, "r"))) { if (fgets(b, sizeof b, f)) b[strcspn(b, "\n")] = 0; fclose(f); } if (others[k].n * 200 > total) fprintf(o, "OTHER %ld %s\n", others[k].n, b); }
    char **t = malloc((nS + 1) * sizeof *t), **m = malloc((nS + 1) * sizeof *m), **g = malloc((nS + 1) * sizeof *g);
    for (int k = 0; k < nP; k++) { if (!P[k].want) continue; struct map *mp; int nm = maps(P[k].pid, &mp); size_t q = 0; if (!nm) fprintf(o, "NOTE the program %s ended before its map was read\n", P[k].name);
        for (size_t i = 0; i < nS; i++) if (S[i].pid == P[k].pid) { char x[200], y[200], z[1100]; int th = S[i].tid == S[i].pid ? 0 : S[i].tid; char cm[40] = "main"; if (th) { static int lt; static char ln[40]; if (lt != th) { char p[64]; FILE *f; snprintf(p, sizeof p, "/proc/%d/task/%d/comm", S[i].pid, th); strcpy(ln, "ended"); if ((f = fopen(p, "r"))) { if (fgets(ln, 30, f)) ln[strcspn(ln, "\n")] = 0; fclose(f); } for (char *w = ln; *w; w++) if (*w == ' ') *w = '_'; lt = th; } snprintf(cm, sizeof cm, "%s:%d", ln, th); }
                place(mp, nm, S[i].kernel ? S[i].user : S[i].ip, x); place(mp, nm, S[i].caller, y); char y2[200] = "", ex[700] = ""; if (S[i].kernel) for (int w = 0; w < 4 && S[i].up[w]; w++) { char yy[200]; place(mp, nm, S[i].up[w], yy); size_t l = strlen(y2); snprintf(y2 + l, sizeof y2 - l, "%s%.60s", w ? " | " : "", yy); } if (strstr(x, "libarm64ecfex")) { char q1[200], q2[200], q3[200]; place(mp, nm, S[i].r[0], q1); place(mp, nm, S[i].r[2], q2); place(mp, nm, S[i].r[3], q3); snprintf(ex, sizeof ex, " || x9 %s ; x22 %s ; lr %s", q1, q2, q3); } snprintf(z, sizeof z, "%s %s", P[k].name, cm); t[q] = strdup(z);
                char mod[200]; snprintf(mod, sizeof mod, "%s", x); mod[strcspn(mod, " ")] = 0; snprintf(z, sizeof z, "%s %s %s", th ? "other" : "main", S[i].kernel ? "K" : "U", mod); m[q] = strdup(z);
                snprintf(z, sizeof z, "%s %s %s | %s%s%s%s", th ? "other" : "main", S[i].kernel ? kname(S[i].ip) : "U", x, y, y2[0] ? " | " : "", y2, ex); g[q++] = strdup(z); }
        if (q < 20) continue; fprintf(o, "PROGRAM %s samples %zu\n", P[k].name, q); table(o, "T", t, q, 14); table(o, "M", m, q, 60); table(o, "G", g, q, 1500); }
    fclose(o); printf("prof: %zu samples of Office in %.0f s\n", nS, sec); return 0;
}
