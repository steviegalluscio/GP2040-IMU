add_library(LSM6DS3
    lsm6ds3-pid/lsm6ds3_reg.c
)

target_include_directories(LSM6DS3 PUBLIC lsm6ds3-pid)
