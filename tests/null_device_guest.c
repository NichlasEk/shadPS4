// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <fcntl.h>
#include <orbis/_types/errors.h>
#include <orbis/libkernel.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

extern int check_path(const char*) __asm__("sceKernelCheckReachability");
extern size_t write_vector(int, const OrbisKernelIovec*, int) __asm__("sceKernelWritev");

static int failures;
static FILE* report;

static void check(const char* label, uint32_t got, uint32_t expected) {
    char text[128];
    snprintf(text, sizeof(text), "NULL-PROBE %s %s got=%08x expected=%08x\n",
             got == expected ? "PASS" : "FAIL", label, got, expected);
    sceKernelDebugOutText(0, text);
    if (report) {
        fputs(text, report);
        fflush(report);
    }
    failures += got != expected;
}

int main(void) {
    const char* path = "/dev/null";
    report = fopen("/data/null-device-probe.log", "w");
    check("reachable", check_path(path), 0);
    check("different-path", check_path("/dev/null-extra"), ORBIS_KERNEL_ERROR_ENOENT);
    check("not-a-prefix", sceKernelOpen("/dev/null-extra", O_RDONLY, 0), ORBIS_KERNEL_ERROR_ENOENT);
    check("directory", sceKernelOpen(path, O_DIRECTORY, 0), ORBIS_KERNEL_ERROR_ENOTDIR);
    check("exclusive", sceKernelOpen(path, O_CREAT | O_EXCL | O_WRONLY, 0600),
          ORBIS_KERNEL_ERROR_EEXIST);
    int reader = sceKernelOpen(path, O_RDONLY, 0);
    int writer = sceKernelOpen(path, O_WRONLY, 0);
    int both = sceKernelOpen(path, O_RDWR, 0);
    check("open", reader >= 0 && writer >= 0 && both >= 0, 1);
    check("independent", reader != writer && reader != both && writer != both, 1);
    char bytes[] = "abc";
    OrbisKernelIovec vec[] = {{bytes, 1}, {bytes + 1, 2}};
    check("read", sceKernelRead(reader, bytes, 3), 0);
    check("readv", sceKernelReadv(reader, vec, 2), 0);
    check("pread", sceKernelPread(reader, bytes, 3, 5), 0);
    check("preadv", sceKernelPreadv(reader, vec, 2, 5), 0);
    check("unchanged", bytes[0] == 'a' && bytes[1] == 'b' && bytes[2] == 'c', 1);
    check("write", sceKernelWrite(writer, bytes, 3), 3);
    check("writev", write_vector(writer, vec, 2), 3);
    check("pwrite", sceKernelPwrite(writer, bytes, 3, 5), 3);
    check("pwritev", sceKernelPwritev(writer, vec, 2, 5), 3);
    check("read-only", sceKernelWrite(reader, bytes, 3), ORBIS_KERNEL_ERROR_EBADF);
    check("write-only", sceKernelRead(writer, bytes, 3), ORBIS_KERNEL_ERROR_EBADF);
    check("close-reader", sceKernelClose(reader), 0);
    check("close-writer", sceKernelClose(writer), 0);
    check("discard", sceKernelWrite(both, bytes, 3), 3);
    check("seek", sceKernelLseek(both, 0, SEEK_CUR), 0);
    check("eof", sceKernelRead(both, bytes, 3), 0);
    OrbisKernelStat a = {0}, b = {0};
    check("stat", sceKernelStat(path, &a), 0);
    check("fstat", sceKernelFstat(both, &b), 0);
    check("character", !!S_ISCHR(a.st_mode), 1);
    check("file-mode", a.st_mode == b.st_mode && (b.st_mode & 0777) == 0666, 1);
    check("empty", a.st_size == 0 && b.st_size == 0, 1);
    check("close", sceKernelClose(both), 0);
#ifdef TEST_POSIX_ACCESS
    check("access", access(path, F_OK), 0);
    check("permissions", access(path, R_OK | W_OK), 0);
    check("execute", access(path, X_OK), (uint32_t)-1);
    check("invalid", access(path, 8), (uint32_t)-1);
#endif
    check("summary", failures, 0);
    if (report) {
        fclose(report);
    }
    return failures ? 1 : 0;
}
