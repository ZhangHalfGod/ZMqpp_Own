#include "zmqpp/zmqpp.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <ctime>
#include <sstream>
#include <algorithm>

/**
 * ZeroMQ请求-响应模式测试服务器
 * 
 * 功能说明：
 * - 使用zmqpp库的原生API实现请求-响应模式
 * - 监听指定端口，接收客户端请求
 * - 根据客户端请求内容返回相应响应
 * - 支持获取时间、计算、状态查询等功能
 * 
 * 使用方法：
 * 1. 编译并运行此服务器程序
 * 2. 同时运行request_reply_client.cpp客户端程序
 * 3. 在客户端输入请求，服务器将根据请求内容执行相应操作并返回结果
 */

// 获取当前时间字符串
std::string getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    auto now_time = std::chrono::system_clock::to_time_t(now);
    std::string time_str = std::ctime(&now_time);
    // 移除换行符
    if (!time_str.empty() && time_str[time_str.length()-1] == '\n') {
        time_str.pop_back();
    }
    return time_str;
}

// 处理简单计算请求
std::string handleCalculation(const std::string& request) {
    // 简单实现：提取两个数字和运算符
    // 格式：calculate:2+3 或 calculate:5*4 等
    size_t colonPos = request.find(':');
    if (colonPos == std::string::npos || colonPos + 1 >= request.size()) {
        return "计算请求格式错误，正确格式: calculate:数字1运算符数字2";
    }
    
    std::string expr = request.substr(colonPos + 1);
    char op = ' ';
    size_t opPos = std::string::npos;
    
    // 查找运算符
    for (size_t i = 0; i < expr.size(); i++) {
        if (expr[i] == '+' || expr[i] == '-' || expr[i] == '*' || expr[i] == '/') {
            op = expr[i];
            opPos = i;
            break;
        }
    }
    
    if (opPos == std::string::npos) {
        return "未找到有效的运算符（+ - * /）";
    }
    
    try {
        double num1 = std::stod(expr.substr(0, opPos));
        double num2 = std::stod(expr.substr(opPos + 1));
        double result = 0;
        
        switch (op) {
            case '+': result = num1 + num2; break;
            case '-': result = num1 - num2; break;
            case '*': result = num1 * num2; break;
            case '/': 
                if (num2 == 0) return "错误：除数不能为零";
                result = num1 / num2; 
                break;
        }
        
        std::stringstream ss;
        ss << "计算结果: " << num1 << " " << op << " " << num2 << " = " << result;
        return ss.str();
    } catch (const std::exception& e) {
        return "计算错误: " + std::string(e.what());
    }
}

// 根据请求内容生成响应
std::string processRequest(const std::string& request, int requestCount) {
    // 转换为小写以便比较
    std::string lowerRequest = request;
    std::transform(lowerRequest.begin(), lowerRequest.end(), lowerRequest.begin(), 
                   [](unsigned char c){ return std::tolower(c); });
    
    // 根据请求内容执行不同操作
    if (lowerRequest == "hello" || lowerRequest == "hi" || lowerRequest == "你好") {
        return "你好！欢迎使用ZeroMQ请求-响应模式测试服务器！";
    } else if (lowerRequest.find("time") != std::string::npos || 
               lowerRequest.find("时间") != std::string::npos) {
        return "当前服务器时间: " + getCurrentTime();
    } else if (lowerRequest.find("status") != std::string::npos || 
               lowerRequest.find("状态") != std::string::npos) {
        return "服务器状态信息:\n" 
               "  - 已处理请求数: " + std::to_string(requestCount) + "\n" 
               "  - 服务器时间: " + getCurrentTime() + "\n" 
               "  - 支持的命令: hello, time, status, calculate:表达式, help";
    } else if (lowerRequest.find("calculate:") != std::string::npos) {
        return handleCalculation(lowerRequest);
    } else if (lowerRequest.find("help") != std::string::npos || 
               lowerRequest.find("帮助") != std::string::npos) {
        return "可用命令:\n" 
               "- hello/hi/你好: 打招呼\n" 
               "- time/时间: 获取当前服务器时间\n" 
               "- status/状态: 查看服务器状态\n" 
               "- calculate:表达式: 执行简单计算（如 calculate:2+3）\n" 
               "- help/帮助: 显示此帮助信息\n" 
               "- 其他任何输入: 服务器将回显您的消息";
    } else {
        // 默认回显功能
        return "服务器已收到请求 #" + std::to_string(requestCount) + ": " + request;
    }
}

int main() {
    // 服务器配置参数
    const std::string endpoint = "tcp://*:5555";  // 监听所有IP的5555端口
    
    std::cout << "=== ZeroMQ 请求-响应模式测试服务器 ===" << std::endl;
    std::cout << "【核心特性】服务器将严格遵循请求-响应模式：收到请求 → 处理请求 → 发送响应 → 等待下一个请求" << std::endl;
    
    try {
        // 创建上下文
        zmqpp::context context;
        
        // 创建REP类型的套接字（响应方）
        zmqpp::socket socket(context, zmqpp::socket_type::rep);
        
        // 绑定地址
        std::cout << "绑定地址: " << endpoint << std::endl;
        socket.bind(endpoint);
        
        std::cout << "服务器已启动，等待客户端连接和请求..." << std::endl;
        std::cout << "支持的功能：回显消息、获取时间、执行计算、查看状态信息等" << std::endl;
        
        // 统计信息
        int requestCount = 0;
        
        // 主循环：严格按照请求-响应模式执行
        while (true) {
            std::cout << "\n===========================================" << std::endl;
            
            // 1. 等待并接收客户端请求（阻塞等待，直到有请求到达）
            zmqpp::message request;
            std::cout << "【步骤1】等待接收客户端请求..." << std::endl;
            std::cout << "（服务器在此处阻塞，直到收到客户端发送的数据）" << std::endl;
            socket.receive(request);
            
            // 2. 处理收到的请求
            requestCount++;
            std::string requestData;
            request >> requestData;
            
            std::cout << "【步骤2】收到客户端请求 #" << requestCount << ": " << requestData << std::endl;
            
            // 模拟处理时间
            std::cout << "【处理中】正在处理请求..." << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
            
            // 根据请求内容生成响应
            std::string responseData = processRequest(requestData, requestCount);
            
            // 3. 发送响应给客户端
            zmqpp::message response;
            response << responseData;
            socket.send(response);
            
            std::cout << "【步骤3】已发送响应 #" << requestCount << ": " << responseData << std::endl;
            std::cout << "===========================================\n" << std::endl;
        }
        
        // 注意：由于上面是无限循环，以下代码不会执行到
        std::cout << "\n服务器已停止..." << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return -1;
    }
    
    return 0;
}