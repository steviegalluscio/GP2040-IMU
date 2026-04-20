GP2040-CE IMU addon intended for use in conjunction with the Gamepad USB Host addon to give motion controls to any gamepad.

WARNING: this is a work in progress

Note: DS4 will be source of truth for axis direction

# GP2040-IMU Goals:
- [x] Read from LSM6DS3 over SPI and store in GamepadAuxState
- [x] Output as SInput Controller
- [x] Output as DS4
- [x] Make scale factors for gyro and accel come from addon
- [x] Make addon configurable in webconfig (SPI pins should be set in Peripheral Mapping)
- [ ] Sensitivity, etc. should be under addon settings
- [ ] Support dual IMU (ramp between 250dps and 500dps like alpakka)
- [ ] Add accel calibration
- [ ] Add support for BMI160 within same addon

# Known Bugs
- [x] ~~North button gets stuck~~ Fixed by using Peripheral Manager to claim GP11 pin (MOSI) wont be an isue in final version

# Bonus:
- [ ] Add gyro passthrough support for DS4 with Gamepad USB Host addon (`controller_report.gamepad.sensorData.gyroscope.[x,y,z]` in `process_ds4(uint8_t const* report, uint16_t len)` of `src/addons/gamepad_usb_host_listener.cpp` and then `update_ds4` too)
- [ ] Add gyro passthrough support for DualSense with Gamepad USB Host addon (in `process_ds(uint8_t const* report, uint16_t len)` and `update_ds4`)
- [ ] Add touchpad passthrough support for DS4 with Gamepad USB Host addon (this will help for paddles)
- [ ] Add conduction touch for gyro on/off
- [ ] Make host addon poll every 1ms not 3ms
- [ ] Add i2c support

# LSM6DS3 Gyro PS4IMUConfig Values by Full-Scale Range

`PS4IMUConfig.gyroResNumer / gyroResDenom` = LSB per °/s (exact fraction).
Derived from LSM6DS3 datasheet angular rate sensitivity (G_So).

| FS range | Sensitivity (mdps/LSB) | LSB per °/s | gyroResNumer | gyroResDenom |
|----------|------------------------|-------------|--------------|--------------|
| ±125 °/s | 4.375 | 1600/7 ≈ 228.6 | 1600 | 7 |
| ±250 °/s | 8.75 | 800/7 ≈ 114.3 | 800 | 7 |
| ±500 °/s | 17.50 | 400/7 ≈ 57.1 | 400 | 7 |
| ±1000 °/s | 35 | 200/7 ≈ 28.6 | 200 | 7 |
| ±2000 °/s | 70 | 100/7 ≈ 14.3 | 100 | 7 |

All ranges share denominator 7 (LSM6DS3 base sensitivity = 35/8 mdps/LSB scaled per range).
Current firmware uses ±2000 °/s → `gyroResNumer=100, gyroResDenom=7`.