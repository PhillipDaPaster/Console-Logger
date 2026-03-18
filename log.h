
// this is shitcode but it works i will be adding more later
#pragma once
#include <string>
#include <format>
#include <iostream>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <deque>

namespace Framework {

    enum class LogLevel {
        Info,
        Debug,
        Warning,
        Error
    };

    inline constexpr std::string_view GetPrefix(LogLevel level) {
        switch (level) {
            case LogLevel::Info:    return "\x1b[92mINFO \x1b[0m";   // Green
            case LogLevel::Debug:   return "\x1b[94mDEBUG\x1b[0m";  // Blue
            case LogLevel::Warning: return "\x1b[93mWARN \x1b[0m";  // Yellow
            case LogLevel::Error:   return "\x1b[91mERROR\x1b[0m";  // Red
            default:                return "\x1b[97mLOG\x1b[0m";    // White
        }
    }

    inline std::string GetCurrentTimeB() {
        auto now = std::chrono::system_clock::now();
        std::time_t tc = std::chrono::system_clock::to_time_t(now);
        std::tm tm;
        localtime_s(&tm, &tc);

        char buffer[16]; // "HH:MM AM\0"
        std::strftime(buffer, sizeof(buffer), "%I:%M %p", &tm);

        return std::format("\x1b[90m{}\x1b[0m", buffer);
    }

    inline std::string ShortFilePath(std::string_view file) {
        size_t last = file.find_last_of("\\/");
        if (last == std::string::npos) return std::string(file);
        size_t second = file.find_last_of("\\/", last - 1);
        return std::string(file.substr((second == std::string::npos ? 0 : second + 1)));
    }

    class Logger {
    public:
        template<typename... Args>
        static void Persistent(const char* file, int line, const char* func, std::string_view fmt, Args&&... args) {
            AddLog(true, LogLevel::Info, file, line, func, fmt, std::forward<Args>(args)...);
        }

        template<typename... Args>
        static void Log(LogLevel level, const char* file, int line, const char* func, std::string_view fmt, Args&&... args) {
            AddLog(false, level, file, line, func, fmt, std::forward<Args>(args)...);
        }

        template<typename... Args>
        static void Info(const char* f, int l, const char* fn, std::string_view fmt, Args&&... args) {
            Log(LogLevel::Info, f, l, fn, fmt, std::forward<Args>(args)...);
        }
        template<typename... Args>
        static void Debug(const char* f, int l, const char* fn, std::string_view fmt, Args&&... args) {
            Log(LogLevel::Debug, f, l, fn, fmt, std::forward<Args>(args)...);
        }
        template<typename... Args>
        static void Warning(const char* f, int l, const char* fn, std::string_view fmt, Args&&... args) {
            Log(LogLevel::Warning, f, l, fn, fmt, std::forward<Args>(args)...);
        }
        template<typename... Args>
        static void Error(const char* f, int l, const char* fn, std::string_view fmt, Args&&... args) {
            Log(LogLevel::Error, f, l, fn, fmt, std::forward<Args>(args)...);
        }

        static void Log(std::string_view message) {
            Log(LogLevel::Info, __FILE__, __LINE__, __func__, "{}", message);
        }

        static void Draw() {
            std::deque<std::string> persistCopy;
            std::deque<std::string> normalCopy;

            { 
                std::scoped_lock lock(m_Mutex);
                persistCopy = m_PersistentLogs;
                normalCopy = m_NormalLogs;
            }

            size_t longest = 0;
            for (auto& msg : persistCopy) {
                longest = max(longest, msg.size());
                std::cout << msg << "\n";
            }

            if (!persistCopy.empty())
                std::cout << std::string(longest, '-') << "\n";

            for (auto& msg : normalCopy)
                std::cout << msg << "\n";
        }

        static void ClearNormalLogs() {
            std::scoped_lock lock(m_Mutex);
            m_NormalLogs.clear();
        }

    private:
        template<typename... Args>
        static void AddLog(bool persistent, LogLevel level, const char* file, int line, const char* func, std::string_view fmt, Args&&... args) {
            std::scoped_lock lock(m_Mutex);

            std::string message = std::vformat(fmt, std::make_format_args(args...));
            std::string timestamp = GetCurrentTimeB();
            std::string filepath = ShortFilePath(file);

            std::string finalLog = std::format(
                "{} {} {} \x1b[90m{}:{}\x1b[0m \x1b[97m{}\x1b[0m",
                timestamp,
                GetPrefix(level),
                persistent ? "\x1b[97mpersist:\x1b[0m" : "\x1b[97mlog:\x1b[0m",
                filepath,
                line,
                message
            );

            if (persistent)
                m_PersistentLogs.push_back(std::move(finalLog));
            else
                m_NormalLogs.push_back(std::move(finalLog));
        }

        static inline std::mutex m_Mutex;
        static inline std::deque<std::string> m_PersistentLogs;
        static inline std::deque<std::string> m_NormalLogs;
    };

#define LOG_PERSISTENT(fmt, ...) Framework::Logger::Persistent(__FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)    Framework::Logger::Info(__FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define LOG_DEBUG(fmt, ...)   Framework::Logger::Debug(__FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)    Framework::Logger::Warning(__FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...)   Framework::Logger::Error(__FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define LOG(msg)              Framework::Logger::Log(msg)

} // namespace Framework
