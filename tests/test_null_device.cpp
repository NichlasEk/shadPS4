// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>
#include <limits>
#include <gtest/gtest.h>
#include "core/file_sys/devices/null_device.h"
#include "core/libraries/kernel/file_system.h"

namespace {

using Core::Devices::NullDevice;
using namespace Libraries::Kernel;

TEST(NullDeviceTest, ReadsAlwaysReturnEof) {
    auto device = NullDevice::Create(3, NullDevice::Path, ORBIS_KERNEL_O_RDONLY, 0);
    std::array<char, 3> buffer{'a', 'b', 'c'};
    const auto original = buffer;
    OrbisKernelIovec iov{buffer.data(), buffer.size()};
    EXPECT_EQ(device->read(buffer.data(), buffer.size()), 0);
    EXPECT_EQ(device->readv(&iov, 1), 0);
    EXPECT_EQ(device->preadv(&iov, 1, 21), 0);
    EXPECT_EQ(device->read(buffer.data(), buffer.size()), 0);
    EXPECT_EQ(original, buffer);
}

TEST(NullDeviceTest, WritesConsumeEveryByteWithoutStoringIt) {
    NullDevice device(ORBIS_KERNEL_O_RDWR | ORBIS_KERNEL_O_NONBLOCK);
    char first[] = "abc";
    char second[] = "de";
    OrbisKernelIovec iov[]{{first, 3}, {nullptr, 0}, {second, 2}};
    EXPECT_EQ(device.write(first, 3), 3);
    EXPECT_EQ(device.writev(iov, 3), 5);
    EXPECT_EQ(device.pwrite(second, 2, 31), 2);
    EXPECT_EQ(device.pwritev(iov, 3, 31), 5);
    EXPECT_EQ(device.lseek(0, 1), 0);
    EXPECT_EQ(device.read(first, 3), 0);
    EXPECT_EQ(device.write(nullptr, 0), 0);
    EXPECT_EQ(device.writev(nullptr, 0), 0);
}

TEST(NullDeviceTest, EachOpenKeepsItsOwnAccessMode) {
    auto reader = NullDevice::Create(4, NullDevice::Path, ORBIS_KERNEL_O_RDONLY, 0);
    auto writer = NullDevice::Create(5, NullDevice::Path, ORBIS_KERNEL_O_WRONLY, 0);
    char c = 'a';
    OrbisKernelIovec iov{&c, 1};
    EXPECT_EQ(reader->write(&c, 1), ORBIS_KERNEL_ERROR_EBADF);
    EXPECT_EQ(reader->writev(&iov, 1), ORBIS_KERNEL_ERROR_EBADF);
    EXPECT_EQ(reader->pwritev(&iov, 1, 0), ORBIS_KERNEL_ERROR_EBADF);
    EXPECT_EQ(writer->read(&c, 1), ORBIS_KERNEL_ERROR_EBADF);
    EXPECT_EQ(writer->readv(&iov, 1), ORBIS_KERNEL_ERROR_EBADF);
    EXPECT_EQ(writer->preadv(&iov, 1, 0), ORBIS_KERNEL_ERROR_EBADF);
    EXPECT_EQ(reader->read(&c, 1), 0);
    EXPECT_EQ(writer->write(&c, 1), 1);
}

TEST(NullDeviceTest, RejectsInvalidVectorsAndUnrepresentableTotals) {
    NullDevice device(ORBIS_KERNEL_O_RDWR);
    constexpr u64 max_size = std::numeric_limits<s64>::max();
    OrbisKernelIovec iov[]{{nullptr, max_size}, {nullptr, 1}};
    EXPECT_EQ(device.write(nullptr, max_size + 1), ORBIS_KERNEL_ERROR_EINVAL);
    EXPECT_EQ(device.writev(iov, 2), ORBIS_KERNEL_ERROR_EINVAL);
    EXPECT_EQ(device.readv(iov, 2), ORBIS_KERNEL_ERROR_EINVAL);
    EXPECT_EQ(device.writev(iov, -1), ORBIS_KERNEL_ERROR_EINVAL);
    EXPECT_EQ(device.writev(iov, 1025), ORBIS_KERNEL_ERROR_EINVAL);
    EXPECT_EQ(device.writev(nullptr, 1), ORBIS_KERNEL_ERROR_EFAULT);
    EXPECT_EQ(device.readv(nullptr, 1), ORBIS_KERNEL_ERROR_EFAULT);
}

TEST(NullDeviceTest, StatAndFstatDescribeAnEmptyCharacterDevice) {
    NullDevice device(ORBIS_KERNEL_O_RDWR);
    OrbisKernelStat path{};
    OrbisKernelStat handle{};
    handle.st_size = 100;
    NullDevice::GetStat(path);
    ASSERT_EQ(device.fstat(&handle), ORBIS_OK);
    EXPECT_EQ(handle.st_mode, path.st_mode);
    EXPECT_EQ(handle.st_mode & 0170000, 0020000);
    EXPECT_EQ(handle.st_mode & 0777, 0666);
    EXPECT_EQ(handle.st_size, 0);
    EXPECT_EQ(handle.st_nlink, 1);
}

} // namespace
