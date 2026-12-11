include(${ZEPHYR_BASE}/boards/common/openocd.board.cmake)

# Zephyr 4.4.1's SCB context code uses SHPR. CMSIS 5's Cortex-M3 header names
# the same register array SHP. Scope the alias to that kernel source file.
if(KERNEL_VERSION_STRING VERSION_EQUAL "4.4.1" AND CONFIG_ZEPHYR_CMSIS_MODULE
   AND NOT CONFIG_ZEPHYR_CMSIS_6_MODULE)
  cmake_language(DEFER CALL set_property
    SOURCE "${ZEPHYR_BASE}/arch/arm/core/cortex_m/scb.c"
    TARGET_DIRECTORY arch__arm__core__cortex_m
    APPEND PROPERTY COMPILE_DEFINITIONS SHPR=SHP)
endif()
