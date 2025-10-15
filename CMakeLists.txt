cmake_minimum_required(VERSION 3.16)
project(SocketComm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 使用项目内自己实现的zmqpp库
set(ZMQPP_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/zmqpp_impl/include")

# 检查zmqpp库是否存在
if(NOT EXISTS "${ZMQPP_INCLUDE_DIR}/zmqpp/zmqpp.hpp")
    message(FATAL_ERROR "未找到自己实现的zmqpp头文件，请确保zmqpp_impl目录已正确创建")
endif()

# 创建静态库
add_library(socket_comm_static STATIC
    src/SocketComm.cpp
)

# 设置静态库的包含目录
target_include_directories(socket_comm_static
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# 添加zmqpp_impl子目录
add_subdirectory(zmqpp_impl)

# 链接自己实现的zmqpp库
target_include_directories(socket_comm_static
    PRIVATE
        ${ZMQPP_INCLUDE_DIR}
)

target_link_libraries(socket_comm_static
    PRIVATE
        zmqpp_impl_static
        -lpthread
        -ldl
)

# 注意：已移除对test/Request-Reply目录下源文件的直接使用
# 如需测试，请使用zmqpp_impl子目录中定义的测试程序

# 添加安装规则
install(TARGETS socket_comm_static
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/ DESTINATION include)

# 在Linux环境下添加清理构建目录的目标
if(UNIX AND NOT APPLE)
    add_custom_target(clean_build
        COMMAND ${CMAKE_COMMAND} -E remove_directory "${CMAKE_BINARY_DIR}"
        COMMENT "Cleaning build directory"
    )
endif()