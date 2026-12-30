
#include <cerrno>
#include <cstdint>
#include <iostream>

#include "LinuxI2cBus.hpp"

namespace
{
    bool testInvalidDevicePath()
    {
        LinuxI2cBus bus(nullptr);

        const bool passed =
            !bus.isOpen() &&
            (bus.openError() == EINVAL);

        std::cout << "Invalid device path: "
                  << (passed ? "PASS" : "FAIL") << '\n';

        return passed;
    }

    bool testNonI2cDevice()
    {
        LinuxI2cBus bus("/dev/null");

        if (!bus.isOpen())
        {
            std::cout << "Non-I2C device: FAIL (open)\n";
            return false;
        }

        constexpr std::uint8_t kDeviceAddress = 0x48U;

        const std::uint8_t registerAddress = 0x00U;
        std::uint8_t readData[2] = {0U, 0U};

        const I2cStatus status = bus.writeRead(
            kDeviceAddress, &registerAddress, 1U,
            readData, sizeof(readData));

        const bool passed = (status == I2cStatus::BusError);

        std::cout << "Non-I2C device: "
                  << (passed ? "PASS" : "FAIL") << '\n';

        return passed;
    }
}

int main()
{
    const bool invalidPathPassed = testInvalidDevicePath();
    const bool nonI2cPassed = testNonI2cDevice();

    return (invalidPathPassed && nonI2cPassed) ? 0 : 1;
}
