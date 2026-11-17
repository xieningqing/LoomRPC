# 初始要求与学习约束

## 1. 项目目标

以 Krpc 为唯一核心参考，完成一个可运行、可解释、可验证的 C++ RPC 框架学习项目。

完成后的能力目标：

- 能说明一次 RPC 从 Stub 调用到服务端业务执行的完整路径。
- 能独立编写 `.proto` 服务，生成 Stub 和 Service 基类。
- 能解释 TCP 粘包、半包和长度前缀分帧。
- 能使用 Muduo 接收连接、拆包和发送响应。
- 能使用 ZooKeeper 注册实例并感知节点变化。
- 能解释一致性哈希如何选择节点。
- 能通过压测和日志判断吞吐量、失败率和连接复用效果。

## 2. 协作方式

学习者负责项目的核心实现和文件落地。助手只负责：

- 搭建可直接使用的项目结构、依赖和构建入口。
- 在回答中给出完整代码、关键解释和必要注释。
- 给出执行命令、验收方法和问题定位。

助手默认不把核心实现代码直接写入项目文件。除非学习者明确要求修改文件，
否则核心代码只出现在回答中，由学习者自行创建和实现。

每个阶段采用以下固定结构：

```text
阶段目标
前置条件
目录与文件
完整代码
代码解释
构建命令
运行命令
验收标准
常见错误
本阶段不做
```

## 3. 参考 Krpc，使用 Loom 命名

本项目参考 Krpc 的结构和调用链，但项目有自己的命名空间和类名：

- 框架类使用 `LoomConfig`、`LoomApplication`、`LoomChannel`、`LoomProvider`、`LoomController`。
- 协议源文件使用 `proto/rpc_header.proto`，协议类型使用 `LoomRpcHeader`。
- 示例服务使用 `proto/user.proto` 中的 `UserServiceRpc`。
- ZooKeeper 路径使用 `/<service_name>/<ip:port>`。
- 示例入口使用 `example/caller/LoomClient.cc` 和 `example/callee/LoomServer.cc`。
- 构建目标使用 `loom_core`、`server`、`client`。

参考仓库 `Krpc-reference/` 保留原始类名和文件名，只用于阅读对照。

## 4. 分阶段实现原则

- 先语义，后网络。
- 先单服务，后注册中心和多实例。
- 先短连接闭环，后长连接池。
- 先固定节点，后一致性哈希。
- 先功能正确，后性能优化。
- 不为了“看起来完整”提前加入熔断、重试、异步 Future 等未在基线中实现的模块。

## 5. 代码约束

- 默认使用 C++14。
- 公共头文件放在 `src/include/`。
- 协议定义使用 `.proto`，不手写与 Protobuf 等价的序列化格式。
- 网络协议使用明确长度字段，禁止依赖 TCP 消息边界。
- 不得吞掉错误。失败要写入 `LoomController` 或输出明确日志。
- 动态分配的对象必须有明确所有权和释放路径。
- 多线程共享的数据必须有同步策略。
- 每个阶段的新增代码必须能独立构建。

## 6. 必须明确区分的基线边界

以下内容不是 Krpc 当前快照的完整能力，不能宣称为“基线已实现”：

- 客户端完整超时控制。
- 自动重试策略。
- 熔断器。
- 健康检查协议。
- TLS。
- 异步 Future 风格接口。

它们可以作为后续增强项，但不能阻塞基础阶段验收。

## 7. 环境要求

标准环境为 Linux。推荐 Ubuntu 22.04/24.04。

基础软件：

```bash
sudo apt update
sudo apt install -y \
  build-essential cmake git \
  protobuf-compiler libprotobuf-dev \
  libgoogle-glog-dev \
  libzookeeper-mt-dev zookeeperd \
  libmuduo-dev
```

环境检查：

```bash
cmake --version
g++ --version
protoc --version
ldconfig -p | grep -E 'muduo|zookeeper|protobuf|glog'
```

ZooKeeper 检查：

```bash
sudo systemctl enable --now zookeeper
sudo systemctl status zookeeper
printf 'ruok' | nc 127.0.0.1 2181
```

`nc` 的输出应为 `imok`。

当前 Windows 机器可以作为 Protobuf 和本地 RPC 语义层的学习环境，但 Muduo、ZooKeeper C 客户端和 POSIX Socket 阶段推荐在 Linux 完成。

当前 Windows 第一阶段统一使用的依赖：

```text
E:\project\cpp\third_party\protoc  Protobuf 3.21.9 Debug
D:\soft\anaconda\Library           glog（后续日志阶段使用）
D:\soft\apache-zookeeper-3.8.4-bin  ZooKeeper 服务端和 Java 客户端
D:\soft\visual studio\community     MSVC 2022
```

Windows 第一阶段必须使用 MSVC 构建。`third_party/protoc` 中的
`libprotobufd.lib` 是 MSVC Debug 库，不能与 MinGW 生成代码混用。

当前 Windows 仍缺：

```text
Muduo C++ 库
ZooKeeper C 客户端开发库
POSIX Socket 构建环境
```

第三方依赖放置规则：

- 系统包安装的 Protobuf、glog、Muduo、ZooKeeper C client 不复制进仓库。
- 只有必须随 Windows 包分发的预编译库才放 `lib/windows/x64/`。
- 需要从源码编译的第三方项目才放 `vendor/`。
- `Krpc-reference/` 只用于阅读和对照，不参与本项目构建。

## 8. 源码获取

```bash
git clone https://github.com/youngyangyang04/Krpc.git Krpc-reference
cd Krpc-reference
git checkout 1f1df522083f525025ad3c886c5d9a49d93a5b7e
```

参考仓库只用于对照，本项目自己的实现放在 `LoomRPC` 工作区。

## 9. 阶段交付规则

- 一个阶段只交付该阶段需要的最小代码。
- 代码必须附必要注释，解释设计原因，不复述语法。
- 每阶段结束后更新验收记录。
- 验收失败时修复本阶段问题，不通过跳过验收进入下一阶段。
- 与参考源码不同之处必须能说明原因。

## 10. 最终成功标准

满足以下条件才算完成：

- `server` 和 `client` 能从干净构建目录编译成功。
- 服务端注册临时节点，客户端通过 ZooKeeper 发现实例。
- `UserServiceRpc.Login` 能端到端返回正确业务字段。
- 两个服务实例均可被调用。
- 服务实例退出后，客户端路由不再使用失效节点。
- 人工拆分 TCP 数据仍能正确解析。
- 压测不崩溃、不泄漏 fd、不出现响应串包。
- 每阶段验收记录完整。
