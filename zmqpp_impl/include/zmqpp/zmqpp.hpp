#ifndef ZMQPP_ZMQPP_HPP
#define ZMQPP_ZMQPP_HPP

// 引入必要的头文件
#include <string>
#include <memory>
#include <vector>
#include <cstdint>
#include <stdexcept>

namespace zmqpp {

// 错误处理类
class exception : public std::runtime_error {
public:
    explicit exception(const std::string& what) : std::runtime_error(what) {}
};

// 消息类 - 用于发送和接收数据
class message {
public:
    message();
    ~message();
    
    // 禁用拷贝，启用移动
    message(const message&) = delete;
    message& operator=(const message&) = delete;
    message(message&&) noexcept;
    message& operator=(message&&) noexcept;
    
    // 添加数据到消息
    message& operator<<(const std::string& data);
    
    // 从消息中提取数据
    message& operator>>(std::string& data);
    
    // 获取消息大小
    size_t size() const;
    
    // 获取指定部分的数据
    bool get(size_t part, std::string& data) const;
    
    // 添加二进制数据
    bool add(const void* data, size_t size);
    
    // 清空消息
    void clear();
    
private:
    std::vector<std::string> m_parts;
};

// 套接字类型枚举
enum class socket_type {
    req,    // 请求-响应模式的请求端
    rep,    // 请求-响应模式的响应端
    pub,    // 发布-订阅模式的发布端
    sub,    // 发布-订阅模式的订阅端
    push,   // 推拉模式的推送端
    pull    // 推拉模式的拉取端
};

// 套接字选项枚举
enum class socket_option {
    sndtimeo,    // 发送超时
    rcvtimeo     // 接收超时
};

// 上下文类 - 管理套接字的生命周期
class context {
public:
    context(int io_threads = 1);
    ~context();
    
    // 禁用拷贝和移动
    context(const context&) = delete;
    context& operator=(const context&) = delete;
    context(context&&) = delete;
    context& operator=(context&&) = delete;
    
private:
    friend class socket;
    int m_io_threads;
};

// 套接字类 - 提供网络通信功能
class socket {
public:
    socket(context& ctx, socket_type type);
    ~socket();
    
    // 禁用拷贝和移动
    socket(const socket&) = delete;
    socket& operator=(const socket&) = delete;
    socket(socket&&) = delete;
    socket& operator=(socket&&) = delete;
    
    // 绑定地址（服务器端）
    bool bind(const std::string& endpoint);
    
    // 连接地址（客户端）
    bool connect(const std::string& endpoint);
    
    // 解绑地址
    bool unbind(const std::string& endpoint);
    
    // 断开连接
    bool disconnect(const std::string& endpoint);
    
    // 发送消息
    bool send(const message& msg);
    
    // 接收消息
    bool receive(message& msg);
    
    // 设置套接字选项
    template<typename T>
    void set(socket_option option, T value);
    
    // 获取套接字选项
    template<typename T>
    void get(socket_option option, T& value) const;
    
    // 订阅主题 - 仅适用于SUB类型套接字
    void subscribe(const std::string& topic);
    
    // 取消订阅主题 - 仅适用于SUB类型套接字
    void unsubscribe(const std::string& topic);
    
private:
    context& m_context;
    socket_type m_type;
    int m_snd_timeout;  // 发送超时（毫秒）
    int m_rcv_timeout;  // 接收超时（毫秒）
    bool m_bound;       // 是否已绑定
    bool m_connected;   // 是否已连接
    std::string m_endpoint;  // 端点地址
    std::vector<std::string> m_subscriptions;  // 主题订阅列表
};

// 模板函数实现

template<typename T>
void socket::set(socket_option option, T value) {
    switch (option) {
        case socket_option::sndtimeo:
            m_snd_timeout = static_cast<int>(value);
            break;
        case socket_option::rcvtimeo:
            m_rcv_timeout = static_cast<int>(value);
            break;
        default:
            throw exception("Unsupported socket option");
    }
}

template<typename T>
void socket::get(socket_option option, T& value) const {
    switch (option) {
        case socket_option::sndtimeo:
            value = static_cast<T>(m_snd_timeout);
            break;
        case socket_option::rcvtimeo:
            value = static_cast<T>(m_rcv_timeout);
            break;
        default:
            throw exception("Unsupported socket option");
    }
}

} // namespace zmqpp

#endif // ZMQPP_ZMQPP_HPP