cmake_minimum_required(VERSION 3.16)

project(LoomRPC LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 源码含中文注释，统一按 UTF-8 解释，避免 MSVC 在中文代码页下误解析。
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 第一阶段统一使用本地 Protobuf 3.21.9 Debug 包。
# 这套包是 MSVC 构建，因此项目也必须使用 MSVC 工具链。
set(LOOM_PROTOBUF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/protoc")
set(LOOM_PROTOC "${LOOM_PROTOBUF_ROOT}/bin/protoc.exe")
set(LOOM_PROTOBUF_INCLUDE_DIR "${LOOM_PROTOBUF_ROOT}/include")
set(LOOM_PROTOBUF_LIBRARY "${LOOM_PROTOBUF_ROOT}/bin/libprotobufd.lib")
set(LOOM_PROTOBUF_DLL "${LOOM_PROTOBUF_ROOT}/bin/libprotobufd.dll")

# 使用本地编译并安装的 glog Debug 包。
set(LOOM_GLOG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/glog/install")
set(LOOM_GLOG_CONFIG_DIR "${LOOM_GLOG_ROOT}/lib/cmake/glog")
set(LOOM_GLOG_DLL "${LOOM_GLOG_ROOT}/bin/glogd.dll")

if(WIN32 AND NOT MSVC)
    message(FATAL_ERROR "The local Protobuf package requires MSVC. Configure a fresh build directory with Visual Studio 17 2022, x64.")
endif()

if(NOT EXISTS "${LOOM_PROTOC}")
    message(FATAL_ERROR "protoc not found: ${LOOM_PROTOC}")
endif()

if(NOT EXISTS "${LOOM_PROTOBUF_INCLUDE_DIR}/google/protobuf/port_def.inc")
    message(FATAL_ERROR "Protobuf headers not found: ${LOOM_PROTOBUF_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${LOOM_PROTOBUF_LIBRARY}")
    message(FATAL_ERROR "Protobuf Debug import library not found: ${LOOM_PROTOBUF_LIBRARY}")
endif()

if(NOT EXISTS "${LOOM_PROTOBUF_DLL}")
    message(FATAL_ERROR "Protobuf Debug runtime not found: ${LOOM_PROTOBUF_DLL}")
endif()

if(NOT EXISTS "${LOOM_GLOG_ROOT}/include/glog/logging.h")
    message(FATAL_ERROR "glog headers not found: ${LOOM_GLOG_ROOT}/include")
endif()

if(NOT EXISTS "${LOOM_GLOG_ROOT}/lib/glogd.lib")
    message(FATAL_ERROR "glog Debug import library not found: ${LOOM_GLOG_ROOT}/lib/glogd.lib")
endif()

if(NOT EXISTS "${LOOM_GLOG_DLL}")
    message(FATAL_ERROR "glog Debug runtime not found: ${LOOM_GLOG_DLL}")
endif()

find_package(glog CONFIG REQUIRED PATHS "${LOOM_GLOG_CONFIG_DIR}" NO_DEFAULT_PATH)

add_library(loom_protobuf UNKNOWN IMPORTED)
set_target_properties(loom_protobuf PROPERTIES
    IMPORTED_LOCATION "${LOOM_PROTOBUF_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${LOOM_PROTOBUF_INCLUDE_DIR}"
    INTERFACE_COMPILE_DEFINITIONS "PROTOBUF_USE_DLLS"
)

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

include(cmake/LoomClangd.cmake)
