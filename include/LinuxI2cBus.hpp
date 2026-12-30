
#ifndef TEMPERATURE_DRIVER_LINUX_I2C_BUS_HPP
#define TEMPERATURE_DRIVER_LINUX_I2C_BUS_HPP

#include <cstddef>
#include <cstdint>

#include "II2cBus.hpp"

class LinuxI2cBus final : public II2cBus
{
public:
    explicit LinuxI2cBus(const char* devicePath) noexcept;
    ~LinuxI2cBus() override;

    LinuxI2cBus(const LinuxI2cBus&) = delete;
    LinuxI2cBus& operator=(const LinuxI2cBus&) = delete;

    LinuxI2cBus(LinuxI2cBus&&) = delete;
    LinuxI2cBus& operator=(LinuxI2cBus&&) = delete;

    bool isOpen() const noexcept;
    int openError() const noexcept;

private:
    int fd_{-1};
    int openError_{0};

    I2cStatus doWrite(std::uint8_t deviceAddress,
                      const std::uint8_t* data, std::size_t length) noexcept override;

    I2cStatus doWriteRead(std::uint8_t deviceAddress,
                          const std::uint8_t* writeData, std::size_t writeLength,
                          std::uint8_t* readData, std::size_t readLength) noexcept override;
};

#endif // TEMPERATURE_DRIVER_LINUX_I2C_BUS_HPP
