#ifndef IMU_H_
#define IMU_H_

#include "gpaddon.h"

#include "GamepadEnums.h"
#include "peripheralmanager.h"

#include "lsm6ds3_reg.h"
#include "hardware/spi.h"

//#define LSM6DS3_SPI_BUS spi1
//#define LSM6DS3_SPI_SCK_PIN 10
//#define LSM6DS3_SPI_TX_PIN 11
//#define LSM6DS3_SPI_RX_PIN 12
//#define LSM6DS3_SPI_CS1_PIN 13
#define LSM6DS3_SPI_CS2_PIN 8

// IMU Module Name
#define LSM6DS3Name "LSM6DS3"

#ifndef IMU_ENABLED
#define IMU_ENABLED 0
#endif

#ifndef SPI_IMU_SPEED
#define SPI_IMU_SPEED 10*1000*1000
#endif

#ifndef SPI_IMU_BLOCK1
#define SPI_IMU_BLOCK1 spi0
#endif

#ifndef SPI_IMU_BLOCK2
#define SPI_IMU_BLOCK2 spi0
#endif

#ifndef SPI_IMU_CS_PIN1
#define SPI_IMU_CS_PIN1 -1
#endif

#ifndef SPI_IMU_CS_PIN2
#define SPI_IMU_CS_PIN2 -1
#endif

// SPI device context
typedef struct {
    spi_inst_t *spi;  // SPI instance
    int8_t cs_pin;
    uint32_t baudrate;
} imu_spi_t;


class IMUInput : public GPAddon {
public:
    virtual bool available();
    virtual void setup();
    virtual void preprocess() {}
    virtual void process();
    virtual void postprocess(bool sent) {}
    virtual void reinit() {}
    virtual std::string name() { return LSM6DS3Name; }

    int32_t imu_read_raw(int16_t *gyro, int16_t *accel);
    int32_t imu_read(int16_t *gyro, int16_t *accel);
private:
    static stmdev_ctx_t lsm6ds3_ctx;
    static int32_t platform_read(void *handle, uint8_t reg, uint8_t *bufp, uint16_t len);                         
    static int32_t platform_write(void *handle, uint8_t reg, const uint8_t *bufp, uint16_t len);
    static int16_t div_round_closest(int64_t num, int32_t div);
    static imu_spi_t dev;
    static uint8_t buf[12];
    static int16_t gyro[3];
    static int16_t accel[3];
    static bool initialized;

    // Calibration state
    static bool calibrate;
    static int16_t calib_samples;
    static int16_t calib_prog;
    static int32_t sumx;
    static int32_t sumy;
    static int32_t sumz;
    static int16_t g_offsets[3];
};

#endif  // IMU_H_
