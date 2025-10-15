#include "SocketComm.hpp"
#include <iostream>
#include <chrono>
#include <stdexcept>
#include <cstring>

// 实现PIMPL模式的内部类
class SocketCommImpl {
public:
    SocketCommImpl() : 
        m_context(),
        m_socket(nullptr),
        m_mode(SocketMode::SERVER),
        m_address(""),
        m_type(SocketType::TCP),
        m_status(ConnectionStatus::DISCONNECTED),
        m_timeout(-1),
        m_receiveCallback(nullptr),
        m_isRunning(false),
        m_receiveThread(nullptr)
    {}
    
    ~SocketCommImpl() {
        stop();
    }
    
    SocketError initialize(SocketMode mode, const std::string& address, SocketType type) {
        if (m_isRunning) {
            return SocketError::ALREADY_RUNNING;
        }
        
        m_mode = mode;
        m_address = address;
        m_type = type;
        
        // 根据模式创建对应的Socket类型
        try {
            if (m_mode == SocketMode::SERVER) {
                m_socket = std::make_unique<zmqpp::socket>(m_context, zmqpp::socket_type::rep);
            } else {
                m_socket = std::make_unique<zmqpp::socket>(m_context, zmqpp::socket_type::req);
            }
        } catch (const std::exception& e) {
            std::cerr << "Socket creation failed: " << e.what() << std::endl;
            return SocketError::INVALID_PARAM;
        }
        
        m_status = ConnectionStatus::DISCONNECTED;
        return SocketError::SUCCESS;
    }
    
    SocketError start() {
        if (m_isRunning) {
            return SocketError::ALREADY_RUNNING;
        }
        
        if (!m_socket) {
            return SocketError::NOT_INITIALIZED;
        }
        
        try {
            m_status = ConnectionStatus::CONNECTING;
            
            // 根据模式进行绑定或连接
            if (m_mode == SocketMode::SERVER) {
                m_socket->bind(m_address);
            } else {
                m_socket->connect(m_address);
            }
            
            m_status = ConnectionStatus::CONNECTED;
            m_isRunning = true;
            
            // 如果设置了回调函数，启动异步接收线程
            if (m_receiveCallback) {
                startReceiveThread();
            }
            
            return SocketError::SUCCESS;
        } catch (const std::exception& e) {
            std::cerr << "Start failed: " << e.what() << std::endl;
            m_status = ConnectionStatus::ERROR;
            return SocketError::CONNECTION_FAILED;
        }
    }
    
    SocketError stop() {
        if (!m_isRunning) {
            return SocketError::SUCCESS;
        }
        
        m_isRunning = false;
        
        // 停止接收线程
        if (m_receiveThread && m_receiveThread->joinable()) {
            m_receiveThread->join();
            m_receiveThread.reset();
        }
        
        // 关闭Socket
        if (m_socket) {
            try {
                if (m_mode == SocketMode::SERVER) {
                    m_socket->unbind(m_address);
                } else {
                    m_socket->disconnect(m_address);
                }
            } catch (const std::exception& e) {
                std::cerr << "Socket shutdown error: " << e.what() << std::endl;
            }
            m_socket.reset();
        }
        
        m_status = ConnectionStatus::DISCONNECTED;
        return SocketError::SUCCESS;
    }
    
    SocketError send(const std::string& data, int timeout_ms) {
        if (!m_isRunning || !m_socket) {
            return SocketError::NOT_INITIALIZED;
        }
        
        try {
            // 设置超时（如果有）
            if (timeout_ms >= 0) {
                m_socket->set(zmqpp::socket_option::sndtimeo, timeout_ms);
            } else if (m_timeout >= 0) {
                m_socket->set(zmqpp::socket_option::sndtimeo, m_timeout);
            }
            
            zmqpp::message message;
            message << data;
            if (!m_socket->send(message)) {
                return SocketError::SEND_FAILED;
            }
            
            return SocketError::SUCCESS;
        } catch (const std::exception& e) {
            std::cerr << "Send failed: " << e.what() << std::endl;
            return SocketError::SEND_FAILED;
        }
    }
    
    SocketError receive(std::string& data, int timeout_ms) {
        if (!m_isRunning || !m_socket) {
            return SocketError::NOT_INITIALIZED;
        }
        
        try {
            // 设置超时（如果有）
            if (timeout_ms >= 0) {
                m_socket->set(zmqpp::socket_option::rcvtimeo, timeout_ms);
            } else if (m_timeout >= 0) {
                m_socket->set(zmqpp::socket_option::rcvtimeo, m_timeout);
            }
            
            zmqpp::message message;
            if (!m_socket->receive(message)) {
                return SocketError::RECEIVE_FAILED;
            }
            
            message >> data;
            return SocketError::SUCCESS;
        } catch (const std::exception& e) {
            std::cerr << "Receive failed: " << e.what() << std::endl;
            return SocketError::RECEIVE_FAILED;
        }
    }
    
    void setTimeout(int timeout_ms) {
        m_timeout = timeout_ms;
    }
    
    ConnectionStatus getStatus() const {
        return m_status;
    }
    
    void setReceiveCallback(SocketComm::ReceiveCallback callback) {
        m_receiveCallback = callback;
        
        // 如果当前正在运行且设置了新的回调，启动接收线程
        if (m_isRunning && m_receiveCallback && !m_receiveThread) {
            startReceiveThread();
        }
    }
    
private:
    // 启动异步接收线程
    void startReceiveThread() {
        m_receiveThread = std::make_unique<std::thread>([this]() {
            std::string data;
            while (m_isRunning) {
                if (receive(data, 100) == SocketError::SUCCESS && m_receiveCallback) {
                    m_receiveCallback(data);
                }
            }
        });
    }
    
