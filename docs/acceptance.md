# 阶段验收标准

## 1. 验收规则

每个阶段包含以下项目：

- `必须通过`：不通过不得进入下一阶段。
- `观察项`：记录结果，用于理解实现。
- `不在范围`：本阶段明确不验证的功能。

验收记录模板：

```text
阶段：
日期：
提交：
环境：
执行命令：
实际输出：
结论：通过 / 不通过
遗留问题：
```

## 2. 阶段 0：环境与基线

必须通过：

```bash
cmake --version
g++ --version
protoc --version
ldconfig -p | grep -E 'muduo|zookeeper|protobuf|glog'
printf 'ruok' | nc 127.0.0.1 2181
```

通过条件：

- 四个构建工具均可执行。
- `ldconfig` 能列出 `muduo_net`、`muduo_base`、`zookeeper_mt`、`protobuf`、`glog`。
- ZooKeeper 健康检查返回 `imok`。

观察项：

- 记录编译器、Protobuf 和依赖库版本。
- 记录参考仓库提交号。

不在范围：

- 不要求项目源码已编译。

## 3. 阶段 1：Protobuf 契约

必须通过：

```bash
protoc --proto_path=proto --cpp_out=generated/loom proto/rpc_header.proto
protoc --proto_path=proto --cpp_out=generated/example proto/user.proto
```

通过条件：

- 生成 `generated/example/user.pb.h`、`generated/example/user.pb.cc`、`generated/loom/rpc_header.pb.h`、`generated/loom/rpc_header.pb.cc`。
- C++ 代码中存在 `Kuser::UserServiceRpc` 和 `Kuser::UserServiceRpc_Stub`。
- 编译生成文件成功。

观察项：

- 检查 `UserServiceRpc` 的虚函数签名。
- 检查 Stub 构造参数。

不在范围：

- 不要求网络调用。

## 4. 阶段 2：配置与基础类

必须通过：

```bash
cmake -S . -B build
cmake --build build -j
./bin/config_test -i bin/test.conf
```

测试至少覆盖：

- 读取 `rpcserverip`。
- 读取 `rpcserverport`。
- 读取 `zookeeperip`。
- 读取 `zookeeperport`。
- 文件不存在时返回非零退出码并输出明确错误。
- `LoomController::SetFailed` 后 `Failed()` 为真，`ErrorText()` 与设置内容一致。

通过条件：

- 输出值等于配置文件内容。
- 缺失文件不会静默成功。
- `config_test`、`server`、`client` 均完成构建。

## 5. 阶段 3：服务注册表

必须通过：

- 发布 `UserService` 后输出服务名 `UserServiceRpc`。
- 输出方法 `Login` 和 `Register`。
- `service_map["UserServiceRpc"]` 可找到两个 `MethodDescriptor`。

通过条件：

- 两个方法名均存在。
- 未知服务和未知方法查询返回空。

## 6. 阶段 4：Muduo 服务端骨架

必须通过：

```bash
./bin/server -i bin/test.conf
```

另一终端：

```bash
nc -vz 127.0.0.1 8000
```

通过条件：

- 服务端启动后持续运行。
- TCP 连接成功。
- 连接和断开回调均被触发。
- 退出时没有崩溃。

不在范围：

- 尚不要求解析 RPC 请求。

## 7. 阶段 5：协议与分帧

必须通过：

- 构造一个完整请求帧并解析成功。
- 把帧拆成 1 字节一段发送，解析结果不变。
- 一次发送两个请求帧，得到两个解析结果。
- 只发送总长度的一半时，解析器等待，不消费半个参数。
- 声明超过上限的长度时，解析器拒绝并返回错误。

通过条件：

- 三次运行得到相同的服务名、方法名和参数。
- 不出现越界读取。
- 不出现无限循环。

## 8. 阶段 6：服务端执行闭环

必须通过：

- 客户端发送 `Login`。
- 服务端调用 `UserService::Login`。
- 业务返回 `errcode=0`、`success=true`。
- 客户端收到与请求对应的响应。

通过条件：

