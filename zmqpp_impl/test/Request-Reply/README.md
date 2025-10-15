# ZeroMQ 请求-响应模式测试

本目录包含使用zmqpp_impl库原生API实现的ZeroMQ请求-响应模式的测试程序。

## 项目结构说明

目前项目已经分为两个主要的使用方式：

### 1. 直接使用头文件调用（原生API）
- 位于 `/home/forlinx/Work_BM/ZMqpp_Own/zmqpp_impl/` 目录
- 提供了自己实现的zmqpp库（`libzmqpp_impl_static.a`静态库）
- 包含各种ZeroMQ模式的测试实现，按照模式类型分类存放在不同文件夹中
- 适用于希望直接使用ZeroMQ核心功能的开发者

### 2. 使用SocketComm封装库
- 位于 `/home/forlinx/Work_BM/ZMqpp_Own/` 目录
- 基于自己实现的zmqpp库构建的高级封装
- 提供了更简单易用的API接口，支持同步/异步通信
- 适用于希望快速集成Socket通信功能的开发者

## SocketComm.hpp中的zmqpp引用说明

SocketComm.hpp中的 `#include "zmqpp/zmqpp.hpp"` 引用的是**自己项目内实现的zmqpp库**，而不是外部的ZeroMQ库。这一点可以从根目录的CMakeLists.txt配置中确认：

```cmake
# 使用项目内自己实现的zmqpp库
set(ZMQPP_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/zmqpp_impl/include")

# 检查zmqpp库是否存在
if(NOT EXISTS "${ZMQPP_INCLUDE_DIR}/zmqpp/zmqpp.hpp")
    message(FATAL_ERROR "未找到自己实现的zmqpp头文件，请确保zmqpp_impl目录已正确创建")
endif()
```

## 请求-响应模式测试程序

本目录下包含两个测试程序：

### 1. request_reply_server.cpp
- 服务器端程序，使用zmqpp的REP套接字类型
- 监听5555端口，接收客户端请求
- 根据请求内容执行不同操作并返回响应
- 支持的功能：回显消息、获取时间、执行简单计算、查看服务器状态等

### 2. request_reply_client.cpp
- 客户端程序，使用zmqpp的REQ套接字类型
- 连接到服务器的5555端口
- 提供交互式命令行界面，允许用户输入自定义请求
- 发送请求并接收服务器响应
- 支持随时退出测试

## 编译和运行方法

### 编译

1. 确保已完成项目的基本构建

```bash
cd /home/forlinx/Work_BM/ZMqpp_Own/build
cmake ..
make
```

2. 编译后的可执行文件位于：
   - 服务器程序：`build/zmqpp_impl/test_request_reply_native`
   - 客户端程序：`build/zmqpp_impl/test_request_reply_native_client`

### 运行测试

1. 首先启动服务器程序（在一个终端中）：

```bash
cd /home/forlinx/Work_BM/ZMqpp_Own/build
./zmqpp_impl/test_request_reply_native
```

2. 然后启动客户端程序（在另一个终端中）：

```bash
cd /home/forlinx/Work_BM/ZMqpp_Own/build
./zmqpp_impl/test_request_reply_native_client
```

3. 在客户端提示符下输入请求消息，例如：
   - `hello` - 测试基本通信
   - `time` - 获取服务器当前时间
   - `status` - 查看服务器状态信息
   - `calculate:2+3` - 执行简单计算
   - `help` - 查看所有支持的命令
   - 直接回车 - 退出测试

## 注意事项

1. 确保服务器程序先于客户端程序启动
2. 如果连接失败，请检查网络设置和防火墙配置
3. 测试完成后，可以通过在客户端程序中直接回车来退出测试
4. 服务器程序默认最多处理100个请求后自动退出

## 扩展建议

1. 根据需要修改服务器程序中的功能处理逻辑
2. 在客户端程序中添加更多的自动测试场景
3. 尝试修改请求-响应模式为更复杂的通信模式（如Router-Dealer）