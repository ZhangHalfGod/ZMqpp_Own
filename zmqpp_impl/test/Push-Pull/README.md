# ZeroMQ 发布-订阅模式测试

本目录包含使用zmqpp_impl库原生API实现的ZeroMQ发布-订阅模式的测试程序。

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

SocketComm.hpp中的 `#include "zmqpp/zmqpp.hpp"` 引用的是**自己项目内实现的zmqpp库**，而不是外部的ZeroMQ库。

## 发布-订阅模式测试程序

本目录下包含两个测试程序：

### 1. publish_subscribe_publisher.cpp
- 发布者程序，使用zmqpp的PUB套接字类型
- 绑定到5556端口，定期发布消息
- 支持多种主题的消息发布（如weather、stock、news等）
- 模拟实时数据发布场景

### 2. publish_subscribe_subscriber.cpp
- 订阅者程序，使用zmqpp的SUB套接字类型
- 连接到发布者的5556端口
- 支持设置主题过滤器，只接收感兴趣的消息
- 显示接收到的消息内容和主题

## 编译和运行方法

### 编译

1. 确保已完成项目的基本构建

```bash
cd /home/forlinx/Work_BM/ZMqpp_Own/build
cmake ..
make
```

2. 编译后的可执行文件位于：
   - 发布者程序：`build/zmqpp_impl/publish_subscribe_publisher`
   - 订阅者程序：`build/zmqpp_impl/publish_subscribe_subscriber`

### 运行测试

1. 首先启动发布者程序（在一个终端中）：

```bash
cd /home/forlinx/Work_BM/ZMqpp_Own/build
./zmqpp_impl/publish_subscribe_publisher
```

2. 然后启动订阅者程序（在另一个或多个终端中）：

```bash
cd /home/forlinx/Work_BM/ZMqpp_Own/build
./zmqpp_impl/publish_subscribe_subscriber [主题过滤器]
```

   其中，[主题过滤器] 是可选的，用于指定要订阅的主题。如果不指定，则默认接收所有主题的消息。
   例如：
   - `./zmqpp_impl/publish_subscribe_subscriber weather` - 只接收weather主题的消息
   - `./zmqpp_impl/publish_subscribe_subscriber stock` - 只接收stock主题的消息
   - `./zmqpp_impl/publish_subscribe_subscriber` - 接收所有主题的消息

3. 发布者会定期发布各种主题的消息，订阅者将根据主题过滤器接收和显示相应的消息

## 注意事项

1. 确保发布者程序先于订阅者程序启动，或者订阅者程序启动后能接收到后续发布的消息
2. 在发布-订阅模式中，订阅者无法接收在其启动之前发布的消息
3. 如果连接失败，请检查网络设置和防火墙配置
4. 测试完成后，可以通过按Ctrl+C来退出程序

## 扩展建议

1. 可以尝试添加更多类型的主题和消息内容
2. 可以修改发布者的发布频率和消息格式
3. 可以实现基于多个订阅者的复杂数据分发系统