# CMake 3.16 的 GENERATED 属性需要在使用源码的目录中声明。
set_source_files_properties(${LOOM_GENERATED_FILES} PROPERTIES GENERATED TRUE)

# 阶段 1 的最小验收目标：只编译契约测试和 Protobuf 生成文件。
add_executable(proto_contract_test
    proto_contract_test.cc
    ${PROJECT_SOURCE_DIR}/generated/loom/rpc_header.pb.cc
    ${PROJECT_SOURCE_DIR}/generated/loom/rpc_header.pb.h
    ${PROJECT_SOURCE_DIR}/generated/example/user.pb.cc
    ${PROJECT_SOURCE_DIR}/generated/example/user.pb.h
)

add_dependencies(proto_contract_test loom_proto)

target_include_directories(proto_contract_test PRIVATE
    ${PROJECT_SOURCE_DIR}/generated/loom
    ${PROJECT_SOURCE_DIR}/generated/example
)

# 阶段 1 不依赖 Muduo 或 ZooKeeper，只链接本地 Protobuf Debug 包。
target_link_libraries(proto_contract_test PRIVATE loom_protobuf)

# 该本地 Protobuf 包是 DLL，因此测试目标需要导入宏。
if(WIN32)
    target_compile_definitions(proto_contract_test PRIVATE PROTOBUF_USE_DLLS)
endif()

if(LOOM_ENABLE_MUDUO AND EXISTS "${PROJECT_SOURCE_DIR}/src/LoomProvider.cc")
    add_executable(provider_server
        provider_server.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.h
    )

    target_include_directories(provider_server PRIVATE
        ${PROJECT_SOURCE_DIR}/src/include
        ${PROJECT_SOURCE_DIR}/generated/example
    )

    target_link_libraries(provider_server PRIVATE loom_core)

    set_target_properties(provider_server PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
    )

    add_custom_command(TARGET provider_server POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "provider_server built"
    )
endif()

# 测试程序统一输出到 bin，并在构建后复制 Protobuf Debug DLL。
set_target_properties(proto_contract_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
)

if(WIN32)
    add_custom_command(TARGET proto_contract_test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${LOOM_PROTOBUF_DLL}"
            "$<TARGET_FILE_DIR:proto_contract_test>"
    )
endif()

# 阶段 2 测试复用核心库，只验证配置解析和 Controller 状态。
add_executable(config_test
    config_test.cc
)

target_include_directories(config_test PRIVATE
    ${PROJECT_SOURCE_DIR}/src/include
)

target_link_libraries(config_test PRIVATE loom_core)

set_target_properties(config_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
)

if(WIN32)
    add_custom_command(TARGET config_test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${LOOM_PROTOBUF_DLL}"
            "$<TARGET_FILE_DIR:config_test>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${LOOM_GLOG_DLL}"
            "$<TARGET_FILE_DIR:config_test>"
    )
endif()

# 阶段 3 的核心实现由学习者落地后启用，避免阶段二在核心文件缺失时被阻断。
if(NOT LOOM_ENABLE_MUDUO AND EXISTS "${PROJECT_SOURCE_DIR}/src/LoomProvider.cc")
    add_executable(service_registry_test
        service_registry_test.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.h
    )

    target_include_directories(service_registry_test PRIVATE
        ${PROJECT_SOURCE_DIR}/src/include
        ${PROJECT_SOURCE_DIR}/generated/example
    )

    target_link_libraries(service_registry_test PRIVATE loom_core)

    set_target_properties(service_registry_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
    )

    add_custom_command(TARGET service_registry_test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${LOOM_PROTOBUF_DLL}"
            "$<TARGET_FILE_DIR:service_registry_test>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${LOOM_GLOG_DLL}"
            "$<TARGET_FILE_DIR:service_registry_test>"
    )
endif()

