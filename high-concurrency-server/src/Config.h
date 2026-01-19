#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <memory>
#include <map>
#include <vector>
#include "logger/Logger.h"

class Config {
public:
    /**
     * @brief 加载配置文件
     * @param filename 配置文件路径（YAML格式）
     * @return bool 加载是否成功
     */
    static bool load(const std::string& filename);

    /**
     * @brief 获取配置实例
     * @return Config& 配置实例引用
     */
    static Config& getInstance();

    /**
     * @brief 检查配置项是否存在
     * @param key 配置项键名（使用点分隔，如 "server.port"）
     * @return bool 配置项是否存在
     */
    bool has(const std::string& key) const;

    /**
     * @brief 获取字符串类型配置项
     * @param key 配置项键名
     * @param defaultValue 默认值
     * @return std::string 配置值
     */
    std::string getString(const std::string& key, const std::string& defaultValue = "") const;

    /**
     * @brief 获取整数类型配置项
     * @param key 配置项键名
     * @param defaultValue 默认值
     * @return int 配置值
     */
    int getInt(const std::string& key, int defaultValue = 0) const;

    /**
     * @brief 获取浮点数类型配置项
     * @param key 配置项键名
     * @param defaultValue 默认值
     * @return double 配置值
     */
    double getDouble(const std::string& key, double defaultValue = 0.0) const;

    /**
     * @brief 获取布尔类型配置项
     * @param key 配置项键名
     * @param defaultValue 默认值
     * @return bool 配置值
     */
    bool getBool(const std::string& key, bool defaultValue = false) const;

    /**
     * @brief 设置配置项（主要用于测试或动态配置）
     * @param key 配置项键名
     * @param value 配置值
     */
    void set(const std::string& key, const std::string& value);

    /**
     * @brief 重新加载配置文件
     * @param filename 配置文件路径，如果为空则使用上次加载的文件
     * @return bool 加载是否成功
     */
    bool reload(const std::string& filename = "");

    /**
     * @brief 获取服务器地址
     * @return std::string 服务器地址
     */
    std::string getServerAddress() const;

    /**
     * @brief 获取服务器端口
     * @return int 服务器端口
     */
    int getServerPort() const;

    /**
     * @brief 获取线程池大小
     * @return int 线程池大小
     */
    int getThreadPoolSize() const;

    /**
     * @brief 获取最大连接数
     * @return int 最大连接数
     */
    int getMaxConnections() const;
    
    /**
     * @brief 获取IO上下文线程数
     * @return int IO上下文线程数
     */
    int getIoContextThreads() const;

    /**
     * @brief 获取日志级别
     * @return LogLevel 日志级别
     */
    LogLevel getLogLevel() const;

    /**
     * @brief 获取日志文件路径
     * @return std::string 日志文件路径
     */
    std::string getLogFile() const;

private:
    // 单例模式相关
    Config();
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;
    Config(Config&&) = delete;
    Config& operator=(Config&&) = delete;
    
public:
    ~Config() = default;

    /**
     * @brief 内部加载配置文件
     * @param filename 配置文件路径
     * @return bool 加载是否成功
     */
    bool loadConfig(const std::string& filename);

    /**
     * @brief 解析键名，拆分层级
     * @param key 配置项键名（使用点分隔）
     * @return std::vector<std::string> 拆分后的键名部分
     */
    std::vector<std::string> parseKey(const std::string& key) const;

private:
    static std::unique_ptr<Config> m_instance;
    static std::string m_lastFilename;

    // 存储配置项的简单实现
    std::map<std::string, std::string> m_configMap;

    // 配置默认值
    static const int DEFAULT_SERVER_PORT = 8080;
    static const std::string DEFAULT_SERVER_HOST;
    static const int DEFAULT_THREAD_POOL_SIZE = 4;
    static const int DEFAULT_MAX_CONNECTIONS = 10000;
    static const int DEFAULT_IO_CONTEXT_THREADS = 4;
    static const LogLevel DEFAULT_LOG_LEVEL = LogLevel::INFO;
};

#endif // CONFIG_H
