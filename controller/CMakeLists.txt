# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(irrigation_controller)

zephyr_include_directories(include)

target_sources(app PRIVATE
  src/main.c
  src/igc_modbus.c
  src/shell/igc_shell.c
  src/shell/igc_shell_common.c
  src/igc_rtc.c
  src/soil_probe.c
  src/flowerbed.c
  src/valve.c
  src/watering_manager.c
)

#add_subdirectory(src/events)
