/*
 * monitor.c - QNX 8.0 Real-Time System Monitor
 *
 * Polls CPU load, memory usage, and process table at a configurable
 * interval and prints a live dashboard to stdout.
 *
 * Build: see /build/Makefile
 * Target: QNX 8.0 (aarch64le / x86_64)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/neutrino.h>
#include <sys/syspage.h>
#include <sys/procfs.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <errno.h>

#define MAX_PROCS       64
#define POLL_INTERVAL_S  1
#define DASHBOARD_ROWS  20

/* ── Types ─────────────────────────────────────────────────────────── */

typedef struct {
    pid_t   pid;
    char    name[64];
    uint64_t cpu_time;   /* nanoseconds */
    size_t  vmem;        /* bytes */
} proc_info_t;

typedef struct {
    uint64_t idle;
    uint64_t total;
} cpu_snap_t;

/* ── Helpers ────────────────────────────────────────────────────────── */

static void clear_screen(void) {
    printf("\033[2J\033[H");
    fflush(stdout);
}

static void print_bar(const char *label, double pct, int width) {
    int filled = (int)(pct / 100.0 * width);
    printf("%-8s [", label);
    for (int i = 0; i < width; i++)
        putchar(i < filled ? '#' : '-');
    printf("] %5.1f%%\n", pct);
}

/* ── CPU load ───────────────────────────────────────────────────────── */

/*
 * QNX exposes per-CPU idle counters via SYSPAGE_ENTRY(qtime).
 * We take two snapshots and compute delta idle / delta total.
 */
static cpu_snap_t cpu_snapshot(void) {
    cpu_snap_t s = {0};
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    s.total = (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;

    /* Read idle time from /proc/vm/stats if available, else estimate */
    FILE *f = fopen("/proc/vm/stats", "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            if (strncmp(line, "cpu_idle", 8) == 0) {
                sscanf(line + 9, "%llu", (unsigned long long *)&s.idle);
                break;
            }
        }
        fclose(f);
    }
    return s;
}

static double cpu_load_pct(cpu_snap_t *a, cpu_snap_t *b) {
    uint64_t dt = b->total - a->total;
    if (dt == 0) return 0.0;
    uint64_t di = b->idle - a->idle;
    if (di > dt) di = dt;
    return 100.0 * (1.0 - (double)di / (double)dt);
}

/* ── Memory ─────────────────────────────────────────────────────────── */

static void get_mem(size_t *used_kb, size_t *total_kb) {
    *used_kb = 0;
    *total_kb = 0;
    FILE *f = fopen("/proc/vm/stats", "r");
    if (!f) return;
    char line[256];
    size_t free_kb = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "total_mem", 9) == 0)
            sscanf(line + 10, "%zu", total_kb);
        else if (strncmp(line, "free_mem", 8) == 0)
            sscanf(line + 9, "%zu", &free_kb);
    }
    fclose(f);
    *total_kb /= 1024;
    free_kb   /= 1024;
    *used_kb   = (*total_kb > free_kb) ? *total_kb - free_kb : 0;
}

/* ── Process table ──────────────────────────────────────────────────── */

static int collect_procs(proc_info_t *procs, int max) {
    DIR *d = opendir("/proc");
    if (!d) return 0;
    int n = 0;
    struct dirent *ent;
    while ((ent = readdir(d)) && n < max) {
        pid_t pid = (pid_t)atoi(ent->d_name);
        if (pid <= 0) continue;

        char path[64];
        snprintf(path, sizeof(path), "/proc/%d/as", pid);
        int fd = open(path, O_RDONLY);
        if (fd < 0) continue;

        procfs_info info;
        if (devctl(fd, DCMD_PROC_INFO, &info, sizeof(info), NULL) == EOK) {
            procs[n].pid      = pid;
            procs[n].cpu_time = info.sutime + info.utime;
            procs[n].vmem     = info.vmem;
            strncpy(procs[n].name, info.path[0] ? info.path : "?",
                    sizeof(procs[n].name) - 1);
            /* basename only */
            char *base = strrchr(procs[n].name, '/');
            if (base) memmove(procs[n].name, base + 1,
                              strlen(base + 1) + 1);
            n++;
        }
        close(fd);
    }
    closedir(d);
    return n;
}

/* ── Dashboard ──────────────────────────────────────────────────────── */

static void render(double cpu_pct, size_t used_kb, size_t total_kb,
                   proc_info_t *procs, int nprocs) {
    clear_screen();

    time_t now = time(NULL);
    char tbuf[32];
    strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", localtime(&now));

    printf("╔══════════════════════════════════════════════╗\n");
    printf("║   QNX 8.0 Real-Time System Monitor           ║\n");
    printf("║   %s                         ║\n", tbuf);
    printf("╚══════════════════════════════════════════════╝\n\n");

    print_bar("CPU", cpu_pct, 30);

    double mem_pct = (total_kb > 0)
                   ? 100.0 * (double)used_kb / (double)total_kb : 0.0;
    char mem_label[32];
    snprintf(mem_label, sizeof(mem_label), "MEM");
    print_bar(mem_label, mem_pct, 30);
    printf("         %zu KB used / %zu KB total\n\n", used_kb, total_kb);

    printf("%-6s  %-24s  %12s  %10s\n",
           "PID", "NAME", "CPU-ns", "VMEM");
    printf("──────  ────────────────────────  ────────────  ──────────\n");
    int rows = nprocs < DASHBOARD_ROWS ? nprocs : DASHBOARD_ROWS;
    for (int i = 0; i < rows; i++) {
        printf("%-6d  %-24s  %12llu  %8zu K\n",
               procs[i].pid,
               procs[i].name,
               (unsigned long long)procs[i].cpu_time,
               procs[i].vmem / 1024);
    }
    fflush(stdout);
}

/* ── main ───────────────────────────────────────────────────────────── */

int main(int argc, char *argv[]) {
    int interval = POLL_INTERVAL_S;
    if (argc > 1) interval = atoi(argv[1]);
    if (interval < 1) interval = 1;

    printf("QNX Real-Time Monitor starting (interval=%ds)...\n", interval);
    sleep(1);

    proc_info_t procs[MAX_PROCS];
    cpu_snap_t  snap_a = cpu_snapshot();

    for (;;) {
        sleep(interval);

        cpu_snap_t snap_b = cpu_snapshot();
        double cpu_pct    = cpu_load_pct(&snap_a, &snap_b);
        snap_a = snap_b;

        size_t used_kb = 0, total_kb = 0;
        get_mem(&used_kb, &total_kb);

        int n = collect_procs(procs, MAX_PROCS);
        render(cpu_pct, used_kb, total_kb, procs, n);
    }
    return 0;
}
