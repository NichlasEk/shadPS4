// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <orbis/_types/errors.h>
#include <orbis/libkernel.h>
#include <stdint.h>
#include <time.h>

extern int kernel_time(uint32_t, OrbisKernelTimespec*) __asm__("sceKernelClockGettime");
extern int kernel_resolution(uint32_t, OrbisKernelTimespec*) __asm__("sceKernelClockGetres");

enum { ProcessProfile = 2, Monotonic = 4, ThreadCpu = 14 };

static int64_t nanoseconds(const OrbisKernelTimespec* ts) {
    return ts->tv_sec * INT64_C(1000000000) + ts->tv_nsec;
}

static int valid(const OrbisKernelTimespec* ts) {
    return ts->tv_sec >= 0 && ts->tv_nsec >= 0 && ts->tv_nsec < 1000000000;
}

int main(void) {
    OrbisKernelTimespec p0, p1, t0, t1;
    volatile uint32_t work = 1;
    int passed = 0;
    for (int trial = 0; trial < 3; ++trial) {
        if (kernel_time(ProcessProfile, &p0) || kernel_time(ThreadCpu, &t0)) {
            return 1;
        }
        for (int step = 0; step < 10000; ++step) {
            for (int i = 0; i < 8192; ++i) {
                work = work * 3u + 1u;
            }
            if (kernel_time(ThreadCpu, &t1)) {
                return 2;
            }
            if (nanoseconds(&t1) - nanoseconds(&t0) >= 50000000) {
                break;
            }
        }
        if (kernel_time(ProcessProfile, &p1) || !valid(&p0) || !valid(&p1) || !valid(&t0) ||
            !valid(&t1)) {
            return 3;
        }
        int64_t thread = nanoseconds(&t1) - nanoseconds(&t0);
        int64_t process = nanoseconds(&p1) - nanoseconds(&p0);
        if (thread >= 50000000 && process + 2000 >= thread) {
            sceKernelDebugOutText(0, "CLOCK-PROBE TOTAL_OK\n");
            ++passed;
        } else {
            sceKernelDebugOutText(0, "CLOCK-PROBE TOTAL_FAIL\n");
        }
    }
    const uint32_t clocks[] = {Monotonic, ProcessProfile, ThreadCpu};
    OrbisKernelTimespec resolution;
    for (size_t i = 0; i < sizeof(clocks) / sizeof(*clocks); ++i) {
        if (kernel_resolution(clocks[i], &resolution) || !valid(&resolution) ||
            nanoseconds(&resolution) <= 0) {
            return 4;
        }
    }
    if ((uint32_t)kernel_resolution(UINT32_MAX, &resolution) != ORBIS_KERNEL_ERROR_EINVAL) {
        return 5;
    }
    if (passed != 3) {
        return 6;
    }
    sceKernelDebugOutText(0, "CLOCK-PROBE PASS\n");
    return 0;
}
