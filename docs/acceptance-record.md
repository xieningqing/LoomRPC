# 验收记录

本文件保存各阶段的实际验收结果，不替代 `acceptance.md` 中的通过条件。

## 阶段 0

```text
状态：Windows 预备检查通过；Linux 最终验收待执行
日期：2026-11-16
环境：Windows 10（预备检查）
参考提交：1f1df522083f525025ad3c886c5d9a49d93a5b7e
结论：Linux 环境验收待执行
```

### Windows 预备检查

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check-stage0.ps1
```

实际结果：

```text
[PASS] command found: cmake
[PASS] command found: g++
[PASS] command found: gcc
[PASS] command found: protoc
[PASS] command found: git
[PASS] command found: bash
[PASS] reference origin matches https://github.com/youngyangyang04/Krpc.git
[PASS] reference commit matches 1f1df522083f525025ad3c886c5d9a49d93a5b7e
[RESULT] PASS
```

已记录版本：

```text
CMake 3.31.10
MinGW g++ 15.2.0
libprotoc 3.20.3
Git 2.49.0.windows.1
```

注意：Windows 不需要、也没有通过 `libmuduo_net`、`libzookeeper_mt` 和 ZooKeeper `ruok` 检查。这些属于 Linux 最终验收。

### Linux 最终验收

待填写：

```text
Ubuntu 版本：
编译器：
Protobuf：
Muduo：
ZooKeeper：
执行命令：
实际输出：
结论：
遗留问题：
```

## 阶段 1

```text
状态：Windows 验收通过；Linux 验收待执行
日期：2026-11-16
参考提交：1f1df522083f525025ad3c886c5d9a49d93a5b7e
结论：Protobuf 契约在当前 Windows 环境通过
```

### Windows 契约验收

历史记录（当时由助手直接写入了实现文件，已按协作方式纠正）：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check-stage1.ps1
```

实际结果：

```text
proto contract test passed
[RESULT] PASS
```

已验证：

```text
RpcHeader 序列化与反序列化
UserServiceRpc 服务描述符
Login / Register 方法描述符
LoginResponse 嵌套字段与业务字段
CMake + MSVC + Protobuf 链接
```

当前仓库已撤销由助手写入的核心实现文件。项目结构验收脚本检查目录和契约文件位置，
不代替学习者完成 Protobuf 生成和构建。

### Linux 契约验收

待填写：

```text
Ubuntu 版本：
编译器：
Protobuf：
执行命令：
实际输出：
结论：
遗留问题：
```
