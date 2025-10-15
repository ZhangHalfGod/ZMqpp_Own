#include "zmqpp/zmqpp.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <random>
#include <sstream>
#include <map>

/**
 * ZeroMQ发布-订阅模式测试发布者
 * 
 * 功能说明：
 * - 使用zmqpp库的原生API实现发布-订阅模式
 * - 绑定到指定端口，定期发布多种主题的消息
 * - 模拟实时数据发布场景
 * 
 * 使用方法：
 * 1. 编译并运行此发布者程序
 * 2. 同时运行publish_subscribe_subscriber.cpp订阅者程序
 * 3. 发布者会自动定期发布各种主题的消息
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

// 生成随机温度数据
double generateRandomTemperature() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(-10.0, 40.0);
    return dis(gen);
}

// 生成随机股票价格数据
double generateRandomStockPrice(const std::string& stockName, double basePrice) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(-0.5, 0.5);
    return basePrice + dis(gen);
}

// 生成随机新闻标题
std::string generateRandomNews() {
    std::vector<std::string> news = {
        "科技巨头发布新款人工智能产品",
        "全球股市今日大幅上涨",
        "新能源汽车销量创新高",
        "医疗领域取得重大突破",
        "气候变化会议达成新协议",
        "体育赛事精彩瞬间回顾",
        "教育改革新政策出台",
        "太空探索计划取得新进展"
    };
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, news.size() - 1);
    return news[dis(gen)];
}

int main() {
    // 发布者配置参数
    const std::string endpoint = "tcp://*:5556";  // 绑定的地址和端口
    const int publishIntervalMs = 2000;  // 发布间隔（毫秒）
    const int maxPublishCount = 100;  // 最大发布次数
    
    std::cout << "=== ZeroMQ 发布-订阅模式测试发布者 ===" << std::endl;
    std::cout << "【核心特性】发布者将持续发布消息，不关心是否有订阅者接收" << std::endl;
    std::cout << "【发布主题】支持 weather（天气）、stock（股票）、news（新闻）等多种主题" << std::endl;
    std::cout << "绑定到: " << endpoint << std::endl;
    std::cout << "发布间隔: " << publishIntervalMs / 1000.0 << " 秒" << std::endl;
    std::cout << "按 Ctrl+C 退出测试..." << std::endl;
    
    try {
        // 创建上下文
        zmqpp::context context;
        
        // 创建PUB类型的套接字（发布者）
        zmqpp::socket socket(context, zmqpp::socket_type::pub);
        
        // 绑定到指定端口
        std::cout << "正在绑定到端口..." << std::endl;
        socket.bind(endpoint);
        
        // 等待绑定完成
        std::cout << "绑定成功，准备开始发布消息..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // 股票基准价格
        std::map<std::string, double> stockPrices = {
            {"AAPL", 180.0},
            {"GOOG", 140.0},
            {"MSFT", 400.0},
            {"TSLA", 230.0}
        };
        
        // 发布消息循环
        int publishCount = 0;
        
        while (publishCount < maxPublishCount) {
            try {
                // 1. 发布天气数据
                {
                    double temperature = generateRandomTemperature();
                    std::stringstream ss;
                    ss << "temperature: " << temperature << "°C, humidity: " << (50 + (rand() % 30)) << "%";
                    std::string message = ss.str();
                    
                    // 创建消息并发送（主题+内容）
                    zmqpp::message weatherMsg;
                    weatherMsg << "weather" << message;
                    socket.send(weatherMsg);
                    
                    std::cout << "【发布】主题: weather | 内容: " << message << std::endl;
                }
                
                // 2. 发布股票数据
                {
                    for (auto& [stock, price] : stockPrices) {
                        double newPrice = generateRandomStockPrice(stock, price);
                        price = newPrice;  // 更新基准价格
                        
                        std::stringstream ss;
                        ss << stock << ": $" << newPrice;
                        std::string message = ss.str();
                        
                        // 创建消息并发送（主题+内容）
                        zmqpp::message stockMsg;
                        stockMsg << "stock" << message;
                        socket.send(stockMsg);
                        
                        std::cout << "【发布】主题: stock | 内容: " << message << std::endl;
                    }
                }
                
                // 3. 发布新闻数据
                {
                    std::string newsTitle = generateRandomNews();
                    std::string message = newsTitle + " - " + getCurrentTime();
                    
                    // 创建消息并发送（主题+内容）
                    zmqpp::message newsMsg;
                    newsMsg << "news" << message;
                    socket.send(newsMsg);
                    
                    std::cout << "【发布】主题: news | 内容: " << message << std::endl;
                }
                
                publishCount++;
                
                // 等待下一次发布
                std::this_thread::sleep_for(std::chrono::milliseconds(publishIntervalMs));
                
            } catch (const std::exception& e) {
                std::cerr << "【错误】发布消息时出错: " << e.what() << std::endl;
                // 继续尝试发布
            }
        }
        
        std::cout << "已达到最大发布次数（" << maxPublishCount << "），发布者程序退出。" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "【严重错误】发布者程序异常: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}