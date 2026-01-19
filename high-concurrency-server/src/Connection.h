#ifndef CONNECTION_H
#define CONNECTION_H

#include <boost/asio.hpp>
#include <memory>
#include <array>
#include "Server.h"
#include "logger/Logger.h"

class Connection : public std::enable_shared_from_this<Connection> {
public:
    /**
     * @brief 构造函数
     * @param server 服务器引用
     * @param socket 已连接的TCP套接字
     */
    Connection(Server& server, boost::asio::ip::tcp::socket socket);

    /**
     * @brief 析构函数
     */
    ~Connection();

    // 禁止拷贝和移动
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;
    Connection(Connection&&) = delete;
    Connection& operator=(Connection&&) = delete;

    /**
     * @brief 开始处理连接
     */
    void start();

    /**
     * @brief 关闭连接
     */
    void close();

    /**
     * @brief 检查连接是否仍然有效
     * @return bool 是否有效
     */
    bool isOpen() const;

    /**
     * @brief 获取连接的远程端点
     * @return boost::asio::ip::tcp::endpoint 远程端点
     */
    boost::asio::ip::tcp::endpoint getRemoteEndpoint() const;

    /**
     * @brief 获取连接的本地端点
     * @return boost::asio::ip::tcp::endpoint 本地端点
     */
    boost::asio::ip::tcp::endpoint getLocalEndpoint() const;

    /**
     * @brief 获取服务器引用
     * @return Server& 服务器引用
     */
    Server& getServer();
    
    /**
     * @brief 获取socket引用
     * @return boost::asio::ip::tcp::socket& socket引用
     */
    boost::asio::ip::tcp::socket& getSocket();

private:
    /**
     * @brief 开始读取客户端数据
     */
    void startRead();

    /**
     * @brief 处理读取完成事件
     * @param error 错误码
     * @param bytesTransferred 传输的字节数
     */
    void handleRead(const boost::system::error_code& error, 
                   std::size_t bytesTransferred);

    /**
     * @brief 处理客户端请求
     * @param requestData 请求数据
     */
    void handleRequest(const std::string& requestData);

    /**
     * @brief 发送响应给客户端
     * @param response 响应数据
     */
    void sendResponse(const std::string& response);

    /**
     * @brief 处理写入完成事件
     * @param error 错误码
     * @param bytesTransferred 传输的字节数
     */
    void handleWrite(const boost::system::error_code& error, 
                    std::size_t bytesTransferred);

    /**
     * @brief 格式化HTTP响应
     * @param content 响应内容
     * @param statusCode HTTP状态码
     * @param contentType 内容类型
     * @return std::string 格式化的HTTP响应
     */
    std::string formatResponse(const std::string& content, 
                              int statusCode = 200, 
                              const std::string& contentType = "text/plain");

private:
    Server& m_server;                                  // 服务器引用
    boost::asio::ip::tcp::socket m_socket;             // TCP套接字
    
    static constexpr std::size_t BUFFER_SIZE = 8192;   // 读取缓冲区大小
    std::array<char, BUFFER_SIZE> m_buffer;            // 读取缓冲区
    
    std::string m_requestData;                         // 完整的请求数据
    
    bool m_reading;                                    // 读取状态标志
    bool m_writing;                                    // 写入状态标志
    
    std::atomic<bool> m_closed;                        // 连接关闭标志
};

#endif // CONNECTION_H
