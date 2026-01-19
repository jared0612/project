#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <thread>
#include <iostream>
#include <chrono>

// 日志级别枚举
enum class LogLevel {
    DEBUG,
    INFO,
    WARN,
    ERROR,
    FATAL
};

class Logger {
public:
    /**
     * @brief 初始化日志系统
     * @param logFile 日志文件路径，为空则只输出到控制台
     * @param level 日志级别阈值，默认INFO
     */
    static void init(const std::string& logFile = "", LogLevel level = LogLevel::INFO);

    /**
     * @brief 关闭日志系统，释放资源
     */
    static void shutdown();

    /**
     * @brief 记录日志
     * @param level 日志级别
     * @param message 日志消息
     * @param file 源文件名称（自动填充）
     * @param line 行号（自动填充）
     * @param function 函数名称（自动填充）
     */
    static void log(LogLevel level, const std::string& message,
                   const char* file = nullptr, int line = 0, const char* function = nullptr);

    /**
     * @brief 设置日志级别
     * @param level 新的日志级别
     */
    static void setLogLevel(LogLevel level);

    /**
     * @brief 检查指定级别是否会被记录
     * @param level 日志级别
     * @return bool 是否会被记录
     */
    static bool isLevelEnabled(LogLevel level);

private:
    // 单例模式相关
    Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;
    
public:
    ~Logger();

    static Logger& getInstance();

    /**
     * @brief 内部日志记录函数
     * @param level 日志级别
     * @param message 日志消息
     * @param file 源文件名称
     * @param line 行号
     * @param function 函数名称
     */
    void doLog(LogLevel level, const std::string& message,
              const char* file = nullptr, int line = 0, const char* function = nullptr);

    /**
     * @brief 格式化日志消息
     * @param level 日志级别
     * @param message 日志消息
     * @param file 源文件名称
     * @param line 行号
     * @param function 函数名称
     * @return std::string 格式化后的日志消息
     */
    std::string formatMessage(LogLevel level, const std::string& message,
                             const char* file = nullptr, int line = 0, const char* function = nullptr);

    /**
     * @brief 获取当前时间字符串
     * @return std::string 当前时间字符串
     */
    std::string getCurrentTime();

    /**
     * @brief 将日志级别转换为字符串
     * @param level 日志级别
     * @return std::string 日志级别字符串
     */
    std::string levelToString(LogLevel level);

private:
    static std::once_flag m_initFlag;
    static std::unique_ptr<Logger> m_instance;

    std::ofstream m_logFile;
    LogLevel m_logLevel;
    std::mutex m_mutex;
    bool m_initialized;
};

// 日志宏定义
#define LOG_DEBUG(msg) Logger::log(LogLevel::DEBUG, msg, __FILE__, __LINE__, __func__)
#define LOG_INFO(msg) Logger::log(LogLevel::INFO, msg, __FILE__, __LINE__, __func__)
#define LOG_WARN(msg) Logger::log(LogLevel::WARN, msg, __FILE__, __LINE__, __func__)
#define LOG_ERROR(msg) Logger::log(LogLevel::ERROR, msg, __FILE__, __LINE__, __func__)
#define LOG_FATAL(msg) Logger::log(LogLevel::FATAL, msg, __FILE__, __LINE__, __func__)

// 条件日志宏
#define LOG_DEBUG_IF(cond, msg) if(cond) Logger::log(LogLevel::DEBUG, msg, __FILE__, __LINE__, __func__)
#define LOG_INFO_IF(cond, msg) if(cond) Logger::log(LogLevel::INFO, msg, __FILE__, __LINE__, __func__)
#define LOG_WARN_IF(cond, msg) if(cond) Logger::log(LogLevel::WARN, msg, __FILE__, __LINE__, __func__)
#define LOG_ERROR_IF(cond, msg) if(cond) Logger::log(LogLevel::ERROR, msg, __FILE__, __LINE__, __func__)
#define LOG_FATAL_IF(cond, msg) if(cond) Logger::log(LogLevel::FATAL, msg, __FILE__, __LINE__, __func__)

#endif // LOGGER_H
