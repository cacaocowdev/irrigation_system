# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

list(APPEND ZEPHYR_EXTRA_MODULES
 ${CMAKE_CURRENT_SOURCE_DIR}/drivers/igc-power-board
 ${CMAKE_CURRENT_SOURCE_DIR}/drivers/igc-power-output
 ${CMAKE_CURRENT_SOURCE_DIR}/drivers/st-m24xxx
 ${CMAKE_CURRENT_SOURCE_DIR}/drivers/eeprom-disk
)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(irrigation_controller)

zephyr_include_directories(include)

target_sources(app PRIVATE
  src/shell/igc_shell_battery_board.c
  src/shell/igc_shell_common.c
  src/shell/igc_shell_flowerbed.c
  src/shell/igc_shell_pump.c
  src/shell/igc_shell_soil_probe.c
  src/shell/igc_shell_valve.c
  src/shell/igc_shell_water_sensor.c
  src/shell/igc_shell.c
  src/common.c
  src/flowerbed.c
  src/igc_modbus.c
  src/igc_rtc.c
  src/main.c
  src/pump.c
  src/rtc_timer.c
  src/soil_probe.c
  src/valve.c
  src/water_level_sensor.c
  src/watering_manager.c
)

#add_subdirectory(src/events)