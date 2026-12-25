/* fexstat SECONDS|0 : reads the counters that FEX publishes in /dev/shm (time spent translating x64 code). 0 = until killed by SIGTERM */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <dirent.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
struct head { uint8_t ver, type; uint16_t size; char fex[48]; uint32_t head, bytes, pad; };
struct st { uint32_t next, tid; uint64_t jit, sig, bus, smc, flt, miss, rl, wl, count, hit, dmiss, look, pad; };
struct sum { int pid, threads; char name[40]; uint64_t jit, count, hit, dmiss, look, sig, smc; } all[256]; int n;
static volatile int stop; static void on(int s) { stop = 1; }
static void scan(void)
{
    DIR *d = opendir("/dev/shm"); struct dirent *e;
    while (d && (e = readdir(d))) { int pid, i; char p[300]; static char b[1 << 20]; FILE *f; size_t r; struct head *h = (void *)b; struct sum s = {0};
        if (sscanf(e->d_name, "fex-%d-stats", &pid) != 1) continue;
        snprintf(p, sizeof p, "/dev/shm/%s", e->d_name); if (!(f = fopen(p, "r"))) continue; r = fread(b, 1, sizeof b, f); fclose(f);
        if (r < sizeof *h || !h->size) continue;
        for (uint32_t o = h->head, k = 0; o && o + h->size <= r && k < 5000; k++) { struct st *t = (void *)(b + o); s.threads++; s.jit += t->jit; s.count += t->count; s.hit += t->hit; s.dmiss += t->dmiss; s.look += t->look; s.sig += t->sig; s.smc += t->smc; o = t->next; }
        s.pid = pid; snprintf(p, sizeof p, "/proc/%d/comm", pid); if ((f = fopen(p, "r"))) { if (fscanf(f, "%39[^\n]", s.name)) {} fclose(f); }
        for (i = 0; i < n; i++) if (all[i].pid == pid) break;
        if (i == n) { if (n == 256) continue; n++; all[i] = s; } else { if (!s.name[0]) strcpy(s.name, all[i].name); if (s.jit >= all[i].jit || s.count + s.hit >= all[i].count + all[i].hit) all[i] = s; } }
    if (d) closedir(d);
}
int main(int c, char **v)
{
    double lim = c > 1 ? atof(v[1]) : 1e-9; uint64_t f; struct timespec z = {0, 20000000};
    signal(SIGTERM, on);
#ifdef __aarch64__
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(f));
#else
    f = 1000000000;
#endif
    double k = 1000.0 / f; time_t t0 = time(NULL);
    do { scan(); if (lim < 1e-6 && lim > 0) break; nanosleep(&z, NULL); } while (!stop && (lim == 0 || time(NULL) - t0 < lim));
    for (int i = 0; i < n; i++) if (all[i].count + all[i].hit) printf("    %-16s threads=%d compile_block_ms=%.0f lookup_ms=%.0f translated=%lu saved_hit=%lu saved_miss=%lu\n", all[i].name, all[i].threads, all[i].jit * k, all[i].look * k, (long)all[i].count, (long)all[i].hit, (long)all[i].dmiss);
    return 0;
}
