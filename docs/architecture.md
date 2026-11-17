# RPC 全局架构设计

## 1. 设计目标

架构以 Krpc 的公开实现为基线，满足以下要求：

- 业务代码只依赖 Protobuf 生成的 Stub。
- 网络传输与业务处理解耦。
- 服务端能根据服务名和方法名找到正确实现。
- 请求帧在 TCP 半包、粘包场景下仍可正确解析。
- 服务实例可注册、发现和变更通知。
- 多实例可通过一致性哈希选择目标。
- 性能增强模块不改变 RPC 语义。

## 2. 分层视图

```mermaid
flowchart TB
    subgraph CONTROL["控制面"]
        direction LR
        CONFIG["LoomConfig<br/>配置文件"] --> APP["LoomApplication<br/>全局初始化"]
        APP --> ZKCLIENT["ZkClient<br/>临时节点"]
        ZKCLIENT --> ZK[(ZooKeeper)]
    end

    subgraph DATA["数据面"]
        direction LR

        subgraph CALLER["调用端"]
            direction TB
            STUB["UserServiceRpc_Stub"] --> CHANNEL["LoomChannel"]
            CTRL["LoomController"] -.-> CHANNEL
        end

        subgraph ROUTE["发现与路由"]
            direction TB
            DISCOVERY["ServiceDiscovery"] --> HASH["ConsistentHash"]
        end

        subgraph TRANSPORT["协议与连接"]
            direction TB
            POOL["LoomConnectionPool"] --> FRAME["长度前缀帧"]
            FRAME --> TCP["TCP"]
        end

        subgraph SERVER["服务端"]
            direction TB
            MUDUO["Muduo TcpServer"] --> DECODE["拆包与解码"]
            DECODE --> PROVIDER["LoomProvider"]
            PROVIDER --> THREAD["业务线程池"]
            THREAD --> SERVICE["UserService"]
        end

        CHANNEL --> DISCOVERY
        HASH --> POOL
        TCP --> MUDUO
        SERVICE -. "响应" .-> CHANNEL
    end

    ZK -. "Watcher" .-> DISCOVERY
```

## 3. 模块职责

| 层 | 模块 | 输入 | 输出 |
| --- | --- | --- | --- |
| 业务层 | `LoomClient`、`LoomServer` | 业务请求 | 业务响应 |
| 代理层 | `UserServiceRpc_Stub` | 强类型请求 | 调用 `RpcChannel` |
| RPC 层 | `LoomChannel` | `MethodDescriptor`、请求消息 | 响应消息或 Controller 错误 |
| 路由层 | `ServiceDiscovery`、`ConsistentHash` | 服务名、路由 key | `ip:port` |
| 传输层 | `LoomConnectionPool`、TCP | 字节流 | 完整帧 |
| 分发层 | `LoomProvider` | 完整帧 | 业务方法调用 |
| 业务实现层 | `UserService` | 请求消息 | 响应消息 |
| 控制层 | `ZooKeeper`、`Watcher` | 实例变更 | 更新的实例列表 |

## 4. 客户端调用时序

```mermaid
sequenceDiagram
    autonumber
    actor Biz as LoomClient
    participant Stub as UserServiceRpc_Stub
    participant Chan as LoomChannel
    participant Disc as ServiceDiscovery
    participant Pool as LoomConnectionPool
    participant Srv as Muduo TcpServer
    participant Prov as LoomProvider
    participant Svc as UserService

    Biz->>Stub: Login(request)
    Stub->>Chan: CallMethod(...)
    Chan->>Disc: GetTargetNode(service, key)
    Disc-->>Chan: ip:port
    Chan->>Pool: BorrowConnection(ip, port)
    Pool-->>Chan: clientfd
    Chan->>Srv: total_len + header_len + RpcHeader + args
    Srv->>Prov: OnMessage(buffer)
    Prov->>Prov: 拆包、反序列化、路由
    Prov->>Svc: Login(controller, request, response, done)
    Svc-->>Prov: done->Run()
    Prov-->>Srv: SendRpcResponse
    Srv-->>Chan: response_len + response
    Chan->>Pool: ReturnConnection(fd)
    Chan-->>Stub: ParseFromArray
    Stub-->>Biz: response
```

## 5. 协议边界

请求帧：

```text
Offset 0                4                8
       +----------------+----------------+---------------------+
       | total_len (4B) | header_len (4B)| RpcHeader (N bytes) |
       +----------------+----------------+---------------------+
                                              args following
```

响应帧：

```text
+-------------------+------------------------+
| response_len (4B) | serialized response    |
+-------------------+------------------------+
```

所有长度字段使用网络字节序。解析器必须处理：

- 一个完整帧。
- 半个长度字段。
- 长度字段完整但 Header 不完整。
- Header 完整但参数不完整。
- 一次收到多个完整帧。

## 6. 服务发现设计

ZooKeeper 目录：

```text
/
└── UserServiceRpc
    ├── 127.0.0.1:8000   [EPHEMERAL]
    └── 127.0.0.1:8001   [EPHEMERAL]
```

流程：

