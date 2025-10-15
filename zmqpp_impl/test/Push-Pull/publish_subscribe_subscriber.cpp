#include "zmqpp/zmqpp.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <signal.h>

/**
 * ZeroMQ发布-订阅模式测试订阅者
 * 
 * 功能说明：
 * - 使用zmqpp库实现发布-订阅模式
 * - 连接到发布者，接收指定主题的消息
 * - 支持通过命令行参数设置主题过滤器
 * - 显示接收到的消息内容
 * 
 * 使用方法：
 * 1. 确保publish_subscribe_publisher.cpp发布者程序已经在运行
 * 2. 编译并运行此订阅者程序
 * 3. 可选择通过命令行参数指定要订阅的主题过滤器
 *    例如：./publish_subscribe_subscriber weather
 */

// 全局标志，用于控制程序退出
volatile bool g_running = true;

// 信号处理函数，用于捕获Ctrl+C信号
void signalHandler(int signal) {
    if (signal == SIGINT) {
        std::cout << "\n接收到退出信号，正在关闭订阅者..." << std::endl;
        g_running = false;
    }
}

int main(int argc, char* argv[]) {
    // 订阅者配置参数
    const std::string endpoint = "tcp://localhost:5556";  // 发布者地址
    
    // 设置信号处理
    signal(SIGINT, signalHandler);
    
    std::cout << "=== ZeroMQ 发布-订阅模式测试订阅者 ===" << std::endl;
    std::cout << "【核心特性】订阅者将只接收符合主题过滤器的消息" << std::endl;
    std::cout << "【注意】订阅者无法接收在其启动前发布的消息" << std::endl;
    std::cout << "连接到发布者: " << endpoint << std::endl;
    std::cout << "按 Ctrl+C 退出测试..." << std::endl;
    
    try {
        // 创建上下文
        zmqpp::context context;
        
        // 创建SUB类型的套接字（订阅者）
        zmqpp::socket socket(context, zmqpp::socket_type::sub);
        
        // 连接到发布者
        std::cout << "正在连接到发布者..." << std::endl;
        socket.connect(endpoint);
        
        // 设置主题过滤器
        std::string filter = "";
        if (argc > 1) {
            filter = argv[1];
            std::cout << "【信息】设置主题过滤器为: " << filter << std::endl;
        } else {
            std::cout << "【信息】未设置主题过滤器，将接收所有消息" << std::endl;
        }
        
        // 使用zmqpp库的subscribe方法订阅主题
        socket.subscribe(filter);
        
        // 等待连接建立
        std::cout << "连接成功，准备接收消息..." << std::endl;
        std::cout << "===========================================" << std::endl;
        
        // 接收消息计数器
        int receivedCount = 0;
        
        while (g_running) {
            try {
                // 创建消息对象
                zmqpp::message message;
                
                // 接收消息
                if (socket.receive(message)) {
                    receivedCount++;
                    
                    // 从消息中提取数据
                    std::string data;
                    message >> data;
                    
                    // 解析主题和内容（假设格式为：主题 内容）
                    std::string topic, content;
                    size_t spacePos = data.find(' ');
                    if (spacePos != std::string::npos) {
                        topic = data.substr(0, spacePos);
                        content = data.substr(spacePos + 1);
                    } else {
                        topic = data;
                        content = "";
                    }
                    
                    // 显示接收到的消息
                    std::cout << "【接收】主题: " << topic << " | 内容: " << content << std::endl;
                    std::cout << "【统计】已接收消息总数: " << receivedCount << std::endl;
                    std::cout << "===========================================" << std::endl;
                }
                
                // 短暂休眠，避免CPU占用过高
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            catch (const std::exception& e) {
                std::cerr << "接收消息时出错: " << e.what() << std::endl;
            }
        }
        
        std::cout << "订阅者程序已退出，总共接收到 " << receivedCount << " 条消息。" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "【严重错误】订阅者程序异常: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}