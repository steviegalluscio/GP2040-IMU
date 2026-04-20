#include "imu.h"
#include "storagemanager.h"

    
    stmdev_ctx_t IMUInput::lsm6ds3_ctx;
    imu_spi_t IMUInput::dev = {
        .spi = SPI_IMU_BLOCK,
        .cs_pin = SPI_IMU_CS_PIN1,
        .baudrate = SPI_IMU_SPEED
    };

    uint8_t IMUInput::buf[12];
    int16_t IMUInput::gyro[3] = {0, 0, 0};
    int16_t IMUInput::accel[3] = {0, 0, 0};

    bool IMUInput::calibrate = false;
    int16_t IMUInput::calib_samples = 10000; // Need bigger int for bigger more 
    int16_t IMUInput::calib_prog = 0;
    int32_t IMUInput::sumx = 0;
    int32_t IMUInput::sumy = 0;
    int32_t IMUInput::sumz = 0;
    int16_t IMUInput::g_offsets[3] = {0, 0, 0};
    bool IMUInput::initialized = false;




bool IMUInput::available() {
    const IMUOptions& options = Storage::getInstance().getAddonOptions().imuOptions;
    return (options.enabled && PeripheralManager::getInstance().isSPIEnabled(options.spiBlock));
}

void IMUInput::setup() {
    const IMUOptions& options = Storage::getInstance().getAddonOptions().imuOptions;
    //PeripheralManager* spi = PeripheralManager::getInstance().getSPI(options.spiBlock);
    //dev.spi = PeripheralManager::getInstance().getSPI(options.spiBlock)->getController();

    //Gamepad * gamepad = Storage::getInstance().GetGamepad();
    //spi = PeripheralManager::getInstance().getSPI(LSM6DS3_SPI_BUS);
    //spi->setConfig(LSM6DS3_SPI_BUS, LSM6DS3_SPI_TX_PIN, LSM6DS3_SPI_RX_PIN, LSM6DS3_SPI_SCK_PIN, LSM6DS3_SPI_CS1_PIN);
    dev.spi = PeripheralManager::getInstance().getSPI(options.spiBlock)->getController();
    dev.cs_pin = options.csPin1;

    spi_init(dev.spi, dev.baudrate);
    spi_set_format(dev.spi, 8, SPI_CPOL_1, SPI_CPHA_1, SPI_MSB_FIRST); // Mode 3
    gpio_init(dev.cs_pin);
    gpio_set_dir(dev.cs_pin, GPIO_OUT);
    gpio_put(dev.cs_pin, 1);

    /*
    spi_init(dev.spi, dev.baudrate);
    spi_set_format(dev.spi, 8, SPI_CPOL_1, SPI_CPHA_1, SPI_MSB_FIRST); // Mode 3
    gpio_set_function(LSM6DS3_SPI_SCK_PIN,  GPIO_FUNC_SPI);
    gpio_set_function(LSM6DS3_SPI_TX_PIN, GPIO_FUNC_SPI);
    gpio_set_function(LSM6DS3_SPI_RX_PIN, GPIO_FUNC_SPI);
    gpio_init(dev.cs_pin);
    gpio_set_dir(dev.cs_pin, GPIO_OUT);
    gpio_put(dev.cs_pin, 1);
    */

    lsm6ds3_ctx.write_reg = platform_write;
    lsm6ds3_ctx.read_reg = platform_read;
    lsm6ds3_ctx.handle = &dev;

    lsm6ds3_gy_data_rate_set(&lsm6ds3_ctx, LSM6DS3_GY_ODR_416Hz); //LSM6DS3_GY_ODR_416Hz
    lsm6ds3_xl_data_rate_set(&lsm6ds3_ctx, LSM6DS3_XL_ODR_416Hz); //LSM6DS3_XL_ODR_416Hz
    lsm6ds3_block_data_update_set(&lsm6ds3_ctx, PROPERTY_ENABLE);

    lsm6ds3_gy_full_scale_set(&lsm6ds3_ctx, LSM6DS3_500dps);
    lsm6ds3_xl_full_scale_set(&lsm6ds3_ctx, LSM6DS3_4g);

    // Reorient Raw -> DS4
    lsm6ds3_gy_data_orient_set(&lsm6ds3_ctx, LSM6DS3_GY_ORIENT_XZY);
    lsm6ds3_gy_data_sign_set(&lsm6ds3_ctx, LSM6DS3_GY_SIGN_PNP);

    Gamepad * gamepad = Storage::getInstance().GetGamepad();
	gamepad->auxState.sensors.gyroscope.enabled = true;
    gamepad->auxState.sensors.accelerometer.enabled = true;

    //500 dps
    gamepad->auxState.sensors.gyroscope.range = 500;
    gamepad->auxState.sensors.gyroscope.resNumer = 400;
    gamepad->auxState.sensors.gyroscope.resDenom = 7;
    // 4g
    gamepad->auxState.sensors.accelerometer.range = 4;
    gamepad->auxState.sensors.accelerometer.resNumer = (1U << 15) / 4;
    gamepad->auxState.sensors.accelerometer.resDenom = 1;

    /*
    // 200dps
    gamepad->auxState.sensors.gyroscope.range = 2000;
    gamepad->auxState.sensors.gyroscope.resNumer = 100;
    gamepad->auxState.sensors.gyroscope.resDenom = 7;
    // 16g
    gamepad->auxState.sensors.accelerometer.range = 16;
    gamepad->auxState.sensors.accelerometer.resNumer = 2048;
    gamepad->auxState.sensors.accelerometer.resDenom = 1;
    */

    initialized = true;
}