- 连续 100 次单线程请求全部成功。
- 日志中请求与响应数量一致。
- 退出后无未释放的请求或响应对象。

## 9. 阶段 7：ZooKeeper 客户端

必须通过：

```bash
./bin/zk_test
```

另一终端：

```bash
./bin/zkCli.sh -server 127.0.0.1:2181
ls /
get /UserServiceRpc/127.0.0.1:8000
```

通过条件：

- 父节点存在。
- 临时子节点数据等于 `127.0.0.1:8000`。
- 测试进程退出后子节点自动消失。

## 10. 阶段 8：服务注册

必须通过：

```bash
./bin/server -i bin/test.conf
```

另一终端：

```bash
./bin/zkCli.sh -server 127.0.0.1:2181
ls /UserServiceRpc
```

通过条件：

- 服务端启动后出现对应子节点。
- 停止服务端后子节点消失。
- 重复启动不会因父节点已存在而失败。

## 11. 阶段 9：服务发现

必须通过：

- 启动两个服务实例，分别使用 8000 和 8001 端口。
- 客户端首次查询得到两个地址。
- 停止 8001 实例。
- Watcher 触发后，缓存只保留 8000。

通过条件：

- 节点列表与 ZooKeeper 的 `ls` 结果一致。
- 停止实例后 5 秒内缓存更新。
- 不继续选择已下线地址。

## 12. 阶段 10：固定地址端到端调用

必须通过：

```bash
./bin/server -i bin/test.conf
./bin/client -i bin/test.conf
```

通过条件：

- 客户端输出 Login 成功。
- 响应字段 `success=true`。
- Controller 未报错。
- 修改请求字段后，服务端日志中看到相同值。

## 13. 阶段 11：发现、哈希与多实例

必须通过：

- 启动两个 `UserServiceRpc` 实例。
- 使用至少 1000 个不同路由 key 查询目标。
- 两个实例均收到请求。
- 停止一个实例后，新请求只发往存活实例。

通过条件：

- 哈希选择结果稳定。
- 相同 key 在节点集合不变时选择相同实例。
- 节点下线后不出现持续连接失败。

## 14. 阶段 12：连接池与并发

必须通过：

```bash
./bin/client -i bin/test.conf
```

测试规模至少：

- 20 个线程。
- 每线程 500 个请求。
- 总计 10000 个请求。

通过条件：

- 成功率 100%。
- 无崩溃。
- 无响应串包。
- 连接数不随请求数线性增长。
- 压测前后 `/proc/<pid>/fd` 中 fd 数量稳定在合理范围。
- 记录 QPS、成功数、失败数和总耗时。

观察项：

- 与短连接版本比较 QPS。
- 记录 P50/P99 延迟，如测试程序支持统计。

## 15. 阶段 13：最终回归

必须通过：

- 从空 `build/` 目录完成 CMake 配置和构建。
- 启动 ZooKeeper、两个服务实例和客户端。
- 完成 10000 次并发请求。
- 人工拆分请求帧仍能成功调用。
- 源码对照无未说明的架构差异。

通过条件：

- 构建命令退出码为 0。
- 所有请求均有明确成功或失败结果。
- 服务端停止后临时节点被清理。
- 文档中的验收记录完整。

## 16. 最终完成门槛

以下任一项失败，项目不视为完成：

- 依赖无法从干净环境安装。
- 服务端不能注册实例。
- 客户端不能发现实例。
- 半包解析失败。
- 多实例无法正确路由。
- 并发压测出现崩溃、串包或明显 fd 泄漏。
- 无法解释核心调用链。

## 17. 文档验收

每次修改 `docs/` 后必须通过：

```bash
test -f docs/README.md
test -f docs/requirements.md
test -f docs/source-baseline.md
test -f docs/architecture.md
test -f docs/roadmap.md
test -f docs/acceptance.md
git diff --check
```

通过条件：

- 六份文档全部存在。
- `git diff --check` 无空白错误。
- `README.md` 中的文档导航链接均可打开。
- `roadmap.md` 的阶段 0 至 13 与本文档标题一一对应。
- `architecture.md` 中的 Mermaid 代码块成对闭合。
