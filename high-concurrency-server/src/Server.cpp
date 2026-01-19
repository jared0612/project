#include "Server.h"
#include "Connection.h"  // 避免循环依赖，在实现文件中包含

Server::Server(boost::asio::io_context& ioContext, 
               const std::string& address, 
               unsigned short port, 
               size_t threadPoolSize)
    : m_ioContext(ioContext),
      m_acceptor(ioContext, boost::asio::ip::tcp::endpoint(boost::asio::ip::make_address(address), port)),
      m_address(address),
      m_port(port),
      m_threadPool(threadPoolSize),
      m_running(false),
      m_connectionsCount(0) {
    LOG_INFO("Server created with address: " + address + ", port: " + std::to_string(port) + ", thread pool size: " + std::to_string(threadPoolSize));
}

Server::~Server() {
    stop();
    LOG_INFO("Server destroyed");
}

void Server::start() {
    if (m_running) {
        LOG_WARN("Server is already running");
        return;
    }

    try {
        LOG_INFO("Starting server...");
        
        // 设置运行状态为true
        m_running = true;
        
        // 开始接受客户端连接
        startAccept();
        
        LOG_INFO("Server started successfully on " + m_address + ":" + std::to_string(m_port));
        
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to start server: " + std::string(e.what()));
        m_running = false;
        throw;
    }
}

void Server::stop() {
    if (!m_running) {
        LOG_WARN("Server is already stopped");
        return;
    }

    LOG_INFO("Stopping server...");
    m_running = false;

    // 停止接受新连接
    boost::system::error_code ec;
    m_acceptor.close(ec);
    if (ec) {
        LOG_ERROR("Error closing acceptor: " + ec.message());
    }

    // 停止线程池
    m_threadPool.shutdown();

    // 关闭所有连接
    std::unique_lock<std::mutex> lock(m_connectionsMutex);
    for (auto& weakConn : m_connections) {
        if (auto conn = weakConn.lock()) {
            conn->close();
        }
    }
    m_connections.clear();
    
    LOG_INFO("Server stopped successfully");
}

bool Server::isRunning() const {
    return m_running.load();
}

std::string Server::getAddress() const {
    return m_address;
}

unsigned short Server::getPort() const {
    return m_port;
}

ThreadPool& Server::getThreadPool() {
    return m_threadPool;
}

void Server::startAccept() {
    if (!m_running) {
        return;
    }

    // 创建新的连接
    auto connection = std::make_shared<Connection>(*this, boost::asio::ip::tcp::socket(m_ioContext));

    // 异步接受连接
    m_acceptor.async_accept(
        connection->getSocket(),  // 使用getSocket()方法获取socket引用
        [this, connection](const boost::system::error_code& error) {
            handleAccept(connection, error);
        }
    );
}

void Server::handleAccept(std::shared_ptr<Connection> connection, 
                         const boost::system::error_code& error) {
    if (!m_running) {
        return;
    }

    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            LOG_DEBUG("Accept operation aborted");
        } else {
            LOG_ERROR("Accept error: " + error.message());
        }
        // 继续接受新连接
        startAccept();
        return;
    }

    try {
        // 将连接添加到连接列表
        {
            std::unique_lock<std::mutex> lock(m_connectionsMutex);
            m_connections.push_back(connection);
            m_connectionsCount++;
        }

        // 开始处理连接
        connection->start();

        LOG_INFO("New connection accepted, total connections: " + std::to_string(m_connectionsCount.load()));

        // 继续接受新连接
        startAccept();

    } catch (const std::exception& e) {
        LOG_ERROR("Error handling new connection: " + std::string(e.what()));
        connection->close();
        // 继续接受新连接
        startAccept();
    }
}
