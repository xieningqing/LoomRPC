# CMake 3.16 的 GENERATED 属性需要在使用源码的目录中声明。
set_source_files_properties(${LOOM_GENERATED_FILES} PROPERTIES GENERATED TRUE)

add_library(loom_core STATIC
    ${PROJECT_SOURCE_DIR}/src/LoomConfig.cc
    ${PROJECT_SOURCE_DIR}/src/LoomApplication.cc
    ${PROJECT_SOURCE_DIR}/src/LoomController.cc
    ${PROJECT_SOURCE_DIR}/src/include/LoomConfig.h
    ${PROJECT_SOURCE_DIR}/src/include/LoomApplication.h
    ${PROJECT_SOURCE_DIR}/src/include/LoomController.h
    ${PROJECT_SOURCE_DIR}/src/include/LoomLogger.h
    ${PROJECT_SOURCE_DIR}/generated/loom/rpc_header.pb.cc
    ${PROJECT_SOURCE_DIR}/generated/loom/rpc_header.pb.h
)

add_dependencies(loom_core loom_proto)

# 生成代码和框架头文件只在项目内部暴露。
target_include_directories(loom_core PUBLIC
    ${PROJECT_SOURCE_DIR}/src/include
    ${PROJECT_SOURCE_DIR}/generated/loom
)

target_link_libraries(loom_core PUBLIC loom_protobuf ${LOOM_GLOG_TARGET})

# 阶段 3 核心文件由学习者落地后自动加入核心库。
if(EXISTS "${PROJECT_SOURCE_DIR}/src/LoomProvider.cc")
    target_sources(loom_core PRIVATE
        ${PROJECT_SOURCE_DIR}/src/LoomProvider.cc
        ${PROJECT_SOURCE_DIR}/src/include/LoomProvider.h
    )
endif()

if(EXISTS "${PROJECT_SOURCE_DIR}/src/LoomFrameCodec.cc")
    target_sources(loom_core PRIVATE
        ${PROJECT_SOURCE_DIR}/src/LoomFrameCodec.cc
        ${PROJECT_SOURCE_DIR}/src/include/LoomFrameCodec.h
    )
endif()

if(EXISTS "${PROJECT_SOURCE_DIR}/src/LoomChannel.cc")
    target_sources(loom_core PRIVATE
        ${PROJECT_SOURCE_DIR}/src/LoomChannel.cc
        ${PROJECT_SOURCE_DIR}/src/include/LoomChannel.h
    )
endif()

if(EXISTS "${PROJECT_SOURCE_DIR}/src/LoomConnectionPool.cc")
    target_sources(loom_core PRIVATE
        ${PROJECT_SOURCE_DIR}/src/LoomConnectionPool.cc
        ${PROJECT_SOURCE_DIR}/src/include/LoomConnectionPool.h
        ${PROJECT_SOURCE_DIR}/src/include/MPMCQueue.h
    )
endif()

if(LOOM_ENABLE_ZOOKEEPER AND
   EXISTS "${PROJECT_SOURCE_DIR}/src/zookeeperutil.cc")
    target_sources(loom_core PRIVATE
        ${PROJECT_SOURCE_DIR}/src/zookeeperutil.cc
        ${PROJECT_SOURCE_DIR}/src/include/zookeeperutil.h
        ${PROJECT_SOURCE_DIR}/src/ConsistentHash.cc
        ${PROJECT_SOURCE_DIR}/src/include/ConsistentHash.h
        ${PROJECT_SOURCE_DIR}/src/ServiceDiscovery.cc
        ${PROJECT_SOURCE_DIR}/src/include/ServiceDiscovery.h
    )
    target_include_directories(loom_core PUBLIC
        ${LOOM_ZOOKEEPER_INCLUDE_DIR}
    )
    target_link_libraries(loom_core PUBLIC
        ${LOOM_ZOOKEEPER_MT_LIBRARY}
    )
    target_compile_definitions(loom_core PUBLIC LOOM_ENABLE_ZOOKEEPER)
endif()

if(LOOM_ENABLE_MUDUO AND EXISTS "${PROJECT_SOURCE_DIR}/src/LoomProvider.cc")
    target_include_directories(loom_core PUBLIC
        ${LOOM_MUDUO_INCLUDE_DIR}
    )
    target_compile_definitions(loom_core PUBLIC LOOM_ENABLE_MUDUO)
    target_link_libraries(loom_core PUBLIC
        ${LOOM_MUDUO_NET_LIBRARY}
        ${LOOM_MUDUO_BASE_LIBRARY}
        Threads::Threads
    )
endif()

# 该本地 Protobuf 包是 DLL，因此所有使用生成代码的目标都需要导入宏。
if(WIN32)
    target_compile_definitions(loom_core PUBLIC PROTOBUF_USE_DLLS)
endif()
