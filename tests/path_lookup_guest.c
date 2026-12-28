// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <fcntl.h>
#include <orbis/_types/errors.h>
#include <orbis/libkernel.h>
#include <stdint.h>
#include <sys/stat.h>

static int missing(int result) {
    return (uint32_t)result == ORBIS_KERNEL_ERROR_ENOENT ||
           (uint32_t)result == ORBIS_KERNEL_ERROR_ENOTDIR;
}

int main(void) {
    const char* bad_paths[] = {"/app0/eboot.bin/child", "/app0/EBOOT.BIN/child",
                               "/app0/eboot.bin/child/grandchild"};
    OrbisKernelStat st = {0};
    if (sceKernelStat("/app0/eboot.bin", &st) || !S_ISREG(st.st_mode)) {
        return 1;
    }
    for (int pass = 0; pass < 2; ++pass) {
        for (size_t i = 0; i < sizeof(bad_paths) / sizeof(*bad_paths); ++i) {
            if (!missing(sceKernelStat(bad_paths[i], &st))) {
                return 2;
            }
            int fd = sceKernelOpen(bad_paths[i], O_RDONLY, 0);
            if (!missing(fd)) {
                if (fd >= 0) {
                    sceKernelClose(fd);
                }
                return 3;
            }
        }
        if (sceKernelStat("/app0/Eboot.bin", &st) || !S_ISREG(st.st_mode) || !st.st_size) {
            return 4;
        }
    }
    sceKernelDebugOutText(0, "PATH-PROBE PASS\n");
    return 0;
}
