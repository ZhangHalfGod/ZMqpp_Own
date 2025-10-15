# SocketComm 静态库使用说明

## 1. 项目简介

SocketComm 是一个基于 ZeroMQ 的简单易用的 Socket 通信静态库，提供了 C++ 面向对象的封装和 C 风格 API 两种使用方式。该库简化了网络通信的复杂性，支持同步和异步数据传输，并提供了连接状态管理和超时控制功能。

**重要说明：** 本项目现已完全使用自己实现的 zmqpp 库（位于zmqpp_impl目录），不再依赖第三方的zmqpp库。

### 项目结构说明

本项目分为两大类使用方式：
1. **直接使用头文件调用原生API** - 通过`zmqpp_impl`目录下的头文件和实现直接使用ZeroMQ的核心功能
2. **使用SocketComm封装库** - 通过项目根目录下的SocketComm静态库使用封装后的API，简化开发

SocketComm.hpp中引用的`zmqpp/zmqpp.hpp`是项目内自己实现的zmqpp库，不是外部依赖。

### 主要特点
- 同时支持 TCP 服务器和客户端模式
- 提供 C++ 封装类和 C 风格 API 两种使用方式
- 支持同步发送/接收和异步回调接收
- 内置连接状态管理和超时控制
- 提供默认单例对象，简化常用场景使用

## 2. 目录结构

项目采用清晰的目录结构，便于维护和扩展：

```
ZMqpp_Own/
├── include/           # 头文件目录
│   └── SocketComm.hpp # 主要头文件，定义了C++封装类和C风格API
├── src/               # SocketComm库源代码目录
│   └── SocketComm.cpp # SocketComm实现文件
├── zmqpp_impl/        # 自己实现的zmqpp库目录
│   ├── include/       # zmqpp库头文件目录
│   │   └── zmqpp/     # 核心头文件目录
│   ├── src/           # zmqpp库源代码目录
│   └── test/          # zmqpp库原生API测试程序
│       ├── Pair/              # Pair模式测试
│       ├── Publish-Subscribe/ # 发布-订阅模式测试
│       ├── Push-Pull/         # 推拉模式测试
│       ├── Request-Reply/     # 请求-响应模式测试
│       ├── Router-Dealer/     # 路由器-经销商模式测试
│       └── test_zmqpp.cpp     # 基本功能测试
├── CMakeLists.txt     # 主CMake构建配置文件
└── run_zmqpp_native_test.sh # 请求-响应模式原生API测试脚本
```

