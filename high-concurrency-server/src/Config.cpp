#include "Config.h"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

// 辅助函数声明：修剪字符串
std::string trim(const std::string& str);

// 初始化静态成员
std::unique_ptr<Config> Config::m_instance;
std::string Config::m_lastFilename;
const std::string Config::DEFAULT_SERVER_HOST = "0.0.0.0";

// 加载配置文件
bool Config::load(const std::string& filename) {
    if (filename.empty()) {
        LOG_ERROR("Config filename is empty");
        return false;
    }

    m_lastFilename = filename;
    
    auto& instance = getInstance();
    return instance.loadConfig(filename);
}

// 获取配置实例
Config& Config::getInstance() {
    if (!m_instance) {
        m_instance.reset(new Config());
    }
    return *m_instance;
}

// 检查配置项是否存在
bool Config::has(const std::string& key) const {
    return m_configMap.find(key) != m_configMap.end();
}

// 获取字符串类型配置项
std::string Config::getString(const std::string& key, const std::string& defaultValue) const {
    auto it = m_configMap.find(key);
    if (it != m_configMap.end()) {
        return it->second;
    }
    return defaultValue;
}

// 获取整数类型配置项
int Config::getInt(const std::string& key, int defaultValue) const {
    auto it = m_configMap.find(key);
    if (it != m_configMap.end()) {
        try {
            return std::stoi(it->second);
        } catch (const std::exception& e) {
            LOG_WARN("Failed to convert config value to int: " + std::string(e.what()));
        }
    }
    return defaultValue;
}

// 获取浮点数类型配置项
double Config::getDouble(const std::string& key, double defaultValue) const {
    auto it = m_configMap.find(key);
    if (it != m_configMap.end()) {
        try {
            return std::stod(it->second);
        } catch (const std::exception& e) {
            LOG_WARN("Failed to convert config value to double: " + std::string(e.what()));
        }
    }
    return defaultValue;
}

// 获取布尔类型配置项
bool Config::getBool(const std::string& key, bool defaultValue) const {
    auto it = m_configMap.find(key);
    if (it != m_configMap.end()) {
        std::string value = it->second;
        std::transform(value.begin(), value.end(), value.begin(), ::tolower);
        
        if (value == "true" || value == "yes" || value == "1") {
            return true;
        } else if (value == "false" || value == "no" || value == "0") {
            return false;
        }
    }
    return defaultValue;
}

// 设置配置项
void Config::set(const std::string& key, const std::string& value) {
    m_configMap[key] = value;
}

// 重新加载配置文件
bool Config::reload(const std::string& filename) {
    std::string fileToLoad = filename.empty() ? m_lastFilename : filename;
    if (fileToLoad.empty()) {
        LOG_ERROR("No config file specified for reload");
        return false;
    }
    
    // 清空现有配置
    m_configMap.clear();
    
    return loadConfig(fileToLoad);
}

// 获取服务器地址
std::string Config::getServerAddress() const {
    return getString("server.host", DEFAULT_SERVER_HOST);
}

// 获取服务器端口
int Config::getServerPort() const {
    return getInt("server.port", DEFAULT_SERVER_PORT);
}

// 获取线程池大小
int Config::getThreadPoolSize() const {
    return getInt("server.thread_pool_size", DEFAULT_THREAD_POOL_SIZE);
}

// 获取最大连接数
int Config::getMaxConnections() const {
    return getInt("server.max_connections", DEFAULT_MAX_CONNECTIONS);
}

// 获取IO上下文线程数
int Config::getIoContextThreads() const {
    return getInt("server.io_context_threads", DEFAULT_IO_CONTEXT_THREADS);
}

// 获取日志级别
LogLevel Config::getLogLevel() const {
    std::string levelStr = getString("log.level", "info");
    std::transform(levelStr.begin(), levelStr.end(), levelStr.begin(), ::tolower);
    
    if (levelStr == "debug") return LogLevel::DEBUG;
    if (levelStr == "info") return LogLevel::INFO;
    if (levelStr == "warn" || levelStr == "warning") return LogLevel::WARN;
    if (levelStr == "error") return LogLevel::ERROR;
    if (levelStr == "fatal") return LogLevel::FATAL;
    
    return DEFAULT_LOG_LEVEL;
}

// 获取日志文件路径
std::string Config::getLogFile() const {
    return getString("log.file");
}

// 构造函数
Config::Config() {
    // 设置默认配置
    set("server.host", DEFAULT_SERVER_HOST);
    set("server.port", std::to_string(DEFAULT_SERVER_PORT));
    set("server.thread_pool_size", std::to_string(DEFAULT_THREAD_POOL_SIZE));
    set("server.max_connections", std::to_string(DEFAULT_MAX_CONNECTIONS));
    set("server.io_context_threads", std::to_string(DEFAULT_IO_CONTEXT_THREADS));
    set("log.level", "info");
    set("log.file", "");
}

// 内部加载配置文件
bool Config::loadConfig(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open config file: " + filename);
        return false;
    }

    std::string line;
    std::string currentSection;
    int lineNumber = 0;

    while (std::getline(file, line)) {
        lineNumber++;
        
        // 移除空白字符
        line = trim(line);
        
        // 跳过空行和注释
        if (line.empty() || line[0] == '#') {
            continue;
        }

        // 处理节标题（如 [server]）
        if (line[0] == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            currentSection = trim(currentSection);
            continue;
        }

        // 处理键值对（如 port = 8080）
        size_t eqPos = line.find('=');
        if (eqPos != std::string::npos) {
            std::string key = trim(line.substr(0, eqPos));
            std::string value = trim(line.substr(eqPos + 1));

            // 如果有当前节，添加节前缀
            if (!currentSection.empty()) {
                key = currentSection + "." + key;
            }

            // 存储配置项
            set(key, value);
            LOG_DEBUG("Loaded config: " + key + " = " + value);
        } else {
            LOG_WARN("Invalid config line at " + filename + ":" + std::to_string(lineNumber));
        }
    }

    file.close();
    LOG_INFO("Config loaded successfully from " + filename);
    return true;
}

// 解析键名（简单实现，直接使用完整键名）
std::vector<std::string> Config::parseKey(const std::string& key) const {
    std::vector<std::string> result;
    result.push_back(key);
    return result;
}

// 辅助函数：修剪字符串
std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}
