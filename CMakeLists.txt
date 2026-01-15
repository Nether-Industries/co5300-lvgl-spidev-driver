cmake_minimum_required(VERSION 3.13...3.27)

project(display_test)

set(APP_TARGET display_test)


## LVGL ##
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)   # Allow setting of CONFIG_ variables
set(CONFIG_LV_BUILD_EXAMPLES OFF)       # Disable examples
set(CONFIG_LV_BUILD_DEMOS OFF)          # Disable demos
set(CONFIG_LV_USE_THORVG_INTERNAL OFF)  # Disable ThorVG (Do we use this?)
set(LV_BUILD_CONF_PATH lv_conf.h)
add_subdirectory(lvgl)

add_executable(display_test
    "main.c"
    "co5300_spidev.c"
)

# pull in common dependencies
target_link_libraries(display_test
    lvgl
)

# Make this directory's headers visible
target_include_directories(${APP_TARGET}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)