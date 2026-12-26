if(CONFIG_ZMK_LOWEST_BATTERY)
  zephyr_library()
  zephyr_library_sources(src/lowest_battery.c)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  # Send ZMK's calls to bt_bas_set_battery_level() through src/lowest_battery.c
  zephyr_ld_options(-Wl,--wrap=bt_bas_set_battery_level)
endif()