if(EXISTS "${PROJECT_SOURCE_DIR}/src/LoomFrameCodec.cc")
    add_executable(frame_codec_test
        frame_codec_test.cc
        ${PROJECT_SOURCE_DIR}/generated/loom/rpc_header.pb.cc
        ${PROJECT_SOURCE_DIR}/generated/loom/rpc_header.pb.h
    )

    target_include_directories(frame_codec_test PRIVATE
        ${PROJECT_SOURCE_DIR}/src/include
        ${PROJECT_SOURCE_DIR}/generated/loom
    )

    target_link_libraries(frame_codec_test PRIVATE loom_core)

    set_target_properties(frame_codec_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
    )

    if(WIN32)
        add_custom_command(TARGET frame_codec_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${LOOM_PROTOBUF_DLL}"
                "$<TARGET_FILE_DIR:frame_codec_test>"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${LOOM_GLOG_DLL}"
                "$<TARGET_FILE_DIR:frame_codec_test>"
        )
    endif()
endif()

if(EXISTS "${PROJECT_SOURCE_DIR}/src/ConsistentHash.cc")
    add_executable(consistent_hash_test
        consistent_hash_test.cc
        ${PROJECT_SOURCE_DIR}/src/ConsistentHash.cc
    )

    target_include_directories(consistent_hash_test PRIVATE
        ${PROJECT_SOURCE_DIR}/src/include
    )

    set_target_properties(consistent_hash_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
    )
endif()

if(LOOM_ENABLE_MUDUO AND EXISTS "${PROJECT_SOURCE_DIR}/src/LoomFrameCodec.cc")
    add_executable(rpc_e2e_test
        rpc_e2e_test.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.h
    )

    target_include_directories(rpc_e2e_test PRIVATE
        ${PROJECT_SOURCE_DIR}/src/include
        ${PROJECT_SOURCE_DIR}/generated/example
    )

    target_link_libraries(rpc_e2e_test PRIVATE loom_core)

    set_target_properties(rpc_e2e_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
    )

    if(WIN32)
        add_custom_command(TARGET rpc_e2e_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${LOOM_PROTOBUF_DLL}"
                "$<TARGET_FILE_DIR:rpc_e2e_test>"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${LOOM_GLOG_DLL}"
                "$<TARGET_FILE_DIR:rpc_e2e_test>"
        )
    endif()
endif()

if(LOOM_ENABLE_MUDUO AND LOOM_ENABLE_ZOOKEEPER AND
   EXISTS "${PROJECT_SOURCE_DIR}/src/ServiceDiscovery.cc")
    add_executable(discovery_e2e_test
        discovery_e2e_test.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.h
    )

    target_include_directories(discovery_e2e_test PRIVATE
        ${PROJECT_SOURCE_DIR}/src/include
        ${PROJECT_SOURCE_DIR}/generated/example
    )

    target_link_libraries(discovery_e2e_test PRIVATE loom_core)

    set_target_properties(discovery_e2e_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
    )
endif()

if(LOOM_ENABLE_MUDUO AND
   EXISTS "${PROJECT_SOURCE_DIR}/src/LoomConnectionPool.cc")
    add_executable(concurrency_e2e_test
        concurrency_e2e_test.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.cc
        ${PROJECT_SOURCE_DIR}/generated/example/user.pb.h
    )

    target_include_directories(concurrency_e2e_test PRIVATE
        ${PROJECT_SOURCE_DIR}/src/include
        ${PROJECT_SOURCE_DIR}/generated/example
    )

    target_link_libraries(concurrency_e2e_test PRIVATE loom_core)

    set_target_properties(concurrency_e2e_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
    )
endif()

if(LOOM_ENABLE_ZOOKEEPER AND
   EXISTS "${PROJECT_SOURCE_DIR}/src/zookeeperutil.cc")
    add_executable(zk_test
        zk_test.cc
    )

    target_include_directories(zk_test PRIVATE
        ${PROJECT_SOURCE_DIR}/src/include
        ${LOOM_ZOOKEEPER_INCLUDE_DIR}
    )

    target_link_libraries(zk_test PRIVATE loom_core)

    set_target_properties(zk_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
    )
endif()

if(LOOM_ENABLE_ZOOKEEPER AND
   EXISTS "${PROJECT_SOURCE_DIR}/src/ServiceDiscovery.cc")
    add_executable(service_discovery_test
        service_discovery_test.cc
    )

    target_include_directories(service_discovery_test PRIVATE
        ${PROJECT_SOURCE_DIR}/src/include
    )

    target_link_libraries(service_discovery_test PRIVATE loom_core)

    set_target_properties(service_discovery_test PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
    )
endif()