1. 服务端连接 ZooKeeper。
2. 创建服务父节点，已存在则复用。
3. 创建本实例临时子节点，数据为 `ip:port`。
4. 客户端按服务名读取子节点。
5. 客户端把实例地址写入一致性哈希环。
6. 子节点变化时 Watcher 刷新缓存和哈希环。

## 7. 目标目录

源码职责保持 Krpc 的划分：框架实现位于 `src/`，业务示例位于 `example/`。
第三方依赖与生成文件不放进 `src/include/`，避免源码树被依赖污染。

```text
LoomRPC/
├── CMakeLists.txt
├── cmake/
│   ├── FindMuduo.cmake
│   ├── FindZooKeeper.cmake
│   └── LoomDependencies.cmake
├── config/
│   └── test.conf
├── docs/
├── example/
│   ├── user.proto
│   ├── caller/
│   │   ├── CMakeLists.txt
│   │   └── LoomClient.cc
│   └── callee/
│       ├── CMakeLists.txt
│       └── LoomServer.cc
├── generated/
│   ├── loom/rpc_header.pb.h
│   ├── loom/rpc_header.pb.cc
│   ├── example/user.pb.h
│   └── example/user.pb.cc
├── lib/
│   ├── windows/x64/
│   │   ├── include/
│   │   ├── lib/
│   │   └── bin/
│   └── linux/x86_64/
│       ├── include/
│       ├── lib/
│       └── bin/
├── proto/
│   ├── rpc_header.proto
│   └── user.proto
├── src/
│   ├── CMakeLists.txt
│   └── include/
├── tests/
└── vendor/
    └── muduo/
```

目录规则：

| 目录 | 只放什么 | 不放什么 |
| --- | --- | --- |
| `src/` | 自己实现的 RPC 框架源码 | 第三方库、生成代码 |
| `example/` | 自己编写的调用示例 | 框架核心实现 |
| `proto/` | `.proto` 源文件 | `.pb.h`、`.pb.cc` |
| `generated/` | `protoc` 输出 | 手写代码 |
| `lib/` | 预编译第三方库、头文件和运行库 | 第三方完整源码 |
| `vendor/` | 需要从源码编译的第三方项目 | 已构建二进制 |
| `cmake/` | `Find*.cmake` 和依赖配置 | 业务逻辑 |
| `config/` | 运行配置 | 密码、ZooKeeper 数据 |
| `Krpc-reference/` | 固定提交的只读参考代码 | 本项目构建输入 |

Krpc 参考代码本身将协议与生成代码都放在 `src/`，这是参考实现的历史组织。
LoomRPC 保留它的类名与调用链，但把协议源文件、生成文件和第三方依赖拆开。

## 7.1 第三方依赖策略

依赖按“是否属于项目源码”分类，而不是全部塞进 `lib/`。

| 依赖 | Linux 标准方式 | Windows 方式 | 仓库内位置 |
| --- | --- | --- | --- |
| Protobuf | `apt install libprotobuf-dev` | Anaconda 或 vcpkg 安装 | 不进入仓库 |
| glog | `apt install libgoogle-glog-dev` | Anaconda 或 vcpkg 安装 | 不进入仓库 |
| ZooKeeper C client | `apt install libzookeeper-mt-dev` | 自行提供 DLL 和导入库 | `lib/windows/x64/` |
| Muduo | `apt install libmuduo-dev` | 原生支持有限 | Linux 系统包；确需固定版本时放 `vendor/muduo/` |

`lib/` 的目录含义：

```text
lib/<platform>/<arch>/include/    第三方头文件
lib/<platform>/<arch>/lib/        静态库或导入库
lib/<platform>/<arch>/bin/        运行时 DLL
```

只有预编译二进制才放 `lib/`。像 Muduo 这样需要编译的完整源码项目，放在
`vendor/muduo/`，由顶层 CMake 决定是否 `add_subdirectory()`。

`Krpc-reference/` 是阅读和对照用的完整第三方代码快照，不参与本项目构建。

## 8. 关键设计决策

| 决策 | 原因 |
| --- | --- |
| 使用 Protobuf 生成 Stub 和 Service | 获得强类型接口和描述符驱动的动态分发 |
| 使用长度前缀分帧 | TCP 是字节流，不存在消息边界 |
| 使用服务名和方法名路由 | 客户端不需要手写方法分发逻辑 |
| 使用 Muduo | 以 Reactor 模式处理并发网络 I/O |
| 使用 ZooKeeper 临时节点 | 进程退出后自动清理实例 |
| 使用一致性哈希 | 多实例选择稳定，节点变化时迁移量较小 |
| 使用连接池 | 避免每个请求重新建立 TCP 连接 |
| 业务方法运行在线程池 | 防止耗时业务阻塞网络 I/O 线程 |

## 9. 架构不变量

实现过程中以下性质不能破坏：

- RPC 响应必须对应同一请求。
- 一个连接上的完整帧不得交叉解析。
- 响应必须只在业务完成后发送。
- Controller 失败时业务层能读到错误文本。
- ZooKeeper 不可用时不能把错误地址当作有效节点。
- 连接池归还坏连接时必须关闭。
- 哈希环更新后不应继续选择已下线节点。

## 10. 不在本图内的增强项

超时、重试、熔断、TLS、链路追踪不属于基础架构。后续增加时必须补充独立设计，不得混入基础验收。
