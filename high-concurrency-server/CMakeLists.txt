cmake_minimum_required(VERSION 3.16)
project(HighConcurrencyServer VERSION 1.0)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 启用警告
add_compile_options(-Wall -Wextra -Wpedantic)

# 查找Boost库
find_package(Boost 1.70 REQUIRED COMPONENTS system thread)
if(Boost_FOUND)
    include_directories(${Boost_INCLUDE_DIRS})
endif()

# 设置包含目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# 收集所有源文件
file(GLOB SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/logger/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/utils/*.cpp
)

# 创建可执行文件
add_executable(server
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${SOURCES}
)

# 链接Boost库
target_link_libraries(server
    ${Boost_LIBRARIES}
    pthread
)

# 设置输出目录
set_target_properties(server PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
)

# 安装配置（可选）
install(TARGETS server DESTINATION bin)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/config DESTINATION .)

# 启用测试
enable_testing()

# 添加测试（可选）
file(GLOB TEST_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp
)

if(TEST_SOURCES)
    add_executable(server_test
        ${TEST_SOURCES}
        ${SOURCES}
    )
    
    target_link_libraries(server_test
        ${Boost_LIBRARIES}
        pthread
    )
    
    add_test(NAME ServerTest COMMAND server_test)
endif()
