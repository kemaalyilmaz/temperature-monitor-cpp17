#ifndef TEMPERATURE_DRIVER_I2C_BUS_HPP
#define TEMPERATURE_DRIVER_I2C_BUS_HPP

#include <cstddef>
#include <cstdint>

enum class I2cStatus : std::uint8_t
{
    Ok = 0U,
    Nack = 1U,
    Timeout = 2U,
    BusError = 3U,
    InvalidArgument = 4U
};

class II2cBus
{
public:
    virtual ~II2cBus() = default;

    /**
     * @brief Writes data to an I2C device.
     *
     * @param[in] deviceAddress I2C device address.
     * @param[in] data Pointer to the transmit buffer.
     * @param[in] length Number of bytes to transmit.
     *
     * @return Status of the I2C transaction.
     *
     * @retval I2cStatus::Ok
     *         Transaction completed successfully.
     * @retval I2cStatus::InvalidArgument
     *         Data pointer is null or length is zero.
     *
     * @note If data is non-null, the caller must provide
     *       at least length readable bytes.
     *
     * @note Invalid arguments must not trigger
     *       an I2C transaction.
     */
    I2cStatus write(std::uint8_t deviceAddress, 
                            const std::uint8_t* data, std::size_t length) noexcept;


    /**
     * @brief Writes data and reads the response from an I2C device.
     *
     * @param[in] deviceAddress I2C device address.
     * @param[in] writeData Pointer to the transmit buffer.
     * @param[in] writeLength Number of bytes to transmit.
     * @param[out] readData Pointer to the receive buffer.
     * @param[in] readLength Number of bytes to receive.
     *
     * @retval I2cStatus::Ok
     *         All requested bytes transferred successfully.
     * @retval I2cStatus::InvalidArgument
     *         A buffer pointer is null or a length is zero.
     *
     * @note The caller must provide at least writeLength
     *       readable bytes and readLength writable bytes.
     *
     * @note Invalid arguments must not trigger an I2C transaction.
     *
     * @note On failure, the contents of readData are unspecified
     *       and must not be used by the caller.
     */
    I2cStatus writeRead(std::uint8_t deviceAddress,
                                const std::uint8_t* writeData, std::size_t writeLength,
                                std::uint8_t* readData, std::size_t readLength) noexcept;

protected:
    virtual I2cStatus doWrite(std::uint8_t deviceAddress,
                            const std::uint8_t* data, std::size_t length) noexcept = 0;

    virtual I2cStatus doWriteRead(std::uint8_t deviceAddress,
                             const std::uint8_t* writeData, std::size_t writeLength,
                             std::uint8_t* readData, std::size_t readLength) noexcept = 0;
};

#endif //TEMPERATURE_DRIVER_I2C_BUS_HPP