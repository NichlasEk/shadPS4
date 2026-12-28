// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <limits>
#include "core/file_sys/devices/null_device.h"
#include "core/libraries/kernel/file_system.h"

namespace Core::Devices {

using Libraries::Kernel::OrbisKernelIovec;
using Libraries::Kernel::OrbisKernelStat;

static s64 VectorSize(const OrbisKernelIovec* iov, s32 count) {
    constexpr s32 MaxIov = 1024;
    if (count < 0 || count > MaxIov) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    if (count && !iov) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    u64 total = 0;
    for (s32 i = 0; i < count; ++i) {
        if (iov[i].iov_len > std::numeric_limits<s64>::max() - total) {
            return ORBIS_KERNEL_ERROR_EINVAL;
        }
        total += iov[i].iov_len;
    }
    return static_cast<s64>(total);
}

std::shared_ptr<BaseDevice> NullDevice::Create(u32, const char*, s32 flags, u16) {
    return std::make_shared<NullDevice>(flags);
}

NullDevice::NullDevice(s32 flags)
    : readable((flags & 3) != Libraries::Kernel::ORBIS_KERNEL_O_WRONLY),
      writable((flags & 3) != Libraries::Kernel::ORBIS_KERNEL_O_RDONLY) {}

s64 NullDevice::read(void*, u64) {
    return readable ? 0 : ORBIS_KERNEL_ERROR_EBADF;
}

s64 NullDevice::readv(const OrbisKernelIovec* iov, s32 count) {
    if (!readable) {
        return ORBIS_KERNEL_ERROR_EBADF;
    }
    const auto size = VectorSize(iov, count);
    return size < 0 ? size : 0;
}

s64 NullDevice::preadv(const OrbisKernelIovec* iov, s32 count, s64) {
    return readv(iov, count);
}

s64 NullDevice::write(const void*, u64 bytes) {
    if (!writable) {
        return ORBIS_KERNEL_ERROR_EBADF;
    }
    return bytes <= std::numeric_limits<s64>::max() ? static_cast<s64>(bytes)
                                                    : ORBIS_KERNEL_ERROR_EINVAL;
}

s64 NullDevice::writev(const OrbisKernelIovec* iov, s32 count) {
    return writable ? VectorSize(iov, count) : ORBIS_KERNEL_ERROR_EBADF;
}

s64 NullDevice::pwrite(const void* buf, u64 bytes, s64) {
    return write(buf, bytes);
}

s64 NullDevice::pwritev(const OrbisKernelIovec* iov, s32 count, s64) {
    return writev(iov, count);
}

s64 NullDevice::lseek(s64, int) {
    return 0;
}

void NullDevice::GetStat(OrbisKernelStat& stat) {
    constexpr u16 CharacterDevice = 0020000;
    stat = {};
    stat.st_mode = CharacterDevice | 0666;
    stat.st_nlink = 1;
    stat.st_blksize = 512;
}

s32 NullDevice::fstat(OrbisKernelStat* stat) {
    GetStat(*stat);
    return ORBIS_OK;
}

} // namespace Core::Devices