void IMUInput::process() {
    if (!initialized) return;
    // Only need to check data ready if ODR < polling rate
    uint8_t ready = 0;
    lsm6ds3_gy_flag_data_ready_get(&lsm6ds3_ctx, &ready);
    if (ready) {
        if (imu_read(gyro, accel) != 0) {
            printf("IMU read failed");
        } else {
            // Calibration
            if(calibrate && calib_prog < calib_samples) {
                // collect sample
                sumx += gyro[0];
                sumy += gyro[1];
                sumz += gyro[2];
                calib_prog++;
            } else if (calib_prog == calib_samples) {
                // save calibration
                g_offsets[0] = div_round_closest(sumx, calib_samples);
                g_offsets[1] = div_round_closest(sumy, calib_samples);
                g_offsets[2] = div_round_closest(sumz, calib_samples);
                calib_prog++; // stop calibration
            }
        }

        // Process motion
        Gamepad* gamepad = Storage::getInstance().GetGamepad();
        gamepad->auxState.sensors.gyroscope.active = true;
        gamepad->auxState.sensors.accelerometer.active = true;
        
        gamepad->auxState.sensors.gyroscope.x = gyro[0];
        gamepad->auxState.sensors.gyroscope.y = gyro[1];
        gamepad->auxState.sensors.gyroscope.z = gyro[2];
        gamepad->auxState.sensors.accelerometer.x = accel[0];
        gamepad->auxState.sensors.accelerometer.y = accel[1];
        gamepad->auxState.sensors.accelerometer.z = accel[2];
    }

}

int32_t IMUInput::imu_read(int16_t *gy, int16_t *xl) {
    int32_t ret = imu_read_raw(gy, xl);
    gy[0] -= g_offsets[0];
    gy[1] -= g_offsets[1];
    gy[2] -= g_offsets[2];
    //TODO: accel shift too
    return ret;
}

int32_t IMUInput::imu_read_raw(int16_t *gy, int16_t *xl) {
    int32_t ret = lsm6ds3_read_reg(&lsm6ds3_ctx, LSM6DS3_OUTX_L_G, buf, 12);
    gy[0] = (int16_t)(buf[0] | ((uint16_t)buf[1] << 8));
    gy[1] = (int16_t)(buf[2] | ((uint16_t)buf[3] << 8));
    gy[2] = (int16_t)(buf[4] | ((uint16_t)buf[5] << 8));
    xl[0] = (int16_t)(buf[6] | ((uint16_t)buf[7] << 8));
    xl[1] = (int16_t)(buf[8] | ((uint16_t)buf[9] << 8));
    xl[2] = (int16_t)(buf[10] | ((uint16_t)buf[11] << 8));
    return ret;
}

int16_t IMUInput::div_round_closest(int64_t num, int32_t div) {
  return (num + (num > 0 ? div/2 : -div/2)) / div;
}

int32_t IMUInput::platform_read(void *handle, uint8_t reg, uint8_t *bufp,
                             uint16_t len)
{
    imu_spi_t *dev = (imu_spi_t *)handle;
    if(dev->spi != NULL){
        reg |= 0x80;
        gpio_put(dev->cs_pin, 0);
        sleep_us(1);
        spi_write_blocking(dev->spi, &reg, 1);
        spi_read_blocking(dev->spi, 0x00, bufp, len);
        sleep_us(1);
        gpio_put(dev->cs_pin, 1);
        return 0;
    }
    return 1;
}

int32_t IMUInput::platform_write(void *handle, uint8_t reg, const uint8_t *bufp,
                              uint16_t len)
{
    imu_spi_t *dev = (imu_spi_t *)handle;
    if(dev->spi != NULL){
        gpio_put(dev->cs_pin, 0);
        sleep_us(1);
        spi_write_blocking(dev->spi, &reg, 1);
        spi_write_blocking(dev->spi, bufp, len);
        sleep_us(1);
        gpio_put(dev->cs_pin, 1);
        return 0;
    }
    return 1;
}
