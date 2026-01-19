#include "Logger.h"

#include <iomanip>
#include <sstream>
#include <ctime>
#include <cstdlib>
#include <cstring>
#include <mutex>

// 初始化静态成员
std::once_flag Logger::m_initFlag;
std::unique_ptr<Logger> Logger::m_instance;

// 初始化日志系统
void Logger::init(const std::string& logFile, LogLevel level) {
    std::call_once(m_initFlag, [logFile, level]() {
        auto& instance = getInstance();
        instance.m_initialized = true;
        instance.m_logLevel = level;

        if (!logFile.empty()) {
            instance.m_logFile.open(logFile, std::ios::app);
            if (!instance.m_logFile.is_open()) {
                std::cerr << "Failed to open log file: " << logFile << std::endl;
            }
        }

        instance.doLog(LogLevel::INFO, "Logger initialized", __FILE__, __LINE__, __func__);
    });
}

// 关闭日志系统
void Logger::shutdown() {
    if (m_instance) {
        getInstance().doLog(LogLevel::INFO, "Logger shutting down", __FILE__, __LINE__, __func__);
        m_instance.reset();
    }
}

// 记录日志
void Logger::log(LogLevel level, const std::string& message,
                const char* file, int line, const char* function) {
    if (isLevelEnabled(level)) {
        getInstance().doLog(level, message, file, line, function);
    }
}

// 设置日志级别
void Logger::setLogLevel(LogLevel level) {
    getInstance().m_logLevel = level;
}

// 检查日志级别是否启用
bool Logger::isLevelEnabled(LogLevel level) {
    return level >= getInstance().m_logLevel;
}

// 获取单例实例
Logger& Logger::getInstance() {
    if (!m_instance) {
        m_instance.reset(new Logger());
    }
    return *m_instance;
}

// 构造函数
Logger::Logger() : m_initialized(false), m_logLevel(LogLevel::INFO) {
    // 创建日志目录（如果需要）
    // 这里可以根据日志文件路径创建目录
}

// 析构函数
Logger::~Logger() {
    if (m_logFile.is_open()) {
        m_logFile.close();
    }
}

// 内部日志记录函数
void Logger::doLog(LogLevel level, const std::string& message,
                  const char* file, int line, const char* function) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::string formattedMessage = formatMessage(level, message, file, line, function);

    // 输出到控制台
    std::ostream& output = (level >= LogLevel::ERROR) ? std::cerr : std::cout;
    output << formattedMessage << std::endl;

    // 输出到文件
    if (m_logFile.is_open()) {
        m_logFile << formattedMessage << std::endl;
        m_logFile.flush();
    }

    // 如果是FATAL级别，记录后退出程序
    if (level == LogLevel::FATAL) {
        abort();
    }
}

// 格式化日志消息
std::string Logger::formatMessage(LogLevel level, const std::string& message,
                                 const char* file, int line, const char* function) {
    std::stringstream ss;
    
    // 时间戳
    ss << "[" << getCurrentTime() << "]";
    
    // 日志级别
    ss << "[" << std::setw(5) << std::left << levelToString(level) << "]";
    
    // 线程ID
    ss << "[TID:" << std::this_thread::get_id() << "]";
    
    // 源文件信息（如果提供）
    if (file && line > 0) {
        // 只保留文件名，不保留路径
        const char* filename = strrchr(file, '/');
        filename = filename ? filename + 1 : file;
        
        ss << "[" << filename << ":" << line;
        
        if (function) {
            ss << "," << function;
        }
        
        ss << "]";
    }
    
    // 日志消息
    ss << " " << message;
    
    return ss.str();
}

// 获取当前时间字符串
std::string Logger::getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
    
    // 添加上毫秒
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    ss << "." << std::setfill('0') << std::setw(3) << ms.count();
    
    return ss.str();
}

// 将日志级别转换为字符串
std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARN: return "WARN";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::FATAL: return "FATAL";
        default: return "UNKNOWN";
    }
}