### 目录说明
- **include/**: 包含SocketComm封装库的头文件
- **src/**: 包含SocketComm封装库的实现代码
- **zmqpp_impl/**: 包含自己实现的zmqpp库及其原生API测试程序
- **zmqpp_impl/test/Request-Reply/**: 包含基于原生zmqpp API的请求-响应模式测试程序，支持回显、获取时间、计算、状态查询等功能
- **run_zmqpp_native_test.sh**: 用于编译和运行请求-响应模式原生API测试程序的脚本

## 3. 库设计架构

SocketComm 库采用了 PIMPL（指针to实现）设计模式，有效隐藏了实现细节，提供了清晰的接口：

```
┌─────────────────────┐
│    SocketComm       │ 公共接口类（头文件中可见）
├─────────────────────┤
│ - m_impl: unique_ptr│
└─────────────┬───────┘
              │
              ▼
┌─────────────────────┐
│  SocketCommImpl     │ 内部实现类（头文件中不可见）
├─────────────────────┤
│ - m_context         │ ZeroMQ上下文
│ - m_socket          │ ZeroMQ套接字
│ - m_status          │ 连接状态
│ - m_receiveThread   │ 异步接收线程
│ - 其他私有成员...   │
└─────────────────────┘
```

库支持的通信流程如下：

```
服务器端流程:
1. 初始化 SocketComm 对象
2. 设置为服务器模式并绑定地址
3. 启动服务
4. 接收客户端消息
5. 发送响应
6. 停止服务

客户端流程:
1. 初始化 SocketComm 对象
2. 设置为客户端模式并连接服务器
3. 启动客户端
4. 发送消息
5. 接收服务器响应
6. 停止客户端
```

## 4. 编译指南

### 前提条件
- 已安装 CMake 3.16 或更高版本
- Ubuntu 20.04 操作系统
- 支持 C++17 的编译器（如 GCC 7+）

### 编译请求-响应模式原生API测试程序

#### 使用脚本自动编译和运行（推荐）

1. 确保脚本有执行权限
   ```bash
   chmod +x run_zmqpp_native_test.sh
   ```

2. 运行测试脚本
   ```bash
   ./run_zmqpp_native_test.sh
   ```

该脚本会自动编译项目并提供详细的运行说明。

#### 手动编译

1. 创建构建目录
   ```bash
   mkdir build && cd build
   ```

2. 运行 CMake 生成 Makefile
   ```bash
   cmake ..
   ```

3. 编译项目
   ```bash
   make
   ```

编译成功后，可执行文件将位于`build/`目录下：
- 服务器程序：`build/test_request_reply_server`
- 客户端程序：`build/test_request_reply_client`

### 关于自己实现的 zmqpp 库

本项目现在完全使用自己实现的 zmqpp 库，位于项目根目录下的 `zmqpp_impl` 目录。该库提供了基础的网络通信功能，包括：

- 消息类（message）：用于封装和操作消息数据
- 上下文类（context）：管理套接字的生命周期
- 套接字类（socket）：提供网络通信功能，支持请求-响应模式

自己实现的 zmqpp 库完全兼容原项目的 API，因此不需要修改 SocketComm 的代码即可正常工作。

### Ubuntu 20.04 平台编译步骤

#### 方法一：使用脚本自动编译（推荐）

1. 确保脚本有执行权限
   ```bash
   chmod +x build_linux.sh
   ```

2. 运行构建脚本
   ```bash
   ./build_linux.sh
   ```

#### 方法二：手动编译

1. 创建构建目录
   ```bash
   mkdir build && cd build
   ```

2. 运行 CMake 生成 Makefile
   ```bash
   cmake .. -DCMAKE_BUILD_TYPE=Release
   ```

3. 编译项目
   ```bash
   make
   ```

4. 安装库文件（可选，需要管理员权限）
   ```bash
   sudo make install
   ```

**注意：** 本项目已针对Ubuntu 20.04环境优化，不再支持macOS平台。请参考上方的"Ubuntu 20.04 平台编译步骤"部分进行编译。

## 5. 使用示例

### 5.1 C++ 封装类使用示例

#### 服务器端示例

```cpp
#include "SocketComm.hpp"
#include <iostream>

int main() {
    // 创建服务器对象
    SocketComm server;
    
    // 初始化服务器，监听所有IP的5555端口
    if (server.initialize(SocketMode::SERVER, "tcp://*:5555") != SocketError::SUCCESS) {
        std::cerr << "初始化服务器失败" << std::endl;
        return -1;
    }
    
    // 启动服务器
    if (server.start() != SocketError::SUCCESS) {
        std::cerr << "启动服务器失败" << std::endl;
        return -1;
    }
    
    std::cout << "服务器已启动，等待客户端连接..." << std::endl;
    
    // 接收消息并响应
    while (true) {
        std::string data;
        if (server.receive(data, 5000) == SocketError::SUCCESS) {  // 5秒超时
            std::cout << "收到消息: " << data << std::endl;
            
            // 发送响应
            std::string response = "服务器已收到: " + data;
            server.send(response);
        }
    }
    
    // 停止服务器（实际中可能不会执行到这里）
    server.stop();
    return 0;
}
```

#### 客户端示例

```cpp
#include "SocketComm.hpp"
#include <iostream>

int main() {
    // 创建客户端对象
    SocketComm client;
    
    // 初始化客户端，连接到服务器
    if (client.initialize(SocketMode::CLIENT, "tcp://localhost:5555") != SocketError::SUCCESS) {
        std::cerr << "初始化客户端失败" << std::endl;
        return -1;
    }
    
    // 启动客户端
    if (client.start() != SocketError::SUCCESS) {
        std::cerr << "启动客户端失败" << std::endl;
        return -1;
    }
    
    // 发送消息并接收响应
    std::string message = "Hello Server!";
    if (client.send(message) == SocketError::SUCCESS) {
        std::cout << "发送消息: " << message << std::endl;
        
        std::string response;
        if (client.receive(response) == SocketError::SUCCESS) {
            std::cout << "收到响应: " << response << std::endl;
        }
    }
    
    // 停止客户端
    client.stop();
    return 0;
}
```

### 5.2 异步接收示例

```cpp
#include "SocketComm.hpp"
#include <iostream>
#include <thread>
#include <chrono>

// 异步接收回调函数
void onMessageReceived(const std::string& data) {
    std::cout << "异步收到消息: " << data << std::endl;
}

int main() {
    SocketComm server;
    
    // 设置异步接收回调
    server.setReceiveCallback(onMessageReceived);
    
    // 初始化并启动服务器
    server.initialize(SocketMode::SERVER, "tcp://*:5556");
    server.start();
    
    std::cout << "异步服务器已启动，等待消息..." << std::endl;
    
    // 主线程保持运行一段时间
    std::this_thread::sleep_for(std::chrono::minutes(1));
    
    server.stop();
    return 0;
}
```

### 5.3 单例模式使用示例

```cpp
#include "SocketComm.hpp"
#include <iostream>

int main() {
    // 获取单例实例
    SocketComm& comm = SocketComm::getInstance();
    
    // 使用单例进行通信
    comm.initialize(SocketMode::CLIENT, "tcp://localhost:5555");
    comm.start();
    
    // 发送消息
    comm.send("Hello from Singleton!");
    
    // 接收响应
    std::string response;
    comm.receive(response);
    std::cout << "收到响应: " << response << std::endl;
    
    comm.stop();
    return 0;
}
```

### 5.4 C 风格 API 使用示例

```c
#include "SocketComm.hpp"
#include <stdio.h>

// C风格回调函数
void messageCallback(const char* data) {
    printf("C风格API收到消息: %s\n", data);
}

int main() {
    // 创建SocketComm对象
    void* client = socketCommCreate();
    if (!client) {
        printf("创建客户端失败\n");
        return -1;
    }
    
    // 初始化客户端
    int result = socketCommInitialize(client, 1, "tcp://localhost:5555", 0); // CLIENT=1, TCP=0
    if (result != 0) {
        printf("初始化客户端失败: %d\n", result);
        socketCommDestroy(client);
        return -1;
    }
    
    // 设置回调函数
    socketCommSetCallback(client, messageCallback);
    
    // 设置超时时间
    socketCommSetTimeout(client, 3000); // 3秒
    
    // 启动客户端
    result = socketCommStart(client);
    if (result != 0) {
        printf("启动客户端失败: %d\n", result);
        socketCommDestroy(client);
        return -1;
    }
    
    // 发送消息
    const char* message = "Hello from C API!";
    result = socketCommSend(client, message, 3000);
    if (result == 0) {
        printf("发送消息: %s\n", message);
        
        // 接收响应
        char buffer[1024] = {0};
        result = socketCommReceive(client, buffer, sizeof(buffer), 3000);
        if (result == 0) {
            printf("收到响应: %s\n", buffer);
        }
    }
    
    // 获取连接状态
    int status = socketCommGetStatus(client);
    printf("连接状态: %d\n", status);
    
    // 停止并销毁客户端
    socketCommStop(client);
    socketCommDestroy(client);
    
    return 0;
}
```

## 6. API 参考

### 6.1 C++ 封装类主要接口

#### 初始化和控制
- `SocketError initialize(SocketMode mode, const std::string& address, SocketType type = SocketType::TCP)` - 初始化通信对象
- `SocketError start()` - 启动通信（绑定或连接）
- `SocketError stop()` - 停止通信（解绑或断开连接）
- `ConnectionStatus getStatus() const` - 获取连接状态
- `void setTimeout(int timeout_ms)` - 设置默认超时时间（毫秒）
- `static SocketComm& getInstance()` - 获取单例实例

#### 数据传输
- `SocketError send(const std::string& data, int timeout_ms = -1)` - 同步发送数据
- `SocketError receive(std::string& data, int timeout_ms = -1)` - 同步接收数据
- `SocketError setReceiveCallback(ReceiveCallback callback)` - 设置异步接收回调函数

### 6.2 C 风格 API 主要接口

#### 对象管理
- `void* socketCommCreate()` - 创建通信对象
- `void socketCommDestroy(void* handle)` - 销毁通信对象
- `void* socketCommGetInstance()` - 获取单例实例

#### 初始化和控制
- `int socketCommInitialize(void* handle, int mode, const char* address, int type)` - 初始化通信对象
- `int socketCommStart(void* handle)` - 启动通信
- `int socketCommStop(void* handle)` - 停止通信
- `int socketCommGetStatus(void* handle)` - 获取连接状态
- `void socketCommSetTimeout(void* handle, int timeout_ms)` - 设置默认超时时间

#### 数据传输
- `int socketCommSend(void* handle, const char* data, int timeout_ms)` - 发送数据
- `int socketCommReceive(void* handle, char* buffer, int buffer_size, int timeout_ms)` - 接收数据
- `int socketCommSetCallback(void* handle, SocketCommCallback callback)` - 设置接收回调函数

### 6.3 枚举类型

#### SocketMode
- `SERVER` - 服务器模式
- `CLIENT` - 客户端模式

#### SocketType
- `TCP` - TCP协议

#### ConnectionStatus
- `DISCONNECTED` - 未连接
- `CONNECTING` - 连接中
- `CONNECTED` - 已连接
- `ERROR` - 错误状态

#### SocketError
- `SUCCESS = 0` - 成功
- `INVALID_PARAM = -1` - 无效参数
- `CONNECTION_FAILED = -2` - 连接失败
- `SEND_FAILED = -3` - 发送失败
- `RECEIVE_FAILED = -4` - 接收失败
- `TIMEOUT = -5` - 超时
- `ALREADY_RUNNING = -6` - 已经在运行
- `NOT_INITIALIZED = -7` - 未初始化

## 7. 常见问题与解决方案

1. **编译错误：找不到 zmqpp 库**
   - 确保已正确安装 zmqpp 库和 ZeroMQ 库
   - 检查 CMakeLists.txt 中的路径设置是否正确
   - 在 Windows 上可能需要手动指定库的位置

2. **运行时错误：连接超时**
   - 确认服务器是否已启动
   - 检查 IP 地址和端口号是否正确
   - 检查防火墙设置是否阻止了连接

3. **接收消息失败**
   - 检查是否正确设置了超时时间
   - 确认消息格式是否与发送端匹配
   - 对于异步接收，确保回调函数正确设置

4. **跨平台兼容性问题**
   - 在 Windows 上，确保使用正确的换行符和路径分隔符
   - 在不同编译器下，可能需要调整编译选项
   - 确保使用跨平台的线程和同步原语

## 8. 扩展与定制

如果需要扩展或定制该库，可以参考以下建议：

1. **添加新的通信协议**
   - 在 `SocketType` 枚举中添加新的协议类型
   - 在 `SocketCommImpl` 类中添加相应的实现代码

2. **支持新的 ZeroMQ 模式**
   - 扩展 `SocketMode` 枚举以支持发布-订阅、推拉等模式
   - 在初始化函数中根据新模式创建相应的 ZeroMQ 套接字类型

3. **添加加密功能**
   - 集成加密库（如 libsodium）实现安全通信
   - 添加设置加密密钥和证书的接口

4. **性能优化**
   - 添加消息池以减少内存分配
   - 优化异步接收线程的调度和优先级
   - 添加批量发送和接收功能以提高吞吐量

## 9. 注意事项

1. **线程安全**
   - 该库的公共接口是线程安全的，可以在多线程环境中使用
   - 异步接收回调函数在单独的线程中执行，需要注意线程安全问题

2. **内存管理**
   - 使用 C++ 封装类时，自动管理资源，无需手动释放
   - 使用 C 风格 API 时，必须调用 `socketCommDestroy` 销毁创建的对象

3. **异常处理**
   - 库内部使用异常处理错误情况，但对外接口返回错误码
   - 在使用时应当检查返回值以处理可能的错误

4. **超时设置**
   - 可以为每个操作单独设置超时时间，也可以设置默认超时时间
   - 超时时间为 -1 表示无限等待

5. **消息格式**
   - 库默认使用字符串作为消息格式
   - 对于复杂数据，建议使用序列化库（如 Protocol Buffers、MessagePack 等）进行序列化后再发送