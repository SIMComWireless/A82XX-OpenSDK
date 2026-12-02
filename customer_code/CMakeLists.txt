# Customer_Application - the customer's own source code.
#
# This directory is copied verbatim into <SDK_DIR>\AL\APP\customer_code\ by
# build.bat, and AL\APP\CMakeLists.txt then pulls it in with
# add_subdirectory(customer_code). It is built as a static library and linked
# into customer_app.elf together with the SDK libraries.
#
# Everything below the PACKAGE_* block is the standard module pattern; see
# README.md section 7.2 of the SDK documentation.

set(PACKAGE_NAME CUSTOMER-APP)

# Warnings are errors, as for the SDK's own modules.
set(PACKAGE_PRIVATE_C_FLAGS "-Werror")

set(PACKAGE_D_FLAGS)
set(PACKAGE_INC_PATHS)
set(PACKAGE_SRC_FILES)

# Upstream Anjay Lite lives in src/libs/anjay/lib. The platform port lives
# beside it in src/libs/anjay/port.
set(ANJ_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/src/libs/anjay/lib)
set(ANJ_PORT ${CMAKE_CURRENT_SOURCE_DIR}/src/libs/anjay/port)
set(ANJ_APP ${CMAKE_CURRENT_SOURCE_DIR}/src/anjay_demo)
# customer_code sits in AL/APP, next to demo/.
get_filename_component(DEMO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../demo" ABSOLUTE)
get_filename_component(DEMO_V2_DIR "${DEMO_DIR}/V2" ABSOLUTE)

list(APPEND PACKAGE_INC_PATHS
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
    ${ANJ_ROOT}/include_public
    ${DEMO_DIR}                              # userspaceConfig.h
    ${DEMO_V2_DIR}                           # simcom_demo_init.h
    ${SIMCOM_PUBLIC_DIR}/AL/sAPI
    ${SIMCOM_PUBLIC_DIR}/AL/cmd_ui_protocol
    ${SIMCOM_PUBLIC_DIR}/SAL/inc
    ${SIMCOM_PUBLIC_DIR}/SAL/src
    ${SIMCOM_PUBLIC_DIR}/SAL/${CHIP_VENDOR}
    ${SIMCOM_PUBLIC_DIR}/MAL/inc
    ${SIMCOM_PUBLIC_DIR}/MAL/${CHIP_VENDOR}
    ${SIMCOM_PUBLIC_DIR}/HAL/inc
    ${SIMCOM_PUBLIC_DIR}/HAL/${CHIP_VENDOR}
    ${SIMCOM_PUBLIC_DIR}/PL
    ${SIMCOM_PUBLIC_DIR}/Pub
)

# src\ only. The Anjay tree is not under src\ as loose sources; it is built
# as ANJAY-LITE below. aux_source_directory does not recurse.
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/src PACKAGE_SRC_FILES)

sc_build_and_link_module(${PACKAGE_NAME} "${PACKAGE_SRC_FILES}" "${PACKAGE_INC_PATHS}" "${PACKAGE_D_FLAGS}" "${PACKAGE_PRIVATE_C_FLAGS}" "" "" "")

# Anjay Lite itself, plus the platform layer in src/libs/anjay/port.
# POSIX and Mbed TLS sources stay out: anj_config.h turns those features off
# and the port supplies anj_time_*, anj_rng_generate and anj_udp_*.
# This library is not built with -Werror. Upstream sources warn under -Wall,
# and the customer library's -Werror must not apply to them.
# Anjay's own CMakeLists.txt is the upstream example/test wrapper. This SDK
# build does not run it; the sources are listed here instead.
file(GLOB_RECURSE ANJ_SOURCES "${ANJ_ROOT}/src/anj/*.c")
list(FILTER ANJ_SOURCES EXCLUDE REGEX "[/\\\\]compat[/\\\\]posix[/\\\\]")
list(FILTER ANJ_SOURCES EXCLUDE REGEX "[/\\\\]compat[/\\\\]anj_mbedtls_")
list(APPEND ANJ_SOURCES
    ${ANJ_PORT}/anj_time.c
    ${ANJ_PORT}/anj_rng.c
    ${ANJ_PORT}/anj_log.c
    ${ANJ_PORT}/anj_udp.c
    ${ANJ_APP}/anjay_demo.c
    ${ANJ_APP}/objects/apn_connection_profile.c
    ${ANJ_APP}/objects/bearer_selection.c
    ${ANJ_APP}/objects/connectivity_monitor_object.c
    ${ANJ_APP}/objects/device_object.c
    ${ANJ_APP}/objects/firmware_update.c
)
list(LENGTH ANJ_SOURCES ANJ_SOURCE_COUNT)
message(STATUS "Anjay Lite sources: ${ANJ_SOURCE_COUNT}")

set(ANJ_INC_PATHS
    ${ANJ_ROOT}/include_public
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
    ${ANJ_APP}/objects
    ${SIMCOM_PUBLIC_DIR}/AL/sAPI             # simcom_network.h
    ${SIMCOM_PUBLIC_DIR}/HAL/inc             # hal_sc_app_updater.h
    ${DEMO_DIR}                              # userspaceConfig.h
    ${DEMO_V2_DIR}                           # simcom_demo_init.h
    ${SIMCOM_PUBLIC_DIR}/AL/cmd_ui_protocol  # demo_protocol_parser.h
    ${SIMCOM_PUBLIC_DIR}/SAL/inc
    ${SIMCOM_PUBLIC_DIR}/SAL/${CHIP_VENDOR}
)
sc_build_and_link_module(ANJAY-LITE "${ANJ_SOURCES}" "${ANJ_INC_PATHS}" "" "" "" "" "")
