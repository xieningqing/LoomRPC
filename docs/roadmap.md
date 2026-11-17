# 分阶段实施路线

## 1. 路线原则

阶段顺序按依赖关系排列。每阶段完成后执行 `acceptance.md` 中对应验收。验收不通过，不进入下一阶段。

```text
环境 -> 契约 -> 配置 -> 服务注册表 -> 网络 -> 协议 -> RPC 执行
     -> 注册中心 -> 服务发现 -> 客户端闭环 -> 多实例 -> 性能 -> 回归
```

## 2. 阶段总表

| 阶段 | 目标 | 主要文件 | 前置 |
| --- | --- | --- | --- |
| 0 | 建立标准环境、目录结构与参考快照 | `docs/`、`scripts/`、`lib/`、`vendor/` | 无 |
| 1 | 编写并生成 Protobuf 契约 | `proto/`、`generated/` | 0 |
| 2 | 实现配置与基础类 | `LoomConfig`、`LoomApplication`、`LoomController` | 0 |
| 3 | 实现服务注册表与方法映射 | `LoomProvider::NotifyService` | 1、2 |
| 4 | 建立 Muduo 服务端骨架 | `LoomProvider::Run`、连接回调 | 2 |
| 5 | 实现协议编解码与半包处理 | `LoomChannel` 编码、`LoomProvider::OnMessage` | 1、4 |
| 6 | 实现服务端业务执行闭环 | `LoomProvider`、`UserService`、`LoomClosure` | 3、5 |
| 7 | 实现 ZooKeeper 客户端封装 | `zookeeperutil` | 2 |
| 8 | 实现服务注册 | `LoomProvider::Run` | 3、7 |
| 9 | 实现服务发现与 Watcher | `ServiceDiscovery` | 7、8 |
| 10 | 实现客户端固定地址调用 | `LoomChannel::CallMethod` | 2、5、6 |
| 11 | 接通 ZooKeeper 发现与哈希路由 | `LoomChannel`、`ServiceDiscovery`、`ConsistentHash` | 9、10 |
| 12 | 实现连接池与多实例分发 | `LoomConnectionPool`、`MPMCQueue` | 10、11 |
| 13 | 并发压测、回归与源码对照 | `example/caller`、`tests/` | 12 |

## 3. 各阶段细节

### 阶段 0：标准环境与参考快照

目标：

- 安装 Linux 构建依赖。
- 固定 Krpc 参考快照。
- 创建项目目录，明确源码、第三方依赖、生成代码和构建产物的边界。
- 建立项目结构与依赖验收。

产出：

- 可复现的环境检查命令。
- `Krpc-reference` 参考仓库。
- `docs/` 文档。
- `cmake/`、`config/`、`generated/`、`lib/`、`proto/`、`vendor/` 框架目录。
- `scripts/check-deps.ps1`、`scripts/check-project-structure.ps1`。

### 阶段 1：Protobuf 契约

目标：

- 定义 `RpcHeader`。
- 定义 `UserServiceRpc` 及 `Login`、`Register` 消息。
- 生成并检查 C++ 代码。

产出：

- `proto/rpc_header.proto`
- `proto/user.proto`
- `generated/loom/rpc_header.pb.h/.cc`
- `generated/example/user.pb.h/.cc`

### 阶段 2：配置与基础类

目标：

- 读取配置文件。
- 解析 `-i`。
- 实现 Controller 失败状态。
- 建立 glog 日志入口。

产出：

- `LoomConfig.h/.cc`
- `LoomApplication.h/.cc`
- `LoomController.h/.cc`
- `LoomLogger.h`
- `bin/test.conf`
- `tests/config_test.cc`：只验证配置解析和 Controller 状态，不作为框架公共 API

### 阶段 3：服务注册表与方法映射

目标：

- 用 Protobuf 描述符获得服务名。
- 遍历方法并建立 `method_map`。
- 保存 `ServiceInfo`。

产出：

- `LoomProvider::NotifyService`

### 阶段 4：Muduo 服务端骨架

目标：

- 创建 `EventLoop`、`InetAddress`、`TcpServer`。
- 注册连接回调和消息回调。
- 启动事件循环。

产出：

- `LoomProvider::Run` 的基础版本。

### 阶段 5：协议编解码与半包处理

目标：

- 客户端按协议组装请求帧。
- 服务端按总长度循环拆帧。
- 处理半包、粘包、非法长度。

产出：

- `LoomChannel` 编码函数。
- `LoomProvider::OnMessage` 解码逻辑。
- 独立分帧测试。

### 阶段 6：服务端业务执行闭环

目标：

- 反序列化请求。
- 路由到业务方法。
- 业务完成后执行 Closure。
- 发送响应并释放对象。

产出：

- `LoomProvider::OnMessage` 完整版本。
- `LoomClosure`。
- `LoomProvider::SendRpcResponse`。
- `UserService::Login`。

### 阶段 7：ZooKeeper 客户端封装

目标：

- 连接 ZooKeeper。
- 创建父节点和临时子节点。
- 读取节点数据与子节点列表。

产出：

- `ZkClient`。
- `tests/zk_test.cc`：只验证连接、节点创建和节点读取

### 阶段 8：服务注册

目标：

- 服务端启动时注册所有已发布服务。
- 服务名作为父节点，`ip:port` 作为临时子节点。

产出：

- `LoomProvider::Run` 中的注册逻辑。

### 阶段 9：服务发现与 Watcher

目标：

- 首次查询读取 ZooKeeper。
- 缓存实例列表。
- 监听子节点变化并刷新。

产出：

- `ServiceDiscovery`。

### 阶段 10：客户端固定地址调用

目标：

- 暂时从配置读取固定服务地址。
- 完成请求发送、响应读取、响应反序列化。

产出：

- 能端到端调用的 `LoomChannel::CallMethod`。

### 阶段 11：发现、哈希与多实例

目标：

- 用服务名从 `ServiceDiscovery` 获取节点。
- 用一致性哈希选择实例。
- 启动两个服务实例并验证分发。

产出：

- `ConsistentHash`。
- 客户端动态路由。

### 阶段 12：连接池与并发

目标：

- 按 `ip:port` 管理长连接。
- 借出、归还、淘汰坏连接。
- 业务线程池处理耗时请求。

产出：

- `LoomConnectionPool`。
- `MPMCQueue`。
- 并发压测入口。

### 阶段 13：回归与源码对齐

目标：

- 覆盖全部验收项。
- 与 Krpc 源码逐模块对照。
- 记录差异和后续优化。

产出：

- 完整测试记录。
- 差异说明。
- 最终演示流程。

## 4. 新手中最容易误判的依赖

- 没有 Protobuf 生成代码，后续所有阶段都无法开始。
- 没有 Muduo 时，服务端网络阶段不能验收。
- 没有 ZooKeeper C 客户端开发库时，`zookeeper_mt` 链接会失败。
- 没有运行中的 ZooKeeper 服务时，注册与发现阶段会一直等待或失败。
- 没有 Linux 环境时，POSIX 头文件和库路径会成为额外变量。

## 5. 学习节奏建议

| 阶段 | 建议投入 |
| --- | --- |
| 0 至 2 | 0.5 至 1 天 |
| 3 至 6 | 2 至 3 天 |
| 7 至 9 | 1 至 2 天 |
| 10 至 12 | 2 至 3 天 |
| 13 | 1 天 |

这不是硬性工期，而是帮助判断自己是否在某个无关细节上停留过久。
