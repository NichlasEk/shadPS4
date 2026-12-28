// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>
#include "core/file_sys/devices/base_device.h"

namespace Core::Devices {

class NullDevice final : public BaseDevice {
public:
    static constexpr char Path[] = "/dev/null";
    static std::shared_ptr<BaseDevice> Create(u32, const char*, s32 flags, u16);
    static void GetStat(Libraries::Kernel::OrbisKernelStat& stat);

    explicit NullDevice(s32 flags);

    s64 read(void*, u64) override;
    s64 readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 count) override;
    s64 preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 count, s64) override;
    s64 write(const void*, u64 bytes) override;
    s64 writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 count) override;
    s64 pwrite(const void* buf, u64 bytes, s64) override;
    s64 pwritev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 count, s64) override;
    s64 lseek(s64, int) override;
    s32 fstat(Libraries::Kernel::OrbisKernelStat* stat) override;

private:
    const bool readable;
    const bool writable;
};

} // namespace Core::Devices
