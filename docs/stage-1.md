# 阶段 1：Protobuf 契约

## 1. 本阶段目标

只完成 RPC 的数据契约：

- 定义 RPC 元数据 `LoomRpcHeader`。
- 定义 `UserServiceRpc` 及其 `Login`、`Register` 方法。
- 使用 Protobuf 生成 C++ 类型。
- 验证生成的类型、字段和方法描述符。

本阶段不实现客户端、服务端、配置、Muduo 或 ZooKeeper。

## 2. 目标文件结构

```text
proto/rpc_header.proto             RPC 元数据
proto/user.proto                   示例业务服务
generated/loom/rpc_header.pb.h/.cc 生成文件
generated/example/user.pb.h/.cc    生成文件
src/CMakeLists.txt                 框架库构建入口
example/CMakeLists.txt             示例构建入口
CMakeLists.txt                     项目总构建入口
```

## 3. 生成代码

Windows：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\generate-proto.ps1
```

手写等价命令（明确使用本地 3.21.9，避免调用 PATH 中的 Anaconda 版本）：

```powershell
New-Item -ItemType Directory -Force generated/loom, generated/example | Out-Null
& ../third_party/protoc/bin/protoc.exe --proto_path=proto --cpp_out=generated/loom proto/rpc_header.proto
& ../third_party/protoc/bin/protoc.exe --proto_path=proto --cpp_out=generated/example proto/user.proto
```

Linux：

```bash
protoc --proto_path=proto --cpp_out=generated/loom proto/rpc_header.proto
protoc --proto_path=proto --cpp_out=generated/example proto/user.proto
```

生成结果：

```text
generated/loom/rpc_header.pb.h
generated/loom/rpc_header.pb.cc
generated/example/user.pb.h
generated/example/user.pb.cc
```

## 4. 必须理解的概念

`LoomRpcHeader` 描述一次调用需要去哪里：

```text
service_name  服务名
method_name   方法名
args_size     请求参数字节数
```

`user.proto` 中的 `option cc_generic_services = true;` 会生成：

```text
Kuser::UserServiceRpc
Kuser::UserServiceRpc_Stub
```

`UserServiceRpc` 是服务端业务类继承的基类；`UserServiceRpc_Stub` 是客户端调用代理。两者都依赖 `LoomChannel` 和 `LoomController` 的后续实现。

## 5. 构建与验收

项目文件创建完成以后，Windows 第一阶段使用 MSVC 2022 x64、Debug 配置，
并统一使用 `E:\project\cpp\third_party\protoc` 中的 Protobuf 3.21.9。

执行顺序：

CMake 已跟踪两个 `.proto` 文件，构建时会自动生成缺失或过期的 `.pb.h/.pb.cc`：

```powershell
& 'C:/Program Files/CMake/bin/cmake.exe' --preset msvc-debug
& 'C:/Program Files/CMake/bin/cmake.exe' --build --preset msvc-debug
& ./bin/Debug/proto_contract_test.exe
```

VS Code 使用 `CMakePresets.json` 中的 `msvc-debug` 预设和 `build/msvc` 目录。
先执行 `Developer: Reload Window`，再执行 `CMake: 选择配置预设`
（`CMake: Select Configure Preset`），选择 `LoomRPC - MSVC 2022 x64`。
执行 `CMake: Configure` 后，扩展通常会自动选中配套的 Debug 生成预设。
如需手动选择，运行 `CMake: 选择生成预设`（`CMake: Select Build Preset`），
选择 `msvc-debug`，再执行 `CMake: Build`。中文版将 Build Preset 翻译为“生成预设”。
日志中的 `[main] 正在生成文件夹: .../build/msvc` 是开始构建提示；
是否成功以随后的编译输出和进程退出码为准。预设模式无需选择 Kit。
工作区固定使用 `C:/Program Files/CMake/bin/cmake.exe`，并关闭 CMake Tools 的
Visual Studio 开发环境注入，由 Visual Studio 生成器定位工具链，避免工具包环境中的
`Path` 空字符导致扩展启动失败。当前 Protobuf 的 MSVC `.lib` 需要 MSVC 编译器。
编辑器使用 clangd 提供 C++ 补全与诊断，MSVC 负责实际构建。
工作区已配置本机 Qt Creator 自带的
`D:/soft/Qt/Tools/QtCreator/bin/clang/bin/clangd.exe`（21.1.2）；
需要安装 `llvm-vs-code-extensions.vscode-clangd` 扩展。更换机器时更新该路径。
CMake 配置时通过 `cmake/LoomClangd.cmake` 为当前两个目标生成
`build/msvc/clangd/Debug/compile_commands.json`，其中包含项目的 MSVC、Windows SDK、
Protobuf 路径和宏定义。重新生成后执行 `Developer: Reload Window` 激活语言服务。

cpptools 对 `port_def.inc → port_undef.inc → port_def.inc` 的宏重复定义存在
[已确认的分片解析缺陷](https://github.com/microsoft/vscode-cpptools/issues/14116)。
本工作区关闭 cpptools IntelliSense，诊断由 clangd 接管；C/C++ 扩展仍可用于调试。
`PROTOBUF_NAMESPACE_OPEN` 等宏由 Protobuf 的 `port_def.inc` 提供，不能在生成头文件中手动替换。
如曾临时编辑生成头文件，请先关闭其未保存的编辑缓冲，再运行生成脚本恢复原始输出。

## 6. 验收测试检查什么

阶段验收时，学习者可以用临时测试程序检查：

1. `RpcHeader` 的三个字段可以写入、序列化、反序列化。
2. `UserServiceRpc` 描述符名称为 `UserServiceRpc`。
3. 服务恰好有两个方法。
4. `Login` 的输入输出类型正确。
5. `Register` 的输入输出类型正确。
6. `LoginResponse` 的嵌套结果、错误码和成功字段可正确往返。

## 7. 必须通过项

- 两个 `.proto` 文件存在。
- 四个生成的 `.pb.h/.pb.cc` 文件存在。
- CMake 配置成功。
- 测试目标构建成功。
- `proto_contract_test` 退出码为 0。
- 输出包含 `proto contract test passed`。

## 8. 常见错误

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| `protoc: command not found` | 未安装 Protobuf 编译器 | 安装 `protobuf-compiler` |
| 找不到 `google/protobuf` 头文件 | 缺少开发包 | 安装 `libprotobuf-dev` |
| `cc_generic_services` 未生成 Stub | `.proto` 漏掉选项 | 检查 `option cc_generic_services = true;` |
| CMake 找不到 `Protobuf` | 未设置 Protobuf 安装路径 | 设置 `Protobuf_DIR` 或 `CMAKE_PREFIX_PATH` |
| 链接错误 | 生成文件未加入目标 | 检查 `CMakeLists.txt` 中的 `.pb.cc` |

## 9. 本阶段不做

- 不链接 Muduo。
- 不链接 ZooKeeper。
- 不实现 `LoomChannel::CallMethod`。
- 不实现 `LoomProvider::OnMessage`。
- 不启动网络服务。

## 10. 阶段记录

```text
阶段：1
日期：
环境：
参考提交：1f1df522083f525025ad3c886c5d9a49d93a5b7e
执行命令：
实际输出：
结论：
遗留问题：
```
