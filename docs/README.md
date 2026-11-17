# LoomRPC 学习与实现文档

## 项目定位

本项目以 [youngyangyang04/Krpc](https://github.com/youngyangyang04/Krpc) 的公开源码为实现标准，逐阶段学习并复现一个 C++ RPC 框架。

目标不是另造一套架构，而是做到：

- 目录结构、类名、协议和调用链与 Krpc 对齐。
- 理解每个模块为什么存在，以及它解决什么问题。
- 每阶段都有可执行的验收结果。
- 先跑通最小闭环，再增加线程池、连接池、一致性哈希等性能模块。

本仓库是学习实现，不包含知识星球内部文档。公开教程中的未公开部分不作实现依据。

## 标准基线

| 项目 | 基线 |
| --- | --- |
| 参考仓库 | `https://github.com/youngyangyang04/Krpc` |
| 参考分支 | `main` |
| 核对提交 | `1f1df522083f525025ad3c886c5d9a49d93a5b7e` |
| 语言标准 | C++14 |
| 构建系统 | CMake |
| RPC 描述与序列化 | Protobuf |
| 网络库 | Muduo |
| 注册中心 | ZooKeeper |
| 日志 | glog |
| 标准运行环境 | Linux（Ubuntu 22.04/24.04 或同类环境） |

最后核对日期：2026-11-16。

## 文档导航

| 文档 | 内容 |
| --- | --- |
| [requirements.md](requirements.md) | 学习目标、角色假设、范围、代码与讲解方式、禁止事项 |
| [source-baseline.md](source-baseline.md) | Krpc 源码模块、关键协议、依赖、已知边界 |
| [architecture.md](architecture.md) | 控制面/数据面、模块关系、调用时序、目录规划 |
| [roadmap.md](roadmap.md) | 14 个阶段的实施顺序、产出物和依赖关系 |
| [acceptance.md](acceptance.md) | 每阶段验收项、命令、通过条件和最终验收门槛 |
| [stage-0.md](stage-0.md) | 第 0 阶段的环境安装、固定快照和执行步骤 |
| [stage-1.md](stage-1.md) | 第 1 阶段的 Protobuf 契约、生成代码和验收步骤 |
| [acceptance-record.md](acceptance-record.md) | 各阶段的实际验收结果 |

## 项目结构

```text
LoomRPC/
├── bin/                  构建后的可执行文件
├── cmake/                依赖查找和构建辅助模块
├── config/               运行配置文件
├── docs/                 设计、路线和验收文档
├── example/
│   ├── caller/           客户端示例
│   └── callee/           服务端示例
├── generated/            Protobuf 生成代码
├── Krpc-reference/       固定版本的 Krpc 只读参考
├── lib/                  预编译第三方依赖
├── proto/                Protobuf 契约源文件
├── scripts/              依赖、生成、结构和验收脚本
├── src/
│   └── include/          框架公共头文件与协议
├── tests/                各阶段测试
└── vendor/               需要源码编译的第三方项目
```

`docs/` 本身也是受验收对象。修改文档后按 `acceptance.md` 第 17 节检查链接、阶段编号和 Mermaid 代码块。

## 推荐阅读顺序

1. 先读 `requirements.md`，确认学习方式和边界。
2. 再读 `architecture.md`，建立模块整体印象。
3. 读 `source-baseline.md`，理解 Krpc 的真实实现。
4. 按 `roadmap.md` 逐阶段开发。
5. 每完成一个阶段，立即执行 `acceptance.md` 中对应的验收项。

## 进度记录方式

每个阶段完成后，在该阶段的验收记录中填写：

```text
阶段编号：
完成日期：
提交：
执行命令：
实际结果：
遗留问题：
```

只有同一阶段的所有“必须通过”验收项全部通过，才允许进入下一阶段。
