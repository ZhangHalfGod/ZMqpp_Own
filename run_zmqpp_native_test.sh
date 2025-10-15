#!/bin/bash

# ZeroMQ请求-响应模式原生API测试脚本
# 此脚本用于编译和运行基于原生zmqpp API的请求-响应模式测试程序

# 设置颜色变量
RED='\033[0;31m'
GREEN='\033[0;32m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 检查是否以root用户运行
if [ "$(id -u)" = "0" ]; then
   echo -e "${RED}警告：不建议以root用户运行此脚本${NC}"
   echo -e "建议使用普通用户权限运行，以避免潜在的权限问题"
   sleep 2
fi

# 创建build目录（如果不存在）
mkdir -p build
cd build

# 配置项目
echo -e "${BLUE}正在配置项目...${NC}"
cmake ..
if [ $? -ne 0 ]; then
    echo -e "${RED}配置失败，请检查CMakeLists.txt文件是否正确${NC}"
    cd ..
    exit 1
fi

# 编译项目
echo -e "${BLUE}正在编译项目...${NC}"
make -j$(nproc)
if [ $? -ne 0 ]; then
    echo -e "${RED}编译失败，请检查代码是否存在错误${NC}"
    cd ..
    exit 1
fi

cd ..

# 显示运行说明
echo -e "${GREEN}编译成功！${NC}"
echo -e "${BLUE}使用说明：${NC}"
echo -e "1. 打开一个新的终端，运行服务器："
echo -e "   ${GREEN}./build/test_request_reply_server${NC}"
echo -e "2. 再打开一个新的终端，运行客户端："
echo -e "   ${GREEN}./build/test_request_reply_client${NC}"
echo -e "3. 在客户端终端中可以输入以下命令："
echo -e "   - hello/hi/你好: 与服务器打招呼"
echo -e "   - time/时间: 获取当前服务器时间"
echo -e "   - status/状态: 查看服务器状态信息"
echo -e "   - calculate:表达式: 执行简单计算（如 calculate:2+3）"
echo -e "   - help/帮助: 显示可用命令列表"
echo -e "   - 直接回车: 退出客户端"
echo -e ""
echo -e "${BLUE}注意：${NC}确保在运行客户端前，服务器已经启动并正常运行。"

# 设置脚本可执行权限chmod +x run_zmqpp_native_test.sh