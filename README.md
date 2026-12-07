# LoomRPC

LoomRPC 是一个基于 C++14、Protobuf、Muduo 和 ZooKeeper 的学习型 RPC 框架。项目从协议契约、配置加载与服务注册逐步实现到 TCP 调用、服务发现、一致性哈希路由和连接池，并提供分阶段验收程序。

完整 RPC 链路以 **Linux / WSL Ubuntu 22.04** 为主要运行环境。Windows 工程保留了部分基础模块的构建配置，但网络实现使用 POSIX socket，完整构建建议在 WSL 中进行。

## 已实现的能力

- **协议与序列化**：Protobuf 消息与通用服务接口；请求帧包含总长度、头部长度、服务名、方法名和参数。
- **服务端**：通过 `LoomProvider::NotifyService` 注册业务服务，使用 Muduo 接收 TCP 请求并分发方法调用。
- **客户端**：`LoomChannel` 对接 Protobuf Stub，`LoomController` 保存调用错误。
- **帧解析**：增量解码，支持半包、粘包和异常长度检查。
- **服务发现**：ZooKeeper 注册服务实例，通过 Watcher 更新节点列表。
- **路由与连接复用**：一致性哈希选取节点；按节点维护连接池，每个节点最多 64 条连接，使用 MPMC 队列管理空闲连接。
- **验收程序**：协议、配置、帧编解码、一致性哈希、RPC、ZooKeeper、服务发现与并发测试。

## 目录结构

```text
LoomRPC/
├── src/                 # 框架实现，公共头文件位于 src/include/
├── proto/               # RPC 头部与示例业务协议
├── generated/           # protoc 生成代码，构建时可重新生成
├── tests/               # 单元验收程序、测试服务端与端到端客户端
├── config/test.conf     # 本地运行配置
├── bin/test.conf        # 早期验收脚本使用的配置
├── scripts/             # 依赖安装、代码生成与阶段验收脚本
├── docs/                # 需求、架构、路线与验收记录
├── CMakeLists.txt
└── CMakePresets.json
```

`build/`、`bin/` 下的编译产物和运行日志不提交；`bin/test.conf` 保留在版本控制中。

## 环境与依赖

推荐 Ubuntu 22.04、GCC 11、CMake 3.16 或更新版本。基础依赖：

```bash
sudo apt update
sudo apt install -y build-essential cmake git netcat-openbsd \
  protobuf-compiler libprotobuf-dev libgoogle-glog-dev
```

完整 TCP 服务端还需要 Muduo 的头文件、`muduo_net` 和 `muduo_base` 库。若软件源提供 `libmuduo-dev`，可安装该包；否则可从上游源码构建安装：

```bash
sudo apt install -y libboost-dev
git clone https://github.com/chenshuo/muduo.git ../muduo
cmake -S ../muduo -B ../muduo-build \
  -DCMAKE_BUILD_TYPE=Release -DMUDUO_BUILD_EXAMPLES=OFF
cmake --build ../muduo-build -j4
sudo cmake --install ../muduo-build
sudo ldconfig
```

ZooKeeper 功能需要：

```bash
sudo apt install -y libzookeeper-mt-dev zookeeperd
sudo service zookeeper start
nc -z 127.0.0.1 2181
```

已启用 systemd 的 WSL 也可使用 `sudo systemctl start zookeeper`。`scripts/install-deps.sh` 提供一键安装参考，但它依赖软件源中的 `libmuduo-dev` 和 systemd；不满足这两个条件时请使用以上分步安装方式。

## 获取与构建

建议将仓库放在 WSL 自己的 Linux 文件系统，例如 `~/src/LoomRPC`：

```bash
mkdir -p ~/src
cd ~/src
git clone https://github.com/xieningqing/LoomRPC.git
cd LoomRPC
```

基础构建默认关闭 Muduo 和 ZooKeeper，可用于配置、协议与帧编解码等模块：

```bash
cmake -S . -B build/basic -DCMAKE_BUILD_TYPE=Debug
cmake --build build/basic -j4
```

完整构建：

```bash
cmake -S . -B build/full -DCMAKE_BUILD_TYPE=Debug \
  -DLOOM_ENABLE_MUDUO=ON -DLOOM_ENABLE_ZOOKEEPER=ON
cmake --build build/full -j4
```

| CMake 选项 | 默认值 | 作用 |
| --- | --- | --- |
| `LOOM_ENABLE_MUDUO` | `OFF` | 启用 Muduo TCP 服务端及相关端到端程序 |
| `LOOM_ENABLE_ZOOKEEPER` | `OFF` | 启用 ZooKeeper 注册、发现及相关测试 |

可执行程序输出到 `bin/`。生成代码必须与本机 Protobuf 头文件和库版本匹配；切换 Windows / Linux 或 Protobuf 版本后，应先显式重新生成：

```bash
protoc --proto_path=proto --cpp_out=generated/loom proto/rpc_header.proto
protoc --proto_path=proto --cpp_out=generated/example proto/user.proto
```