    // 成员变量
    zmqpp::context m_context;
    std::unique_ptr<zmqpp::socket> m_socket;
    SocketMode m_mode;
    std::string m_address;
    SocketType m_type;
    ConnectionStatus m_status;
    int m_timeout;
    SocketComm::ReceiveCallback m_receiveCallback;
    std::atomic<bool> m_isRunning;
    std::unique_ptr<std::thread> m_receiveThread;
};

// 静态成员初始化
SocketComm* SocketComm::s_instance = nullptr;
std::mutex SocketComm::s_instanceMutex;

// SocketComm类实现
SocketComm::SocketComm() : m_impl(std::make_unique<SocketCommImpl>()) {}

SocketComm::~SocketComm() {}

SocketError SocketComm::initialize(SocketMode mode, const std::string& address, SocketType type) {
    return m_impl->initialize(mode, address, type);
}

SocketError SocketComm::start() {
    return m_impl->start();
}

SocketError SocketComm::stop() {
    return m_impl->stop();
}

SocketError SocketComm::send(const std::string& data, int timeout_ms) {
    return m_impl->send(data, timeout_ms);
}

SocketError SocketComm::receive(std::string& data, int timeout_ms) {
    return m_impl->receive(data, timeout_ms);
}

SocketError SocketComm::setReceiveCallback(ReceiveCallback callback) {
    m_impl->setReceiveCallback(callback);
    return SocketError::SUCCESS;
}

ConnectionStatus SocketComm::getStatus() const {
    return m_impl->getStatus();
}

void SocketComm::setTimeout(int timeout_ms) {
    m_impl->setTimeout(timeout_ms);
}

SocketComm& SocketComm::getInstance() {
    std::lock_guard<std::mutex> lock(s_instanceMutex);
    if (!s_instance) {
        s_instance = new SocketComm();
    }
    return *s_instance;
}

// C风格API实现
extern "C" {
    void* socketCommCreate() {
        return new SocketComm();
    }
    
    void socketCommDestroy(void* handle) {
        if (handle) {
            delete static_cast<SocketComm*>(handle);
        }
    }
    
    int socketCommInitialize(void* handle, int mode, const char* address, int type) {
        if (!handle || !address) {
            return static_cast<int>(SocketError::INVALID_PARAM);
        }
        
        auto socketComm = static_cast<SocketComm*>(handle);
        SocketMode socketMode = static_cast<SocketMode>(mode);
        SocketType socketType = static_cast<SocketType>(type);
        
        return static_cast<int>(socketComm->initialize(socketMode, address, socketType));
    }
    
    int socketCommStart(void* handle) {
        if (!handle) {
            return static_cast<int>(SocketError::INVALID_PARAM);
        }
        
        auto socketComm = static_cast<SocketComm*>(handle);
        return static_cast<int>(socketComm->start());
    }
    
    int socketCommStop(void* handle) {
        if (!handle) {
            return static_cast<int>(SocketError::INVALID_PARAM);
        }
        
        auto socketComm = static_cast<SocketComm*>(handle);
        return static_cast<int>(socketComm->stop());
    }
    
    int socketCommSend(void* handle, const char* data, int timeout_ms) {
        if (!handle || !data) {
            return static_cast<int>(SocketError::INVALID_PARAM);
        }
        
        auto socketComm = static_cast<SocketComm*>(handle);
        return static_cast<int>(socketComm->send(data, timeout_ms));
    }
    
    int socketCommReceive(void* handle, char* buffer, int buffer_size, int timeout_ms) {
        if (!handle || !buffer || buffer_size <= 0) {
            return static_cast<int>(SocketError::INVALID_PARAM);
        }
        
        auto socketComm = static_cast<SocketComm*>(handle);
        std::string data;
        SocketError result = socketComm->receive(data, timeout_ms);
        
        if (result == SocketError::SUCCESS) {
            // 确保不会缓冲区溢出
            size_t copy_size = std::min(static_cast<size_t>(buffer_size - 1), data.size());
            std::memcpy(buffer, data.c_str(), copy_size);
            buffer[copy_size] = '\0'; // 确保字符串结束
        }
        
        return static_cast<int>(result);
    }
    
    int socketCommSetCallback(void* handle, SocketCommCallback callback) {
        if (!handle) {
            return static_cast<int>(SocketError::INVALID_PARAM);
        }
        
        auto socketComm = static_cast<SocketComm*>(handle);
        
        if (callback) {
            socketComm->setReceiveCallback([callback](const std::string& data) {
                callback(data.c_str());
            });
        } else {
            socketComm->setReceiveCallback(nullptr);
        }
        
        return static_cast<int>(SocketError::SUCCESS);
    }
    
    int socketCommGetStatus(void* handle) {
        if (!handle) {
            return static_cast<int>(ConnectionStatus::ERROR);
        }
        
        auto socketComm = static_cast<SocketComm*>(handle);
        return static_cast<int>(socketComm->getStatus());
    }
    
    void socketCommSetTimeout(void* handle, int timeout_ms) {
        if (handle) {
            auto socketComm = static_cast<SocketComm*>(handle);
            socketComm->setTimeout(timeout_ms);
        }
    }
    
    void* socketCommGetInstance() {
        return &SocketComm::getInstance();
    }
}