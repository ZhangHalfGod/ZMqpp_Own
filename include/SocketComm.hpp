#ifndef SOCKET_COMM_HPP
#define SOCKET_COMM_HPP

// 使用自己编译的zmqpp静态库
#include "zmqpp/zmqpp.hpp"
#include <string>
#include <functional>
#include <mutex>
#include <atomic>
#include <thread>

// 通信模式枚举
enum class SocketMode {
    SERVER,
    CLIENT
};

// 通信类型枚举
enum class SocketType {
    TCP
};

// 连接状态枚举
enum class ConnectionStatus {
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    ERROR
};

// 错误码枚举
enum class SocketError {
    SUCCESS = 0,
    INVALID_PARAM = -1,
    CONNECTION_FAILED = -2,
    SEND_FAILED = -3,
    RECEIVE_FAILED = -4,
    TIMEOUT = -5,
    ALREADY_RUNNING = -6,
    NOT_INITIALIZED = -7
};

// 前置声明
class SocketCommImpl;

// C++封装类
class SocketComm {
public:
    // 构造函数和析构函数
    SocketComm();
    ~SocketComm();
    
    // 禁止拷贝和移动
    SocketComm(const SocketComm&) = delete;
    SocketComm& operator=(const SocketComm&) = delete;
    SocketComm(SocketComm&&) = delete;
    SocketComm& operator=(SocketComm&&) = delete;
    
    // 初始化函数
    SocketError initialize(SocketMode mode, const std::string& address, SocketType type = SocketType::TCP);
    
    // 启动服务/连接
    SocketError start();
    
    // 停止服务/断开连接
    SocketError stop();
    
    // 同步发送数据
    SocketError send(const std::string& data, int timeout_ms = -1);
    
    // 同步接收数据
    SocketError receive(std::string& data, int timeout_ms = -1);
    
    // 设置异步接收回调函数
    using ReceiveCallback = std::function<void(const std::string& data)>;
    SocketError setReceiveCallback(ReceiveCallback callback);
    
    // 获取连接状态
    ConnectionStatus getStatus() const;
    
    // 设置超时时间（毫秒）
    void setTimeout(int timeout_ms);
    
    // 获取单例实例
    static SocketComm& getInstance();

private:
    // 内部实现指针（PIMPL模式）
    std::unique_ptr<SocketCommImpl> m_impl;
    
    // 单例实例
    static SocketComm* s_instance;
    static std::mutex s_instanceMutex;
};

// C风格API接口
extern "C" {
    // 创建Socket通信对象
    void* socketCommCreate();
    
    // 销毁Socket通信对象
    void socketCommDestroy(void* handle);
    
    // 初始化
    int socketCommInitialize(void* handle, int mode, const char* address, int type);
    
    // 启动
    int socketCommStart(void* handle);
    
    // 停止
    int socketCommStop(void* handle);
    
    // 发送数据
    int socketCommSend(void* handle, const char* data, int timeout_ms);
    
    // 接收数据
    int socketCommReceive(void* handle, char* buffer, int buffer_size, int timeout_ms);
    
    // 设置接收回调函数
    typedef void (*SocketCommCallback)(const char* data);
    int socketCommSetCallback(void* handle, SocketCommCallback callback);
    
    // 获取连接状态
    int socketCommGetStatus(void* handle);
    
    // 设置超时时间
    void socketCommSetTimeout(void* handle, int timeout_ms);
    
    // 获取单例实例
    void* socketCommGetInstance();
}

#endif // SOCKET_COMM_HPP