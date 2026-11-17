# Krpc 源码基线

## 1. 源码快照

| 项目 | 值 |
| --- | --- |
| 仓库 | `youngyangyang04/Krpc` |
| 默认分支 | `main` |
| 核对提交 | `1f1df522083f525025ad3c886c5d9a49d93a5b7e` |
| 协议 | Protobuf 3 语法 |
| C++ 标准 | C++14 |
| 构建 | CMake |

公开仓库最后核对日期：2026-11-16。

## 2. 目录结构

```text
Krpc/
├── CMakeLists.txt
├── bin/
│   └── test.conf
├── example/
│   ├── user.proto
│   ├── caller/
│   │   ├── CMakeLists.txt
│   │   └── Kclient.cc
│   └── callee/
│       ├── CMakeLists.txt
│       └── Kserver.cc
└── src/
    ├── CMakeLists.txt
    ├── Krpcconfig.cc
    ├── Krpcapplication.cc
    ├── Krpccontroller.cc
    ├── Krpcchannel.cc
    ├── Krpcprovider.cc
    ├── zookeeperutil.cc
    ├── ServiceDiscovery.cc
    ├── ConsistentHash.cc
    ├── KrpcConnectPool.cc
    ├── Krpcheader.proto
    └── include/
        ├── Krpcconfig.h
        ├── Krpcapplication.h
        ├── Krpccontroller.h
        ├── Krpcchannel.h
        ├── Krpcprovider.h
        ├── KrpcLogger.h
        ├── zookeeperutil.h
        ├── ServiceDiscovery.h
        ├── ConsistentHash.h
        ├── KrpcConnectPool.h
        └── LockFreeQueue.h
```

公开仓库中还包含部分 `.o` 文件和生成的 `.pb.cc/.pb.h`。学习项目应重新生成这些文件，不把目标文件纳入版本管理。

## 3. 构建依赖

根 `CMakeLists.txt` 找 Protobuf，并链接：

```text
protobuf
pthread
zookeeper_mt
muduo_net
muduo_base
glog
```

`src/CMakeLists.txt` 生成静态库 `krpc_core`。

示例构建目标：

```text
server
client
```

## 4. 核心类与职责

| 类/文件 | 职责 |
| --- | --- |
| `Krpcconfig` | 读取 `key=value` 配置文件 |
| `KrpcApplication` | 解析 `-i`，持有全局配置 |
| `KrpcController` | 保存 RPC 失败状态和错误信息 |
| `KrpcChannel` | 客户端 `RpcChannel` 实现，负责编码、发现、套接字收发 |
| `KrpcProvider` | 服务端注册、Muduo 收包、方法分发、响应发送 |
| `ZkClient` | 封装 ZooKeeper 连接、节点创建、数据读取、子节点读取 |
| `ServiceDiscovery` | 发现实例、缓存哈希环、监听节点变化 |
| `ConsistentHash` | 用 CRC32 和虚拟节点选择服务实例 |
| `KrpcConnectPool` | 按 `ip:port` 管理空闲长连接 |
| `MPMCQueue` | 连接池使用的有界无锁队列 |
| `KrpcClosure` | Protobuf 异步完成回调，负责发送响应并释放对象 |

## 5. 协议

### 5.1 RPC 元数据

`Krpcheader.proto`：

```proto
syntax = "proto3";
package Krpc;

message RpcHeader {
  bytes service_name = 1;
  bytes method_name = 2;
  uint32 args_size = 3;
}
```

### 5.2 请求帧

```text
[4 字节 total_len，网络字节序]
[4 字节 header_len，网络字节序]
[header_len 字节 RpcHeader 序列化结果]
[args_size 字节请求参数序列化结果]
```

其中：

```text
total_len = 4 + header_len + args_size
```

`total_len` 覆盖 `header_len` 字段、Header 和参数，不包含自身 4 字节。

### 5.3 响应帧

```text
[4 字节 response_len，网络字节序]
[response_len 字节响应序列化结果]
```

### 5.4 分帧规则

- 先读取 4 字节总长度。
- 可读字节不足 `4 + total_len` 时等待更多数据。
- 足够一帧时只消费这一帧，然后继续循环。
- 禁止假定一次 `read` 或一次回调正好对应一条消息。

## 6. 端到端调用链

```text
Kclient
  -> UserServiceRpc_Stub::Login
  -> KrpcChannel::CallMethod
  -> ServiceDiscovery::GetTargetNode
  -> ConsistentHash::GetTargetNode
  -> KrpcConnectPool::BorrowConnection
  -> 请求分帧与发送
  -> Muduo TcpServer
  -> KrpcProvider::OnMessage
  -> service_map / method_map
  -> UserService::Login
  -> done->Run()
  -> KrpcProvider::SendRpcResponse
  -> KrpcChannel 接收并解析响应
  -> KrpcConnectPool::ReturnConnection
```

## 7. 服务注册路径

服务提供者启动时：

```text
/<service_name>
/<service_name>/<ip>:<port>
```

实例节点使用 `ZOO_EPHEMERAL`。进程退出后，ZooKeeper 自动删除临时节点。

客户端在 `ServiceDiscovery` 中读取子节点，并把节点数据 `ip:port` 加入哈希环。

## 8. 示例业务

`example/user.proto` 定义：

```text
UserServiceRpc
  Login(LoginRequest) -> LoginResponse
  Register(RegisterRequest) -> RegisterResponse
```

`UserService` 继承生成的 `UserServiceRpc`，重写带 `RpcController`、`request`、`response`、`done` 参数的虚函数。

业务处理完成后必须调用：

```cpp
done->Run();
```

## 9. 已确认的实现限制

阅读当前快照时应知道：

1. `KrpcChannel` 发送使用单次 `send`，没有完整的 `send_all` 循环。
2. `KrpcController` 只实现失败状态和错误文本，取消接口为空实现。
3. 公开源码没有完整的超时和自动重试策略。
4. 标准构建依赖 Linux/POSIX 和 Muduo。
5. `Krpcconfig::Trim` 只去除普通空格，未完整处理制表符和 `\r`。
6. ZooKeeper Watcher 回调中执行阻塞读取，属于可继续优化的实现。
7. 公开教程页面不包含知识星球专栏正文；本基线只依据公开代码和公开介绍。

这些限制应在后续阶段用测试或增强项处理，不应误解为已经具备的能力。

## 10. 与参考源码对齐的检查方法

实现阶段持续使用以下命令对照：

```bash
diff -ru Krpc-reference/src LoomRPC/src
diff -ru Krpc-reference/example LoomRPC/example
```

有意的平台适配、命名修正或新增测试应记录在差异说明中。没有说明的差异视为偏离基线。
