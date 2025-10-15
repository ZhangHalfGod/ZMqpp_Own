#include "zmqpp/zmqpp.hpp"
#include <iostream>
#include <chrono>
#include <thread>
#include <cstring>
#include <atomic>
#include <fstream>
#include <string>
#include <mutex>
#include <condition_variable>
#include <filesystem>
#include <algorithm>

namespace zmqpp {

// message类实现
message::message() { clear(); }
message::~message() { clear(); }
message::message(message&& other) noexcept : m_parts(std::move(other.m_parts)) { other.clear(); }
message& message::operator=(message&& other) noexcept { if (this != &other) { m_parts = std::move(other.m_parts); other.clear(); } return *this; }
message& message::operator<<(const std::string& data) { m_parts.push_back(data); return *this; }
message& message::operator>>(std::string& data) { if (!m_parts.empty()) { data = m_parts[0]; m_parts.erase(m_parts.begin()); } else { data.clear(); } return *this; }
size_t message::size() const { return m_parts.size(); }
bool message::get(size_t part, std::string& data) const { if (part < m_parts.size()) { data = m_parts[part]; return true; } return false; }
bool message::add(const void* data, size_t size) { if (data && size > 0) { m_parts.emplace_back(static_cast<const char*>(data), size); return true; } return false; }
void message::clear() { m_parts.clear(); }

// context类实现
context::context(int io_threads) : m_io_threads(io_threads) { std::cout << "zmqpp::context initialized with " << m_io_threads << " io threads" << std::endl; }
context::~context() { std::cout << "zmqpp::context destroyed" << std::endl; }

// 文件路径定义
static const std::string SERVER_MESSAGE_FILE = "/tmp/zmqpp_server_message.txt";
static const std::string CLIENT_MESSAGE_FILE = "/tmp/zmqpp_client_message.txt";
static const std::string SERVER_FLAG_FILE = "/tmp/zmqpp_server_flag.txt";
static const std::string CLIENT_FLAG_FILE = "/tmp/zmqpp_client_flag.txt";
static const std::string PUB_MESSAGE_FILE = "/tmp/zmqpp_pub_message.txt";
static const std::string PUB_FLAG_FILE = "/tmp/zmqpp_pub_flag.txt";
static std::mutex pub_mutex;

// socket类实现
socket::socket(context& ctx, socket_type type) : m_context(ctx), m_type(type), m_snd_timeout(-1), m_rcv_timeout(-1), m_bound(false), m_connected(false), m_subscriptions() { std::cout << "zmqpp::socket created with type: " << static_cast<int>(type) << std::endl; }
socket::~socket() { if (m_bound) { unbind(m_endpoint); } if (m_connected) { disconnect(m_endpoint); } std::cout << "zmqpp::socket destroyed" << std::endl; }
bool socket::bind(const std::string& endpoint) { std::cout << "zmqpp::socket binding to: " << endpoint << std::endl; m_endpoint = endpoint; m_bound = true; std::this_thread::sleep_for(std::chrono::milliseconds(10)); return true; }
bool socket::connect(const std::string& endpoint) { std::cout << "zmqpp::socket connecting to: " << endpoint << std::endl; m_endpoint = endpoint; m_connected = true; std::this_thread::sleep_for(std::chrono::milliseconds(10)); return true; }
bool socket::unbind(const std::string& endpoint) { std::cout << "zmqpp::socket unbinding from: " << endpoint << std::endl; m_bound = false; return true; }
bool socket::disconnect(const std::string& endpoint) { std::cout << "zmqpp::socket disconnecting from: " << endpoint << std::endl; m_connected = false; return true; }

// 发送消息实现
bool socket::send(const message& msg) {
    std::cout << "zmqpp::socket sending message with " << msg.size() << " parts" << std::endl;
    
    if (m_type == socket_type::req) {
        std::string firstPart;
        if (msg.size() > 0 && msg.get(0, firstPart)) {
            std::cout << "  Part 0: " << firstPart << std::endl;
            { std::ofstream serverFile(SERVER_MESSAGE_FILE); serverFile << firstPart; }
            std::ofstream flagFile(SERVER_FLAG_FILE); flagFile << "1";
            std::cout << "zmqpp::socket 客户端请求已发送到服务器" << std::endl;
        }
    } else if (m_type == socket_type::rep) {
        std::string firstPart;
        if (msg.size() > 0 && msg.get(0, firstPart)) {
            std::cout << "  Part 0: " << firstPart << std::endl;
            { std::ofstream clientFile(CLIENT_MESSAGE_FILE); clientFile << firstPart; }
            std::ofstream flagFile(CLIENT_FLAG_FILE); flagFile << "1";
            std::cout << "zmqpp::socket 服务器响应已发送到客户端" << std::endl;
        }
    } else if (m_type == socket_type::pub) {
        // 对于PUB模式，将完整的消息内容（包括所有部分）写入文件
        std::string fullMessage;
        for (size_t i = 0; i < msg.size(); ++i) {
            std::string part;
            if (msg.get(i, part)) {
                std::cout << "  Part " << i << ": " << part << std::endl;
                if (i > 0) fullMessage += " ";
                fullMessage += part;
            }
        }
        
        { std::lock_guard<std::mutex> lock(pub_mutex); 
            std::ofstream pubFile(PUB_MESSAGE_FILE, std::ios::app); 
            pubFile << fullMessage << std::endl; 
        }
        std::ofstream flagFile(PUB_FLAG_FILE); flagFile << "1";
        std::cout << "zmqpp::socket 发布者已发布消息: " << fullMessage << std::endl;
    }
    
    if (m_snd_timeout > 0) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
    
    return true;
}

// 接收消息实现
bool socket::receive(message& msg) {
    std::cout << "zmqpp::socket waiting to receive message" << std::endl;
    
    if (m_rcv_timeout > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    } else {
        if (m_type == socket_type::rep) {
            std::cout << "(真正阻塞中，等待客户端请求数据...)" << std::endl;
            while (!std::filesystem::exists(SERVER_FLAG_FILE)) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
            std::ifstream serverFile(SERVER_MESSAGE_FILE);
            std::string messageData;
            if (std::getline(serverFile, messageData)) { 
                msg << messageData; 
                std::cout << "zmqpp::socket 已收到客户端请求数据: " << messageData << std::endl; 
            }
            std::filesystem::remove(SERVER_FLAG_FILE);
            std::filesystem::remove(SERVER_MESSAGE_FILE);
            return true;
        } else if (m_type == socket_type::req) {
            std::cout << "(客户端阻塞中，等待服务器响应...)" << std::endl;
            while (!std::filesystem::exists(CLIENT_FLAG_FILE)) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
            std::ifstream clientFile(CLIENT_MESSAGE_FILE);
            std::string messageData;
            if (std::getline(clientFile, messageData)) { 
                msg << messageData; 
                std::cout << "zmqpp::socket 已收到服务器响应: " << messageData << std::endl; 
            }
            std::filesystem::remove(CLIENT_FLAG_FILE);
            std::filesystem::remove(CLIENT_MESSAGE_FILE);
            return true;
        } else if (m_type == socket_type::sub) {
            std::cout << "(订阅者阻塞中，等待发布者消息...)" << std::endl;
            while (!std::filesystem::exists(PUB_FLAG_FILE)) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
            
            { std::lock_guard<std::mutex> lock(pub_mutex);
            std::ifstream pubFile(PUB_MESSAGE_FILE);
            std::string line;
            
            // 创建临时文件保存未处理的消息
            std::string tempPubFile = "/tmp/zmqpp_pub_message_temp.txt";
            std::ofstream tempFile(tempPubFile);
            
            bool messageReceived = false;
            while (std::getline(pubFile, line)) {
                bool shouldReceive = m_subscriptions.empty();
                
                if (!shouldReceive) {
                    for (const auto& topic : m_subscriptions) {
                        if (line.rfind(topic, 0) == 0) {
                            shouldReceive = true;
                            break;
                        }
                    }
                }
                
                if (shouldReceive && !messageReceived) {
                    // 对于第一个匹配的消息，添加到msg对象
                    msg << line;
                    std::cout << "zmqpp::socket 订阅者已收到消息: " << line << std::endl;
                    messageReceived = true;
                } else {
                    // 其他消息保存到临时文件
                    tempFile << line << std::endl;
                }
            }
            tempFile.close();
            
            // 用临时文件替换原文件
            std::filesystem::rename(tempPubFile, PUB_MESSAGE_FILE);
            }
            
            std::filesystem::remove(PUB_FLAG_FILE);
            return true;
        }
    }
    
    std::cout << "zmqpp::socket receive completed" << std::endl;
    return true;
}

// 订阅主题实现
void socket::subscribe(const std::string& topic) {
    if (m_type != socket_type::sub) {
        throw exception("subscribe method can only be called on SUB type sockets");
    }
    
    auto it = std::find(m_subscriptions.begin(), m_subscriptions.end(), topic);
    if (it == m_subscriptions.end()) {
        m_subscriptions.push_back(topic);
        std::cout << "zmqpp::socket subscribed to topic: " << topic << std::endl;
    }
}

// 取消订阅主题实现
void socket::unsubscribe(const std::string& topic) {
    if (m_type != socket_type::sub) {
        throw exception("unsubscribe method can only be called on SUB type sockets");
    }
    
    auto it = std::find(m_subscriptions.begin(), m_subscriptions.end(), topic);
    if (it != m_subscriptions.end()) {
        m_subscriptions.erase(it);
        std::cout << "zmqpp::socket unsubscribed from topic: " << topic << std::endl;
    }
}

} // namespace zmqpp