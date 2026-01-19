#include <boost/asio.hpp>
#include <boost/asio/signal_set.hpp>
#include <iostream>
#include <thread>
#include "Server.h"
#include "Config.h"
#include "logger/Logger.h"

/**
 * @brief 信号处理函数
 * @param ioContext IO上下文
 * @param server 服务器引用
 */
void handleSignals(boost::asio::io_context& ioContext, Server& server) {
    boost::asio::signal_set signals(ioContext, SIGINT, SIGTERM);
    
    signals.async_wait([&ioContext, &server](const boost::system::error_code& error, int signal_number) {
        if (!error) {
            LOG_INFO("Received signal " + std::to_string(signal_number) + ", stopping server...");
            
            // 停止服务器
            server.stop();
            
            // 停止IO上下文
            ioContext.stop();
            
            LOG_INFO("Server stopped gracefully");
        }
    });
}

int main(int argc, char* argv[]) {
    try {
        // 初始化日志系统
        Logger::init("logs/server.log", LogLevel::INFO);
        LOG_INFO("High-Concurrency Server starting...");

        // 加载配置文件
        std::string configFile = "config/config.ini";
        if (!Config::load(configFile)) {
            LOG_ERROR("Failed to load config file: " + configFile);
            return 1;
        }

        // 从配置文件获取服务器参数
        std::string serverAddress = Config::getInstance().getServerAddress();
        int serverPort = Config::getInstance().getServerPort();
        size_t threadPoolSize = static_cast<size_t>(Config::getInstance().getThreadPoolSize());
        int ioContextThreads = Config::getInstance().getIoContextThreads();
        
        // 创建Boost.Asio的IO上下文
        boost::asio::io_context ioContext(ioContextThreads);
        
        // 创建服务器
        Server server(ioContext, serverAddress, static_cast<unsigned short>(serverPort), threadPoolSize);
        
        // 注册信号处理
        handleSignals(ioContext, server);
        
        // 启动服务器
        server.start();
        
        // 创建工作线程池来运行IO上下文
        std::vector<std::thread> workerThreads;
        for (int i = 0; i < ioContextThreads; ++i) {
            workerThreads.emplace_back([&ioContext]() {
                ioContext.run();
            });
        }
        
        LOG_INFO("Server is running on " + serverAddress + ":" + std::to_string(serverPort));
        LOG_INFO("Press Ctrl+C to stop the server");
        
        // 等待所有工作线程完成
        for (auto& thread : workerThreads) {
            if (thread.joinable()) {
                thread.join();
            }
        }
        
        LOG_INFO("Server shutdown completed");
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        LOG_FATAL("Fatal error: " + std::string(e.what()));
        return 1;
    } catch (...) {
        std::cerr << "Fatal error: Unknown exception" << std::endl;
        LOG_FATAL("Fatal error: Unknown exception");
        return 1;
    }
}
