# 阶段 0：标准环境与参考快照

## 1. 本阶段目标

本阶段只做三件事：

1. 固定 Linux 构建环境和依赖。
2. 获取并固定 Krpc 参考快照。
3. 建立可验收的项目目录。

本阶段不编写 RPC 代码，不修改 Krpc 源码，不提前生成 Protobuf 文件。

## 2. 为什么先在 Linux 做验收

Krpc 使用 POSIX API、Muduo 和 ZooKeeper C 客户端。标准构建命令依赖：

```text
unistd.h
arpa/inet.h
muduo_net
muduo_base
zookeeper_mt
```

Windows 原生环境即使能完成部分编译，也无法直接证明 Linux 依赖齐全。因此 Windows 只做预备检查，Linux 才做阶段 0 最终验收。

## 3. 安装依赖

在 Ubuntu 22.04/24.04 执行：

```bash
sudo apt update
sudo apt install -y \
  build-essential cmake git netcat-openbsd \
  protobuf-compiler libprotobuf-dev \
  libgoogle-glog-dev \
  libzookeeper-mt-dev zookeeperd \
  libmuduo-dev
```

启动 ZooKeeper：

```bash
sudo systemctl enable --now zookeeper
```

如果系统服务名不是 `zookeeper`，先执行：

```bash
systemctl list-unit-files | grep -i zookeeper
```

然后使用实际服务名启动。

## 4. 获取固定参考快照

在项目根目录执行：

```bash
git clone https://github.com/youngyangyang04/Krpc.git Krpc-reference
git -C Krpc-reference fetch origin
git -C Krpc-reference checkout 1f1df522083f525025ad3c886c5d9a49d93a5b7e
```

验证：

```bash
git -C Krpc-reference remote get-url origin
git -C Krpc-reference rev-parse HEAD
```

预期：

```text
https://github.com/youngyangyang04/Krpc.git
1f1df522083f525025ad3c886c5d9a49d93a5b7e
```

## 5. 项目目录

阶段 0 完成后，根目录至少包含：

```text
LoomRPC/
├── .git/
├── docs/
├── scripts/
├── Krpc-reference/
├── bin/
├── example/
├── src/
└── tests/
```

目录职责：

| 目录 | 用途 |
| --- | --- |
| `docs/` | 设计、路线、阶段记录 |
| `scripts/` | 环境检查和辅助脚本 |
| `Krpc-reference/` | 固定版本的只读参考源码 |
| `bin/` | 配置文件及构建后的可执行文件 |
| `example/` | 客户端、服务端、Protobuf 示例 |
| `src/` | RPC 框架核心代码 |
| `tests/` | 分阶段验收程序 |

## 6. 运行环境检查

Linux：

```bash
chmod +x scripts/check-stage0.sh
./scripts/check-stage0.sh
```

正常结果：

```text
[PASS] command found: g++
[PASS] command found: cmake
[PASS] command found: protoc
[PASS] command found: git
[PASS] command found: bash
[PASS] command found: nc
[PASS] library found: muduo_net
[PASS] library found: muduo_base
[PASS] library found: zookeeper_mt
[PASS] library found: protobuf
[PASS] library found: glog
[PASS] ZooKeeper returned imok
[PASS] reference origin matches https://github.com/youngyangyang04/Krpc.git
[PASS] reference commit matches 1f1df522083f525025ad3c886c5d9a49d93a5b7e
[RESULT] PASS
```

Windows 预备检查：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check-stage0.ps1
```

Windows 检查通过只表示本机工具可用，不能代替 Linux 验收。

## 7. 手工验收命令

Linux 上逐项执行：

```bash
cmake --version
g++ --version
protoc --version
ldconfig -p | grep -E 'muduo|zookeeper|protobuf|glog'
printf 'ruok' | nc -w 2 127.0.0.1 2181
git -C Krpc-reference rev-parse HEAD
```

`nc` 的最后输出应为：

```text
imok
```

## 8. 必须通过项

- 六个必需命令均可执行：`g++`、`cmake`、`protoc`、`git`、`bash`、`nc`。
- `muduo_net`、`muduo_base`、`zookeeper_mt`、`protobuf`、`glog` 均可被 `ldconfig` 找到。
- ZooKeeper 健康检查返回 `imok`。
- `Krpc-reference` 的来源是 Krpc 官方仓库。
- `Krpc-reference` 的提交固定为标准快照。
- 项目目录中已建立 `bin/`、`example/`、`src/`、`tests/`。

## 9. 观察项

记录以下结果，便于后续排查环境差异：

```bash
uname -a
cmake --version | head -n 1
g++ --version | head -n 1
protoc --version
ldconfig -p | grep -E 'muduo|zookeeper|protobuf|glog'
```

## 10. 常见失败

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| `libmuduo_net` 缺失 | 未安装 `libmuduo-dev` | 重新安装并检查发行版仓库 |
| `libzookeeper_mt` 缺失 | 未安装 `libzookeeper-mt-dev` | 安装开发包，不只安装服务端 |
| `nc: command not found` | 未安装 netcat | 安装 `netcat-openbsd` |
| `ruok` 无响应 | ZooKeeper 未启动 | 检查 systemd 服务和 2181 端口 |
| 参考目录存在但提交不对 | 分支被更新或本地有误 | fetch 后切换到固定提交 |
| Windows 找不到 `nc` | Windows 预检查不要求 `nc` | 以 Linux 验收结果为准 |

## 11. 本阶段明确不做什么

- 不编写 `LoomConfig`、`LoomProvider` 或 `LoomChannel`。
- 不生成 Protobuf C++ 文件。
- 不修改参考仓库源码。
- 不要求 RPC 服务已经可以启动。

## 12. 阶段记录

复制以下模板并填写：

```text
阶段：0
日期：
环境：Ubuntu 版本 / 编译器 / Protobuf 版本
参考提交：1f1df522083f525025ad3c886c5d9a49d93a5b7e
执行命令：./scripts/check-stage0.sh
实际输出：
结论：通过 / 不通过
遗留问题：
```

阶段 0 通过后，才能进入 `docs/roadmap.md` 的阶段 1。
