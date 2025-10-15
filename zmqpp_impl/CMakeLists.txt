cmake_minimum_required(VERSION 3.16)
project(zmqpp_impl LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 创建静态库
add_library(zmqpp_impl_static STATIC
    src/zmqpp_impl.cpp
)

# 设置静态库的包含目录
target_include_directories(zmqpp_impl_static
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 链接必要的系统库
target_link_libraries(zmqpp_impl_static
    PRIVATE
        pthread
)

# 安装规则
install(TARGETS zmqpp_impl_static
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/ DESTINATION include)

# 添加测试程序（可选）
option(BUILD_ZMQPP_TESTS "Build tests for zmqpp_impl library" ON)

if(BUILD_ZMQPP_TESTS)
    # 请求-响应模式测试程序
    add_executable(request_reply_server
        test/Request-Reply/request_reply_server.cpp
    )
    
    target_include_directories(request_reply_server
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    
    target_link_libraries(request_reply_server
        PRIVATE
            zmqpp_impl_static
            pthread
    )
    
    # 请求-响应模式客户端测试程序
    add_executable(request_reply_client
        test/Request-Reply/request_reply_client.cpp
    )
    
    target_include_directories(request_reply_client
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    
    target_link_libraries(request_reply_client
        PRIVATE
            zmqpp_impl_static
            pthread
    )
    # 发布-订阅模式测试程序 - 发布者
    add_executable(publish_subscribe_publisher
        test/Push-Pull/publish_subscribe_publisher.cpp
    )
    
    # 设置输出路径为build/publish_subscribe目录
    set_target_properties(publish_subscribe_publisher
        PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/publish_subscribe"
    )
    
    target_include_directories(publish_subscribe_publisher
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    
    target_link_libraries(publish_subscribe_publisher
        PRIVATE
            zmqpp_impl_static
            pthread
    )
    
    # 发布-订阅模式测试程序 - 订阅者
    add_executable(publish_subscribe_subscriber
        test/Push-Pull/publish_subscribe_subscriber.cpp
    )
    
    # 设置输出路径为build/publish_subscribe目录
    set_target_properties(publish_subscribe_subscriber
        PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/publish_subscribe"
    )
    
    target_include_directories(publish_subscribe_subscriber
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    
    target_link_libraries(publish_subscribe_subscriber
        PRIVATE
            zmqpp_impl_static
            pthread
    )
endif()