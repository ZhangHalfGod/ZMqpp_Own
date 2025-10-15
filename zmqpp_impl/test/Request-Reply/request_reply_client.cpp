#include "zmqpp/zmqpp.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <sstream>

/**
 * ZeroMQ请求-响应模式测试客户端
 * 
 * 功能说明：
 * - 使用zmqpp库的原生API实现请求-响应模式
 * - 连接到服务器
 * - 允许用户输入自定义请求消息
 * - 发送用户输入的请求给服务器
 * - 接收并显示服务器响应
 * - 支持随时退出测试
 * 
 * 使用方法：
 * 1. 确保request_reply_server.cpp服务器程序已经在运行
 * 2. 编译并运行此客户端程序
 * 3. 在提示符处输入请求消息，直接回车可退出测试
 */

int main() {
    // 客户端配置参数
    const std::string endpoint = "tcp://localhost:5555";  // 服务器地址
    
    std::cout << "=== ZeroMQ 请求-响应模式测试客户端 ===" << std::endl;
    std::cout << "【核心特性】客户端将严格遵循请求-响应模式：发送请求 → 等待响应 → 发送下一个请求" << std::endl;
    std::cout << "提示：输入请求消息后，服务器会根据您的输入执行相应操作，直接回车可退出测试。" << std::endl;
    std::cout << "推荐命令：hello, time, status, calculate:2+3, help" << std::endl;
    
    try {
        // 创建上下文
        zmqpp::context context;
        
        // 创建REQ类型的套接字（请求方）
        zmqpp::socket socket(context, zmqpp::socket_type::req);
        
        // 连接到服务器
        std::cout << "连接到服务器: " << endpoint << std::endl;
        socket.connect(endpoint);
        
        // 等待连接建立
        std::cout << "等待与服务器建立连接..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        std::cout << "连接成功，可以开始发送请求了。" << std::endl;
        std::cout << "（每个请求必须等待服务器响应后才能发送下一个请求）" << std::endl;
        
        // 主交互循环：用户输入请求，发送给服务器，接收响应
        int requestCount = 0;
        std::string userInput;
        
        while (true) {
            std::cout << "\n===========================================" << std::endl;
            
            // 请求计数器递增
            requestCount++;
            
            // 获取用户输入
            std::cout << "【手动输入】请求 #" << requestCount << "：请输入要发送的消息（直接回车退出）: " << std::endl;
            std::getline(std::cin, userInput);
            
            // 检查是否退出
            if (userInput.empty()) {
                std::cout << "用户选择退出测试。" << std::endl;
                break;
            }
            
            try {
                // 1. 发送用户输入的请求
                std::cout << "【步骤1】发送请求 #" << requestCount << ": " << userInput << std::endl;
                
                // 创建消息并发送
                zmqpp::message request;
                request << userInput;
                socket.send(request);
                
                // 2. 等待响应
                std::cout << "【步骤2】等待服务器响应..." << std::endl;
                std::cout << "（客户端在此处阻塞，直到收到服务器返回的数据）" << std::endl;
                
                // 接收响应
                zmqpp::message response;
                socket.receive(response);
                
                // 提取响应数据
                std::string responseData;
                response >> responseData;
                
                // 3. 显示接收到的响应
                std::cout << "【步骤3】收到响应 #" << requestCount << ": " << responseData << std::endl;
                std::cout << "===========================================" << std::endl;
                
            } catch (const std::exception& e) {
                std::cerr << "【错误】请求 #" << requestCount << " 处理出错: " << e.what() << std::endl;
                
                // 重置套接字状态（在请求-响应模式中，如果发送失败，需要重置状态）
                std::cout << "【恢复】尝试重置套接字状态..." << std::endl;
                socket.disconnect(endpoint);
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                socket.connect(endpoint);
                std::cout << "【恢复】套接字状态已重置，可以继续发送请求。" << std::endl;
            }
        }
        
    } catch (const std::exception& e) {
        std::cerr << "客户端错误: " << e.what() << std::endl;
        return -1;
    }
    
    std::cout << "\n测试完成，客户端已停止" << std::endl;
    
    return 0;
}