不要复用从其他路径或系统复制过来的 CMake 缓存；改用新的构建目录。不同构建配置会共用 `bin/` 输出目录，请依次构建和运行，避免互相覆盖测试程序。

## 配置

程序通过 `-i <配置文件>` 加载键值配置；支持空行和以 `#` 开头的整行注释。`config/test.conf` 的默认内容为：

```ini
rpcserverip=127.0.0.1
rpcserverport=8000
zookeeperip=127.0.0.1
zookeeperport=2181
```

| 配置项 | 含义 |
| --- | --- |
| `rpcserverip` | 服务端监听 / 固定地址调用使用的 IPv4 地址 |
| `rpcserverport` | RPC TCP 端口 |
| `zookeeperip` | ZooKeeper 地址 |
| `zookeeperport` | ZooKeeper 端口 |

测试默认使用本机端口 `8000` 和 `2181`。修改早期验收配置时，注意同步 `bin/test.conf`；部分测试客户端使用固定的本机地址和端口。

## 运行示例

先构建仅启用 Muduo 的版本，以验证不依赖 ZooKeeper 的直接 TCP 链路：

```bash
cmake -S . -B build/direct -DCMAKE_BUILD_TYPE=Debug \
  -DLOOM_ENABLE_MUDUO=ON -DLOOM_ENABLE_ZOOKEEPER=OFF
cmake --build build/direct -j4
./bin/provider_server -i config/test.conf
```

在另一个 WSL 终端进入同一仓库：

```bash
./bin/rpc_e2e_test
```

成功时输出 `stage 6 rpc e2e passed`。结束服务端使用 `Ctrl+C`。示例 `Login` / `Register` 业务固定返回成功，仅用于验证调用链，不包含真实账号认证逻辑。

启用 ZooKeeper 时，先启动 ZooKeeper，再按“完整构建”重新构建并启动 `provider_server`，随后可运行：

```bash
./bin/service_discovery_test -i config/test.conf
./bin/discovery_e2e_test -i config/test.conf
```

服务发现测试要求存在已注册的服务实例。仅运行发现客户端不能证明故障切换成功；故障切换需要部署多个实例，并在测试过程中主动停止其中一个实例。

## 测试与验收

构建后可直接执行基础验收：

```bash
./bin/proto_contract_test
./bin/config_test -i config/test.conf
./bin/frame_codec_test
./bin/consistent_hash_test
```

自动启动并清理测试服务端的 RPC 验收，以及 ZooKeeper 客户端验收：

```bash
LOOM_BUILD_ROOT="$PWD/build/verify-stage6" bash scripts/check-stage6.sh
LOOM_BUILD_ROOT="$PWD/build/verify-stage7" bash scripts/check-stage7.sh
```

`LOOM_BUILD_ROOT` 仅用于这两个脚本，可避开迁移前的旧缓存。阶段 7 要求 ZooKeeper 已在 `127.0.0.1:2181` 运行。脚本会重新构建对应配置并覆盖 `bin/` 中相应程序。

连接池并发验收：

```bash
bash scripts/check-stage12.sh
```

该脚本构建不启用 ZooKeeper 的 TCP 链路，启动测试服务端，校验 10,000 次请求成功及连接数上限，并输出文件描述符观测结果。运行前应确保 `8000` 端口空闲，且 `build/stage12` 未使用其他源码路径生成。

项目目前通过独立程序和脚本验收，尚未统一注册到 CTest。性能输出是当前环境的测量结果，不代表通用性能承诺。

本次 Ubuntu 22.04 检查通过：Muduo + ZooKeeper 完整构建、协议契约、配置与 Controller、帧编解码、一致性哈希、阶段 6 RPC 和阶段 7 ZooKeeper 验收。服务发现故障切换及阶段 12 并发测试未在本次检查中重新运行。

## 开发与扩展

1. 在 `proto/` 定义业务消息和服务，并启用 `option cc_generic_services = true`。
2. 用本机 `protoc` 生成代码，确保与链接的 Protobuf 版本一致。
3. 实现生成的业务服务类，通过 `LoomProvider::NotifyService` 注册。
4. 客户端用 `LoomChannel` 创建生成的 Stub，通过 `LoomController` 检查错误。
5. 新增业务生成代码时，需要同步对应 CMake 目标的源码和头文件路径。

请求帧格式为 `[total_len:4][header_len:4][header][args]`，长度使用网络字节序；`total_len` 不包含自身的 4 字节。响应格式为 `[response_len:4][protobuf response]`。协议头定义见 `proto/rpc_header.proto`。

## 当前边界

本项目用于学习和功能验证。客户端调用为同步接口；尚未提供完整的生产级超时、重试、鉴权、TLS、链路追踪和持续集成保障。ZooKeeper 会话故障、复杂网络异常和长时间压力场景仍需进一步验收。

## 项目文档

- [文档索引](docs/README.md)
- [架构设计](docs/architecture.md)
- [需求与范围](docs/requirements.md)
- [阶段路线](docs/roadmap.md)
- [验收规范](docs/acceptance.md)
- [历史验收记录](docs/acceptance-record.md)

阶段文档记录了演进过程，实际能力以当前源码与可重复的测试结果为准。
