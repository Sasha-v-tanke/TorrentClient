#pragma once

#include "config.h"

#include <mutex>
#include <iostream>
#include <sstream>
#include <thread>
#include <map>
#include <chrono>
#include <format>


class Logger {
public:
    using StreamType = std::ostream;

    Logger(StructName structureName, StreamType &output_stream = std::cout) : stream_(output_stream),
                                                                              structureName_(structureName) {
        std::lock_guard lock(mutex_);

        currentThreadId_ = std::this_thread::get_id();
        if (!threadId_.contains(currentThreadId_)) {
            if (threadCount_ == 0)threadId_[currentThreadId_] = "main";
            else threadId_[currentThreadId_] = std::to_string(threadCount_);
            threadCount_++;
        }
    }

    template<typename T>
    Logger &operator<<(const T &value) {
        buffer_ << value;
        return *this;
    }

    Logger &operator<<(std::ostream &(*manip)(std::ostream &)) {
        manip(buffer_);
        return *this;
    }

    ~Logger() {
        flush();
    }

private:
    void flush() {
        std::lock_guard lock(mutex_);
        if (!config.IsStructureEnable(structureName_))return;

//        if (threadId_[currentThreadId_].empty()) {
//            threadId_[currentThreadId_] = std::to_string(threadCount_);
//            threadCount_++;
//        }

        auto now = std::chrono::system_clock::now();
        stream_ << std::format("{:%H:%M:%S} ", now)
                << "Thread " << threadId_[currentThreadId_] << "\t["
                << toString(structureName_) << "]\t"
                << buffer_.str();
        stream_.flush();
        buffer_.str("");
        buffer_.clear();
    }

    std::ostringstream buffer_;
    StreamType &stream_;

    StructName structureName_;

    std::thread::id currentThreadId_;

    static std::mutex mutex_;
    static std::map<std::__thread_id, std::string> threadId_;
    static size_t threadCount_;
};
