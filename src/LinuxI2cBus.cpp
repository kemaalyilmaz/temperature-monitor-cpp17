
#include "LinuxI2cBus.hpp"

#include <array>
#include <cerrno>
#include <limits>

#include <fcntl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace
{
    constexpr std::uint8_t kMax7BitAddress = 0x7FU;

    constexpr std::size_t kWriteMessageCount = 1U;
    constexpr std::size_t kWriteReadMessageCount = 2U;

    I2cStatus mapLinuxError(int errorNumber) noexcept
    {
        if (errorNumber == ETIMEDOUT)
        {
            return I2cStatus::Timeout;
        }

        if (errorNumber == ENXIO)
        {
            return I2cStatus::Nack;
        }

        return I2cStatus::BusError;
    }
}

LinuxI2cBus::LinuxI2cBus(const char* devicePath) noexcept
{
    if (devicePath == nullptr)
    {
        openError_ = EINVAL;
        return;
    }

    fd_ = ::open(devicePath, O_RDWR | O_CLOEXEC);

    if (fd_ < 0)
    {
        openError_ = errno;
    }
}

LinuxI2cBus::~LinuxI2cBus()
{
    if (fd_ >= 0)
    {
        static_cast<void>(::close(fd_));
    }
}

bool LinuxI2cBus::isOpen() const noexcept
{
    return fd_ >= 0;
}

int LinuxI2cBus::openError() const noexcept
{
    return openError_;
}

I2cStatus LinuxI2cBus::doWrite(
    std::uint8_t deviceAddress,
    const std::uint8_t* data, std::size_t length) noexcept
{
    if (fd_ < 0)
    {
        return I2cStatus::BusError;
    }

    if ((deviceAddress > kMax7BitAddress) ||
        (length > std::numeric_limits<std::uint16_t>::max()))
    {
        return I2cStatus::InvalidArgument;
    }

    std::array<i2c_msg, kWriteMessageCount> messages{};

    messages[0].addr = deviceAddress;
    messages[0].flags = 0U;
    messages[0].len = static_cast<std::uint16_t>(length);
    messages[0].buf = const_cast<std::uint8_t*>(data);

    i2c_rdwr_ioctl_data transaction{};
    transaction.msgs = messages.data();
    transaction.nmsgs =
        static_cast<std::uint32_t>(messages.size());

    const int result = ::ioctl(fd_, I2C_RDWR, &transaction);

    if (result < 0)
    {
        return mapLinuxError(errno);
    }

    return (result == static_cast<int>(messages.size()))
        ? I2cStatus::Ok
        : I2cStatus::BusError;
}

I2cStatus LinuxI2cBus::doWriteRead(
    std::uint8_t deviceAddress,
    const std::uint8_t* writeData, std::size_t writeLength,
    std::uint8_t* readData, std::size_t readLength) noexcept
{
    if (fd_ < 0)
    {
        return I2cStatus::BusError;
    }

    if ((deviceAddress > kMax7BitAddress) ||
        (writeLength > std::numeric_limits<std::uint16_t>::max()) ||
        (readLength > std::numeric_limits<std::uint16_t>::max()))
    {
        return I2cStatus::InvalidArgument;
    }

    std::array<i2c_msg, kWriteReadMessageCount> messages{};

    // Write message
    messages[0].addr = deviceAddress;
    messages[0].flags = 0U;
    messages[0].len = static_cast<std::uint16_t>(writeLength);
    messages[0].buf = const_cast<std::uint8_t*>(writeData);

    // Read message
    messages[1].addr = deviceAddress;
    messages[1].flags = I2C_M_RD;
    messages[1].len = static_cast<std::uint16_t>(readLength);
    messages[1].buf = readData;

    i2c_rdwr_ioctl_data transaction{};
    transaction.msgs = messages.data();
    transaction.nmsgs =
        static_cast<std::uint32_t>(messages.size());

    const int result = ::ioctl(fd_, I2C_RDWR, &transaction);

    if (result < 0)
    {
        return mapLinuxError(errno);
    }

    return (result == static_cast<int>(messages.size()))
        ? I2cStatus::Ok
        : I2cStatus::BusError;
}
