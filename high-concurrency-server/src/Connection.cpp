#include "Connection.h"

Connection::Connection(Server& server, boost::asio::ip::tcp::socket socket)
    : m_server(server),
      m_socket(std::move(socket)),
      m_reading(false),
      m_writing(false),
      m_closed(false) {
    try {
        boost::asio::ip::tcp::endpoint remoteEndpoint = m_socket.remote_endpoint();
        LOG_INFO("New connection from " + remoteEndpoint.address().to_string() + ":" + std::to_string(remoteEndpoint.port()));
    } catch (const boost::system::system_error& e) {
        LOG_ERROR("Failed to get remote endpoint: " + std::string(e.what()));
    }
}

Connection::~Connection() {
    if (isOpen()) {
        close();
    }
    LOG_INFO("Connection closed");
}

void Connection::start() {
    if (m_closed) {
        return;
    }
    startRead();
}

void Connection::close() {
    if (m_closed) {
        return;
    }

    m_closed = true;
    
    boost::system::error_code ec;
    m_socket.close(ec);
    if (ec) {
        LOG_ERROR("Error closing socket: " + ec.message());
    }
}

bool Connection::isOpen() const {
    return !m_closed && m_socket.is_open();
}

boost::asio::ip::tcp::endpoint Connection::getRemoteEndpoint() const {
    try {
        return m_socket.remote_endpoint();
    } catch (const boost::system::system_error& e) {
        LOG_ERROR("Failed to get remote endpoint: " + std::string(e.what()));
        return boost::asio::ip::tcp::endpoint{};
    }
}

boost::asio::ip::tcp::endpoint Connection::getLocalEndpoint() const {
    try {
        return m_socket.local_endpoint();
    } catch (const boost::system::system_error& e) {
        LOG_ERROR("Failed to get local endpoint: " + std::string(e.what()));
        return boost::asio::ip::tcp::endpoint{};
    }
}

Server& Connection::getServer() {
    return m_server;
}

boost::asio::ip::tcp::socket& Connection::getSocket() {
    return m_socket;
}

void Connection::startRead() {
    if (m_closed || m_reading) {
        return;
    }

    m_reading = true;
    m_socket.async_read_some(
        boost::asio::buffer(m_buffer),
        [self = shared_from_this()](const boost::system::error_code& error, std::size_t bytesTransferred) {
            self->handleRead(error, bytesTransferred);
        }
    );
}

void Connection::handleRead(const boost::system::error_code& error, std::size_t bytesTransferred) {
    m_reading = false;

    if (m_closed) {
        return;
    }

    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            LOG_DEBUG("Read operation aborted");
        } else if (error == boost::asio::error::eof) {
            LOG_INFO("Connection closed by client");
        } else {
            LOG_ERROR("Read error: " + error.message());
        }
        close();
        return;
    }

    // 将读取到的数据追加到请求数据中
    m_requestData.append(m_buffer.data(), bytesTransferred);

    // 简单的HTTP请求解析：检查是否包含完整的请求（以\r\n\r\n结尾）
    std::size_t endOfHeader = m_requestData.find("\r\n\r\n");
    if (endOfHeader != std::string::npos) {
        // 处理请求
        std::string request = m_requestData;
        m_requestData.clear();
        
        // 使用线程池处理请求
        getServer().getThreadPool().submit([self = shared_from_this(), request]() {
            self->handleRequest(request);
        });
    }

    // 继续读取数据
    startRead();
}

void Connection::handleRequest(const std::string& requestData) {
    try {
        // 简单的HTTP请求解析
        LOG_DEBUG("Received request:\n" + requestData);

        // 解析请求行
        std::size_t firstSpace = requestData.find(' ');
        std::size_t secondSpace = requestData.find(' ', firstSpace + 1);
        
        if (firstSpace == std::string::npos || secondSpace == std::string::npos) {
            // 无效的请求行
            sendResponse(formatResponse("Bad Request", 400));
            return;
        }

        std::string method = requestData.substr(0, firstSpace);
        std::string path = requestData.substr(firstSpace + 1, secondSpace - firstSpace - 1);

        // 简单的路由处理
        std::string responseContent;
        int statusCode = 200;
        std::string contentType = "text/plain";

        if (path == "/") {
            responseContent = "Welcome to High-Concurrency Server!\n";
            responseContent += "Server time: " + std::to_string(std::time(nullptr)) + "\n";
            responseContent += "Method: " + method + "\n";
        } else if (path == "/health") {
            responseContent = "OK\n";
        } else if (path == "/info") {
            responseContent = "Server Info:\n";
            responseContent += "- Version: 1.0.0\n";
            responseContent += "- Protocol: HTTP\n";
            responseContent += "- Status: Running\n";
        } else {
            responseContent = "Not Found\n";
            statusCode = 404;
        }

        // 发送响应
        sendResponse(formatResponse(responseContent, statusCode, contentType));

    } catch (const std::exception& e) {
        LOG_ERROR("Error handling request: " + std::string(e.what()));
        sendResponse(formatResponse("Internal Server Error", 500));
    } catch (...) {
        LOG_ERROR("Unknown error handling request");
        sendResponse(formatResponse("Internal Server Error", 500));
    }
}

void Connection::sendResponse(const std::string& response) {
    if (m_closed || !m_socket.is_open()) {
        return;
    }

    // 异步发送响应
    m_writing = true;
    boost::asio::async_write(
        m_socket,
        boost::asio::buffer(response),
        [self = shared_from_this()](const boost::system::error_code& error, std::size_t bytesTransferred) {
            self->handleWrite(error, bytesTransferred);
        }
    );
}

void Connection::handleWrite(const boost::system::error_code& error, std::size_t bytesTransferred) {
    m_writing = false;

    if (m_closed) {
        return;
    }

    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            LOG_DEBUG("Write operation aborted");
        } else {
            LOG_ERROR("Write error: " + error.message());
        }
        close();
        return;
    }

    LOG_DEBUG("Sent response, " + std::to_string(bytesTransferred) + " bytes");
}

std::string Connection::formatResponse(const std::string& content, int statusCode, const std::string& contentType) {
    std::ostringstream response;
    
    // 状态行
    response << "HTTP/1.1 " << statusCode << " ";
    switch (statusCode) {
        case 200: response << "OK";
            break;
        case 400: response << "Bad Request";
            break;
        case 404: response << "Not Found";
            break;
        case 500: response << "Internal Server Error";
            break;
        default: response << "Unknown";
    }
    response << "\r\n";
    
    // 响应头
    response << "Content-Type: " << contentType << "; charset=utf-8\r\n";
    response << "Content-Length: " << content.length() << "\r\n";
    response << "Connection: keep-alive\r\n";
    response << "Server: High-Concurrency-Server/1.0.0\r\n";
    response << "\r\n";
    
    // 响应体
    response << content;
    
    return response.str();
}
