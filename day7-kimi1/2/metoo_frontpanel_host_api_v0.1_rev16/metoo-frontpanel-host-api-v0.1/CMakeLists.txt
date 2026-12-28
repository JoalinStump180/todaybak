cmake_minimum_required(VERSION 3.16)
project(metoo_frontpanel_host_api LANGUAGES C CXX)

add_library(metoo_host_api INTERFACE)
target_include_directories(metoo_host_api INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/protocol/include
    ${CMAKE_CURRENT_SOURCE_DIR}/host/cpp/include
)

add_library(metoo_protocol STATIC
    protocol/src/metoo_protocol.c
)
add_library(metoo::protocol ALIAS metoo_protocol)
target_link_libraries(metoo_protocol PUBLIC metoo_host_api)
set_target_properties(metoo_protocol PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

add_library(metoo_frontpanel_host STATIC
    host/cpp/src/error.cpp
    host/cpp/src/front_panel.cpp
    host/cpp/src/protocol_codec.cpp
)
add_library(metoo::frontpanel ALIAS metoo_frontpanel_host)
target_link_libraries(metoo_frontpanel_host PUBLIC metoo_host_api metoo_protocol)
target_compile_features(metoo_frontpanel_host PUBLIC cxx_std_17)

add_library(metoo_mock_transport STATIC
    host/cpp/src/mock_transport.cpp
)
add_library(metoo::mock_transport ALIAS metoo_mock_transport)
target_link_libraries(metoo_mock_transport PUBLIC metoo_host_api)
target_compile_features(metoo_mock_transport PUBLIC cxx_std_17)

add_library(metoo_wire_transport STATIC
    host/cpp/src/wire_transport.cpp
)
add_library(metoo::wire_transport ALIAS metoo_wire_transport)
target_link_libraries(metoo_wire_transport PUBLIC metoo_frontpanel_host)
target_compile_features(metoo_wire_transport PUBLIC cxx_std_17)

add_library(metoo_emulated_usb_io STATIC
    host/cpp/src/emulated_usb_io.cpp
)
add_library(metoo::emulated_usb_io ALIAS metoo_emulated_usb_io)
target_link_libraries(metoo_emulated_usb_io PUBLIC
    metoo_wire_transport
    metoo_mock_transport
)
target_compile_features(metoo_emulated_usb_io PUBLIC cxx_std_17)

# Build the production adapter when the real libusb-1.0 development files are
# available. The test target below always builds the same source against its
# API-compatible fake, so hardware-independent tests do not require libusb.
find_path(METOO_LIBUSB_INCLUDE_DIR NAMES libusb-1.0/libusb.h)
find_library(METOO_LIBUSB_LIBRARY NAMES usb-1.0 libusb-1.0)
if(METOO_LIBUSB_INCLUDE_DIR AND METOO_LIBUSB_LIBRARY)
    add_library(metoo_libusb_io STATIC
        host/cpp/src/libusb_io.cpp
    )
    add_library(metoo::libusb_io ALIAS metoo_libusb_io)
    # libusb 1.0.27 uses zero-length arrays in C++ declarations. Keep those
    # third-party warnings separate from the project's strict pedantic checks.
    target_include_directories(metoo_libusb_io SYSTEM PRIVATE
        ${METOO_LIBUSB_INCLUDE_DIR}
    )
    target_link_libraries(metoo_libusb_io PUBLIC metoo_host_api)
    target_link_libraries(metoo_libusb_io PRIVATE ${METOO_LIBUSB_LIBRARY})
    target_compile_features(metoo_libusb_io PUBLIC cxx_std_17)
else()
    message(STATUS "libusb-1.0 not found; production LibUsbIo target is disabled")
endif()

add_library(metoo_fx3_ep0 STATIC
    firmware/fx3/src/metoo_fx3_ep0.c
)
add_library(metoo::fx3_ep0 ALIAS metoo_fx3_ep0)
target_include_directories(metoo_fx3_ep0 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/firmware/fx3/include
)
target_link_libraries(metoo_fx3_ep0 PUBLIC metoo_protocol metoo_fx3_async)
set_target_properties(metoo_fx3_ep0 PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

add_library(metoo_fx3_async STATIC
    firmware/fx3/src/metoo_fx3_async.c
)
add_library(metoo::fx3_async ALIAS metoo_fx3_async)
target_include_directories(metoo_fx3_async PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/firmware/fx3/include
)
target_link_libraries(metoo_fx3_async PUBLIC metoo_protocol)
set_target_properties(metoo_fx3_async PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

add_library(metoo_fx3_mock_core STATIC
    firmware/fx3/src/metoo_fx3_mock_core.c
)
add_library(metoo::fx3_mock_core ALIAS metoo_fx3_mock_core)
target_link_libraries(metoo_fx3_mock_core PUBLIC metoo_fx3_ep0)
set_target_properties(metoo_fx3_mock_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

# Optional production Cypress application target. Host tests below compile the
# same sources against their SDK-compatible fake when no SDK is installed.
set(METOO_CYPRESS_FX3_INCLUDE_DIR "" CACHE PATH
    "Cypress FX3 SDK firmware include directory")
if(METOO_CYPRESS_FX3_INCLUDE_DIR)
    add_library(metoo_fx3_dma_transport STATIC
        firmware/fx3/src/metoo_fx3_dma_transport.c
    )
    add_library(metoo::fx3_dma_transport ALIAS metoo_fx3_dma_transport)
    target_include_directories(metoo_fx3_dma_transport SYSTEM PUBLIC
        ${METOO_CYPRESS_FX3_INCLUDE_DIR}
    )
    target_compile_definitions(metoo_fx3_dma_transport PUBLIC
        __CYU3P_TX__=1
        CYU3P_FX3=1
    )
    target_link_libraries(metoo_fx3_dma_transport PUBLIC metoo_fx3_async)
    set_target_properties(metoo_fx3_dma_transport PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )

    add_library(metoo_fx3_app STATIC
        firmware/fx3/src/metoo_fx3_app.c
        firmware/fx3/src/metoo_fx3_descriptors.c
    )
    add_library(metoo::fx3_app ALIAS metoo_fx3_app)
    target_include_directories(metoo_fx3_app SYSTEM PUBLIC
        ${METOO_CYPRESS_FX3_INCLUDE_DIR}
    )
    target_compile_definitions(metoo_fx3_app PUBLIC
        __CYU3P_TX__=1
        CYU3P_FX3=1
    )
    target_link_libraries(metoo_fx3_app PUBLIC
        metoo_fx3_ep0
        metoo_fx3_async
        metoo_fx3_dma_transport
    )
    set_target_properties(metoo_fx3_app PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(metoo_protocol_smoke
        protocol/tests/protocol_smoke.c
    )
    set_target_properties(metoo_protocol_smoke PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    target_link_libraries(metoo_protocol_smoke PRIVATE metoo_protocol)
    add_test(NAME protocol_smoke COMMAND metoo_protocol_smoke)

    add_executable(metoo_c_codec_tests
        protocol/tests/protocol_codec_tests.c
    )
    set_target_properties(metoo_c_codec_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    target_link_libraries(metoo_c_codec_tests PRIVATE metoo_protocol)
    add_test(NAME c_protocol_codec COMMAND metoo_c_codec_tests)

    add_executable(metoo_host_header_smoke
        host/cpp/tests/header_smoke.cpp
    )
    target_link_libraries(metoo_host_header_smoke PRIVATE metoo_frontpanel_host)
    add_test(NAME host_header_smoke COMMAND metoo_host_header_smoke)

    add_executable(metoo_cpp_codec_tests
        host/cpp/tests/protocol_codec_tests.cpp
    )
    target_link_libraries(metoo_cpp_codec_tests PRIVATE metoo_frontpanel_host)
    add_test(NAME cpp_protocol_codec COMMAND metoo_cpp_codec_tests)

    add_executable(metoo_frontpanel_tests
        host/cpp/tests/front_panel_tests.cpp
    )
    target_link_libraries(metoo_frontpanel_tests PRIVATE
        metoo_frontpanel_host
        metoo_mock_transport
    )
    add_test(NAME frontpanel_behavior COMMAND metoo_frontpanel_tests)

    add_executable(metoo_wire_transport_tests
        host/cpp/tests/wire_transport_tests.cpp
    )
    target_link_libraries(metoo_wire_transport_tests PRIVATE
        metoo_frontpanel_host
        metoo_wire_transport
        metoo_emulated_usb_io
    )
    add_test(NAME wire_transport_behavior COMMAND metoo_wire_transport_tests)

    add_executable(metoo_libusb_io_tests
        host/cpp/tests/libusb_io_tests.cpp
        host/cpp/src/libusb_io.cpp
        host/cpp/tests/fake_libusb/fake_libusb.cpp
    )
    target_include_directories(metoo_libusb_io_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/host/cpp/tests/fake_libusb
    )
    target_link_libraries(metoo_libusb_io_tests PRIVATE
        metoo_frontpanel_host
        metoo_wire_transport
        metoo_emulated_usb_io
    )
    add_test(NAME libusb_io_behavior COMMAND metoo_libusb_io_tests)

    add_executable(metoo_fx3_ep0_tests
        firmware/fx3/tests/fx3_ep0_tests.c
    )
    set_target_properties(metoo_fx3_ep0_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    target_link_libraries(metoo_fx3_ep0_tests PRIVATE metoo_fx3_mock_core)
    add_test(NAME fx3_ep0_behavior COMMAND metoo_fx3_ep0_tests)

    add_executable(metoo_fx3_async_ep0_tests
        firmware/fx3/tests/fx3_async_ep0_tests.c
    )
    set_target_properties(metoo_fx3_async_ep0_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    target_link_libraries(metoo_fx3_async_ep0_tests PRIVATE metoo_fx3_mock_core)
    add_test(NAME fx3_async_ep0_behavior COMMAND metoo_fx3_async_ep0_tests)

    add_executable(metoo_fx3_async_tests
        firmware/fx3/tests/fx3_async_tests.c
    )
    set_target_properties(metoo_fx3_async_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    target_link_libraries(metoo_fx3_async_tests PRIVATE metoo_fx3_async)
    add_test(NAME fx3_async_executor_behavior COMMAND metoo_fx3_async_tests)

    add_executable(metoo_fx3_dma_transport_tests
        firmware/fx3/tests/fx3_dma_transport_tests.c
        firmware/fx3/tests/fake_cypress/fake_cypress_dma.c
        firmware/fx3/src/metoo_fx3_dma_transport.c
    )
    target_include_directories(metoo_fx3_dma_transport_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/firmware/fx3/tests/fake_cypress
    )
    target_link_libraries(metoo_fx3_dma_transport_tests PRIVATE metoo_fx3_async)
    set_target_properties(metoo_fx3_dma_transport_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    add_test(NAME fx3_dma_transport_behavior COMMAND metoo_fx3_dma_transport_tests)

    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME fx3_gpif_project_structure
            COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/firmware/fx3/gpif/tests/test_gpif_project.py
        )
    else()
        message(STATUS "Python 3 not found; GPIF project structural tests are disabled")
    endif()

    set_source_files_properties(firmware/fx3/src/metoo_fx3_main.c PROPERTIES
        COMPILE_DEFINITIONS main=MetooFx3FirmwareMain
    )
    add_executable(metoo_fx3_app_tests
        firmware/fx3/tests/fx3_app_tests.c
        firmware/fx3/tests/fake_cypress/fake_cypress.c
        firmware/fx3/tests/fake_cypress/fake_cypress_dma.c
        firmware/fx3/src/metoo_fx3_app.c
        firmware/fx3/src/metoo_fx3_descriptors.c
        firmware/fx3/src/metoo_fx3_dma_transport.c
        firmware/fx3/src/metoo_fx3_main.c
    )
    target_include_directories(metoo_fx3_app_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/firmware/fx3/tests/fake_cypress
    )
    target_compile_definitions(metoo_fx3_app_tests PRIVATE
        __CYU3P_TX__=1
        CYU3P_FX3=1
    )
    target_link_libraries(metoo_fx3_app_tests PRIVATE metoo_fx3_mock_core)
    set_target_properties(metoo_fx3_app_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    add_test(NAME fx3_app_behavior COMMAND metoo_fx3_app_tests)

    add_executable(metoo_fx3_async_app_tests
        firmware/fx3/tests/fx3_async_app_tests.c
        firmware/fx3/tests/fake_cypress/fake_cypress.c
        firmware/fx3/tests/fake_cypress/fake_cypress_dma.c
        firmware/fx3/src/metoo_fx3_app.c
        firmware/fx3/src/metoo_fx3_descriptors.c
        firmware/fx3/src/metoo_fx3_dma_transport.c
    )
    target_include_directories(metoo_fx3_async_app_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/firmware/fx3/tests/fake_cypress
    )
    target_compile_definitions(metoo_fx3_async_app_tests PRIVATE
        __CYU3P_TX__=1
        CYU3P_FX3=1
    )
    target_link_libraries(metoo_fx3_async_app_tests PRIVATE metoo_fx3_mock_core)
    set_target_properties(metoo_fx3_async_app_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    add_test(NAME fx3_async_app_behavior COMMAND metoo_fx3_async_app_tests)

    add_executable(metoo_fx3_production_app_tests
        firmware/fx3/tests/fx3_production_app_tests.c
        firmware/fx3/tests/fake_cypress/fake_cypress.c
        firmware/fx3/tests/fake_cypress/fake_cypress_dma.c
        firmware/fx3/src/metoo_fx3_app.c
        firmware/fx3/src/metoo_fx3_descriptors.c
        firmware/fx3/src/metoo_fx3_dma_transport.c
    )
    target_include_directories(metoo_fx3_production_app_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/firmware/fx3/tests/fake_cypress
    )
    target_compile_definitions(metoo_fx3_production_app_tests PRIVATE
        __CYU3P_TX__=1
        CYU3P_FX3=1
    )
    target_link_libraries(metoo_fx3_production_app_tests PRIVATE metoo_fx3_mock_core)
    set_target_properties(metoo_fx3_production_app_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    add_test(NAME fx3_production_app_behavior COMMAND metoo_fx3_production_app_tests)

    add_executable(metoo_okcore_co_sim_vectors
        host/cpp/tests/okcore_co_sim_vectors.cpp
    )
    target_link_libraries(metoo_okcore_co_sim_vectors PRIVATE
        metoo_frontpanel_host
        metoo_mock_transport
    )

    # Optional C++/RTL co-simulation. Normal installations only need iverilog
    # and vvp on PATH. IVL_BASE supports an extracted, non-system installation.
    find_program(METOO_IVERILOG_EXECUTABLE NAMES iverilog)
    find_program(METOO_VVP_EXECUTABLE NAMES vvp)
    set(METOO_IVERILOG_BASE "" CACHE PATH
        "Optional Icarus Verilog library directory (the ivl directory)")
    if(METOO_IVERILOG_EXECUTABLE AND METOO_VVP_EXECUTABLE)
        add_test(NAME okcore_cpp_rtl_co_sim
            COMMAND ${CMAKE_COMMAND}
                -DGENERATOR=$<TARGET_FILE:metoo_okcore_co_sim_vectors>
                -DIVERILOG=${METOO_IVERILOG_EXECUTABLE}
                -DVVP=${METOO_VVP_EXECUTABLE}
                -DIVL_BASE=${METOO_IVERILOG_BASE}
                -DRTL_DIR=${CMAKE_CURRENT_SOURCE_DIR}/fpga/stage71/rtl
                -DTESTBENCH=${CMAKE_CURRENT_SOURCE_DIR}/fpga/stage71/tests/okcore_co_sim_tb.v
                -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/okcore_co_sim
                -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunOkcoreCoSim.cmake
        )
        add_test(NAME fx3_transport_rtl_integration
            COMMAND ${CMAKE_COMMAND}
                -DIVERILOG=${METOO_IVERILOG_EXECUTABLE}
                -DVVP=${METOO_VVP_EXECUTABLE}
                -DIVL_BASE=${METOO_IVERILOG_BASE}
                -DRTL_DIR=${CMAKE_CURRENT_SOURCE_DIR}/fpga/stage71/rtl
                -DADAPTER_RTL=${CMAKE_CURRENT_SOURCE_DIR}/fpga/transport/rtl/metooFx3Transport.v
                -DTESTBENCH=${CMAKE_CURRENT_SOURCE_DIR}/fpga/transport/tests/metoo_fx3_transport_tb.v
                -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/fx3_transport_rtl
                -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunFx3TransportSim.cmake
        )
    else()
        message(STATUS "Icarus Verilog not found; both RTL simulations are disabled")
    endif()
endif()
