#ifndef SERVER_H
#define SERVER_H

#include <boost/asio.hpp>
#include <memory>
#include <atomic>
#include "utils/ThreadPool.h"
#include "Config.h"
#include "logger/Logger.h"

// 前向声明
class Connection;

class Server {
public:
    /**
     * @brief 构造函数
     * @param ioContext Boost.Asio的IO上下文
     * @param address 服务器监听地址
     * @param port 服务器监听端口
     * @param threadPoolSize 线程池大小
     */
    Server(boost::asio::io_context& ioContext, 
           const std::string& address, 
           unsigned short port, 
           size_t threadPoolSize = 4);

    /**
     * @brief 析构函数
     */
    ~Server();

    // 禁止拷贝和移动
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;
    Server(Server&&) = delete;
    Server& operator=(Server&&) = delete;

    /**
     * @brief 启动服务器
     */
    void start();

    /**
     * @brief 停止服务器
     */
    void stop();

    /**
     * @brief 检查服务器是否正在运行
     * @return bool 是否正在运行
     */
    bool isRunning() const;

    /**
     * @brief 获取服务器监听地址
     * @return std::string 监听地址
     */
    std::string getAddress() const;

    /**
     * @brief 获取服务器监听端口
     * @return unsigned short 监听端口
     */
    unsigned short getPort() const;

    /**
     * @brief 获取服务器线程池
     * @return ThreadPool& 线程池引用
     */
    ThreadPool& getThreadPool();

private:
    /**
     * @brief 开始接受客户端连接
     */
    void startAccept();

    /**
     * @brief 处理新的客户端连接
     * @param connection 新的连接对象
     * @param error 错误码
     */
    void handleAccept(std::shared_ptr<Connection> connection, 
                      const boost::system::error_code& error);

private:
    boost::asio::io_context& m_ioContext;               // IO上下文
    boost::asio::ip::tcp::acceptor m_acceptor;          // TCP acceptor
    
    std::string m_address;                              // 监听地址
    unsigned short m_port;                              // 监听端口
    
    ThreadPool m_threadPool;                            // 线程池
    
    std::atomic<bool> m_running;                        // 服务器运行状态
    std::atomic<size_t> m_connectionsCount;             // 当前连接数
    
    std::mutex m_connectionsMutex;                      // 保护连接列表的互斥锁
    std::vector<std::weak_ptr<Connection>> m_connections; // 连接列表
};

#endif // SERVER_H
