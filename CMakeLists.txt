cmake_minimum_required(VERSION 3.16)

project(LoomRPC LANGUAGES CXX)

option(LOOM_ENABLE_MUDUO "Build the Muduo server skeleton" OFF)
option(LOOM_ENABLE_ZOOKEEPER "Build the ZooKeeper client wrapper" OFF)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 源码含中文注释，统一按 UTF-8 解释，避免 MSVC 在中文代码页下误解析。
if(MSVC)
    add_compile_options(/utf-8)
endif()

if(WIN32 AND NOT MSVC)
    message(FATAL_ERROR "The local Protobuf package requires MSVC. Configure a fresh build directory with Visual Studio 17 2022, x64.")
endif()

if(WIN32)
    # Windows 使用项目外固定的 MSVC Debug 依赖。
    set(LOOM_PROTOBUF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/protoc")
    set(LOOM_PROTOC "${LOOM_PROTOBUF_ROOT}/bin/protoc.exe")
    set(LOOM_PROTOBUF_INCLUDE_DIR "${LOOM_PROTOBUF_ROOT}/include")
    set(LOOM_PROTOBUF_LIBRARY "${LOOM_PROTOBUF_ROOT}/bin/libprotobufd.lib")
    set(LOOM_PROTOBUF_DLL "${LOOM_PROTOBUF_ROOT}/bin/libprotobufd.dll")

    set(LOOM_GLOG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/glog/install")
    set(LOOM_GLOG_CONFIG_DIR "${LOOM_GLOG_ROOT}/lib/cmake/glog")
    set(LOOM_GLOG_DLL "${LOOM_GLOG_ROOT}/bin/glogd.dll")

    if(NOT EXISTS "${LOOM_PROTOC}" OR
       NOT EXISTS "${LOOM_PROTOBUF_INCLUDE_DIR}/google/protobuf/port_def.inc" OR
       NOT EXISTS "${LOOM_PROTOBUF_LIBRARY}" OR
       NOT EXISTS "${LOOM_PROTOBUF_DLL}")
        message(FATAL_ERROR "Windows Protobuf 3.21.9 package is incomplete")
    endif()

    if(NOT EXISTS "${LOOM_GLOG_ROOT}/include/glog/logging.h" OR
       NOT EXISTS "${LOOM_GLOG_ROOT}/lib/glogd.lib" OR
       NOT EXISTS "${LOOM_GLOG_DLL}")
        message(FATAL_ERROR "Windows glog Debug package is incomplete")
    endif()

    find_package(glog CONFIG REQUIRED PATHS "${LOOM_GLOG_CONFIG_DIR}" NO_DEFAULT_PATH)

    add_library(loom_protobuf UNKNOWN IMPORTED)
    set_target_properties(loom_protobuf PROPERTIES
        IMPORTED_LOCATION "${LOOM_PROTOBUF_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${LOOM_PROTOBUF_INCLUDE_DIR}"
        INTERFACE_COMPILE_DEFINITIONS "PROTOBUF_USE_DLLS"
    )
else()
    # Linux/WSL 使用发行版提供的开发包。
    find_package(Protobuf REQUIRED)
    find_package(glog REQUIRED)
    set(LOOM_PROTOC "${Protobuf_PROTOC_EXECUTABLE}")
    set(LOOM_PROTOBUF_DLL "")
    set(LOOM_GLOG_DLL "")
    add_library(loom_protobuf ALIAS protobuf::libprotobuf)

    if(TARGET glog::glog)
        set(LOOM_GLOG_TARGET glog::glog)
    elseif(TARGET glog)
        set(LOOM_GLOG_TARGET glog)
    else()
        message(FATAL_ERROR "glog was found, but no glog CMake target is available")
    endif()
endif()

if(WIN32)
    set(LOOM_GLOG_TARGET glog::glog)
endif()

if(LOOM_ENABLE_MUDUO)
    find_package(Threads REQUIRED)

    find_path(LOOM_MUDUO_INCLUDE_DIR
        NAMES muduo/net/TcpServer.h
        PATHS /usr/include /usr/local/include
    )
    find_library(LOOM_MUDUO_NET_LIBRARY
        NAMES muduo_net
        PATHS /usr/lib /usr/local/lib
    )
    find_library(LOOM_MUDUO_BASE_LIBRARY
        NAMES muduo_base
        PATHS /usr/lib /usr/local/lib
    )

    if(NOT LOOM_MUDUO_INCLUDE_DIR OR
       NOT LOOM_MUDUO_NET_LIBRARY OR
       NOT LOOM_MUDUO_BASE_LIBRARY)
        message(FATAL_ERROR "Muduo was requested but its headers/libraries were not found")
    endif()
endif()

if(LOOM_ENABLE_ZOOKEEPER)
    find_path(LOOM_ZOOKEEPER_INCLUDE_DIR
        NAMES zookeeper/zookeeper.h
        PATHS /usr/include /usr/local/include
    )
    find_library(LOOM_ZOOKEEPER_MT_LIBRARY
        NAMES zookeeper_mt
        PATHS /usr/lib /usr/local/lib
    )

    if(NOT LOOM_ZOOKEEPER_INCLUDE_DIR OR
       NOT LOOM_ZOOKEEPER_MT_LIBRARY)
        message(FATAL_ERROR "ZooKeeper C client headers/library were not found")
    endif()
endif()

# 使用与头文件、链接库相同安装目录中的 protoc，并跟踪契约变更。
set(LOOM_GENERATED_FILES)
foreach(contract IN ITEMS rpc_header user)
    if(contract STREQUAL "rpc_header")
        set(output_dir "${PROJECT_SOURCE_DIR}/generated/loom")
    else()
        set(output_dir "${PROJECT_SOURCE_DIR}/generated/example")
    endif()
    set(proto_file "${PROJECT_SOURCE_DIR}/proto/${contract}.proto")
    set(generated_files "${output_dir}/${contract}.pb.cc" "${output_dir}/${contract}.pb.h")
    add_custom_command(
        OUTPUT ${generated_files}
        COMMAND ${CMAKE_COMMAND} -E make_directory "${output_dir}"
        COMMAND "${LOOM_PROTOC}"
            "--proto_path=${PROJECT_SOURCE_DIR}/proto"
            "--cpp_out=${output_dir}"
            "${proto_file}"
        DEPENDS "${proto_file}" "${LOOM_PROTOC}"
        COMMENT "Generating ${contract}.pb.cc/.h with local protoc"
        VERBATIM
    )
    list(APPEND LOOM_GENERATED_FILES ${generated_files})
endforeach()
add_custom_target(loom_proto DEPENDS ${LOOM_GENERATED_FILES})

add_subdirectory(src)
add_subdirectory(tests)

if(MSVC)
    include(cmake/LoomClangd.cmake)
endif()
