cmake_minimum_required(VERSION 3.22.1)
project("frpc-bridge" CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(FRPC_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/${ANDROID_ABI}")
set(FRPC_SO      "${FRPC_LIB_DIR}/libfrpc.so")
set(FRPC_HEADER  "${FRPC_LIB_DIR}/libfrpc.h")

add_library(frpc-bridge SHARED frpc-bridge.cpp)
target_include_directories(frpc-bridge PRIVATE ${FRPC_LIB_DIR})

add_library(frpc SHARED IMPORTED)
set_target_properties(frpc PROPERTIES
    IMPORTED_LOCATION  "${FRPC_SO}"
    IMPORTED_NO_SONAME TRUE
)

find_library(log-lib log)
target_link_libraries(frpc-bridge PRIVATE frpc ${log-lib})

set_target_properties(frpc-bridge PROPERTIES
    OUTPUT_NAME "frpc-bridge"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/out/${ANDROID_ABI}"
)
target_link_options(frpc-bridge PRIVATE "-Wl,-z,max-page-size=16384")
