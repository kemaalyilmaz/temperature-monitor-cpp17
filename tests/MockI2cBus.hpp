
#ifndef TEMPERATURE_DRIVER_MOCK_I2C_BUS_HPP
#define TEMPERATURE_DRIVER_MOCK_I2C_BUS_HPP

#include "II2cBus.hpp"

class MockI2cBus final : public II2cBus
{
public:
    void setReadResponse(std::uint8_t msb, std::uint8_t lsb,
                         I2cStatus status);

private:
    std::uint8_t readMsb_{0U};
    std::uint8_t readLsb_{0U};
    I2cStatus readStatus_{I2cStatus::BusError};

    I2cStatus doWrite(std::uint8_t deviceAddress,
                      const std::uint8_t* data, std::size_t length) noexcept override;

    I2cStatus doWriteRead(std::uint8_t deviceAddress,
                          const std::uint8_t* writeData, std::size_t writeLength,
                          std::uint8_t* readData, std::size_t readLength) noexcept override;
};

#endif // TEMPERATURE_DRIVER_MOCK_I2C_BUS_HPP
