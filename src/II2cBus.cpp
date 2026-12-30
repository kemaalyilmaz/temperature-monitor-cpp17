#include "II2cBus.hpp"

I2cStatus II2cBus::write(
    std::uint8_t deviceAddress,
    const std::uint8_t* data,
    std::size_t length) noexcept
{
    if ((data == nullptr) || (length == 0U))
    {
        return I2cStatus::InvalidArgument;
    }

    const I2cStatus status = doWrite(deviceAddress, data, length);

    return status;
}

I2cStatus II2cBus::writeRead(std::uint8_t deviceAddress,
                            const std::uint8_t* writeData, std::size_t writeLength,
                            std::uint8_t* readData, std::size_t readLength) noexcept
{
    if ((writeData == nullptr) || (writeLength == 0U) || (readData == nullptr) || (readLength == 0U))
    {
        return I2cStatus::InvalidArgument;
    }

    const I2cStatus status = doWriteRead(deviceAddress, writeData, writeLength, readData, readLength);

    return status;
}