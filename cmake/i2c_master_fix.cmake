# The pinned ESP-IDF lacks the fix of https://github.com/espressif/esp-idf/issues/19204:
# probing the empty module slot can leave a finished event behind, the next read of the
# module takes it for its own, returns before any data has arrived, and the interrupt then
# writes through a stale pointer. The board panics.
#
# This compiles a corrected copy of the driver's i2c_master.c, made in the build folder with
# the changes of https://github.com/espressif/esp-idf/pull/19205. ESP-IDF itself stays as it
# is. Remove this file and its include once the pinned ESP-IDF contains the fix.
function(use_corrected_i2c_master)
    idf_component_get_property(directory esp_driver_i2c COMPONENT_DIR)
    idf_component_get_property(library esp_driver_i2c COMPONENT_LIB)
    set(original "${directory}/i2c_master.c")
    set(corrected "${CMAKE_BINARY_DIR}/corrected/i2c_master.c")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original}")

    file(READ "${original}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    set(enable "    i2c_ll_enable_intr_mask(hal->dev, I2C_LL_MASTER_EVENT_INTR);\n")
    set(clear "    i2c_ll_clear_intr_mask(hal->dev, I2C_LL_INTR_MASK);\n")
    # The lines before `enable` in s_i2c_transaction_start() and in i2c_master_probe().
    set(before_transaction "    i2c_ll_rxfifo_rst(hal->dev);\n")
    set(before_probe "    i2c_ll_master_set_fractional_divider(hal->dev, 0, 0);\n")
    foreach(place transaction probe)
        string(FIND "${text}" "${before_${place}}${enable}" first)
        string(FIND "${text}" "${before_${place}}${enable}" last REVERSE)
        if(first EQUAL -1 OR NOT first EQUAL last)
            message(FATAL_ERROR "${original} has changed: see whether it still needs ${CMAKE_CURRENT_FUNCTION_LIST_FILE}")
        endif()
    endforeach()
    string(REPLACE "${before_transaction}${enable}"
        "${before_transaction}    i2c_master->contains_read = false;\n${clear}${enable}" text "${text}")
    string(REPLACE "${before_probe}${enable}"
        "${before_probe}    bus_handle->contains_read = false;\n${clear}${enable}" text "${text}")
    file(CONFIGURE OUTPUT "${corrected}" CONTENT "${text}" @ONLY)

    get_target_property(sources ${library} SOURCES)
    set(others ${sources})
    list(FILTER others EXCLUDE REGEX "(^|/)i2c_master\\.c$")
    list(LENGTH sources all)
    list(LENGTH others rest)
    math(EXPR replaced "${all} - ${rest}")
    if(NOT replaced EQUAL 1)
        message(FATAL_ERROR "i2c_master.c not found among the sources of ${library}: ${sources}")
    endif()
    set_target_properties(${library} PROPERTIES SOURCES "${others};${corrected}")
    target_include_directories(${library} PRIVATE "${directory}")  # its i2c_private.h
    message(STATUS "Using a corrected i2c_master.c (esp-idf issue 19204)")
endfunction()
