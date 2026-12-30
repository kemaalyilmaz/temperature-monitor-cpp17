
#include "MockI2cBus.hpp"

void MockI2cBus::setReadResponse(std::uint8_t msb,
                                 std::uint8_t lsb,
                                 I2cStatus status)
{
    readMsb_ = msb;
    readLsb_ = lsb;
    readStatus_ = status;
}

I2cStatus MockI2cBus::doWrite(std::uint8_t deviceAddress,
                              const std::uint8_t* data,
                              std::size_t length) noexcept
{
    static_cast<void>(deviceAddress);
    static_cast<void>(data);
    static_cast<void>(length);

    return I2cStatus::BusError;
}

I2cStatus MockI2cBus::doWriteRead(std::uint8_t deviceAddress,
                                  const std::uint8_t* writeData, std::size_t writeLength,
                                  std::uint8_t* readData, std::size_t readLength) noexcept
{
    static_cast<void>(deviceAddress);
    static_cast<void>(writeData);
    static_cast<void>(writeLength);

    I2cStatus status = readStatus_;

    if (status == I2cStatus::Ok)
    {
        if (readLength == 2U)
        {
            readData[0] = readMsb_;
            readData[1] = readLsb_;
        }
        else
        {
            status = I2cStatus::InvalidArgument;
        }
    }

    return status;
}
