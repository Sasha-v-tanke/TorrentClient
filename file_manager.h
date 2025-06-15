#pragma once

#include "logger.h"

#include <map>
#include <filesystem>
#include <fstream>
#include <list>
#include <mutex>

class Writer {
public:
    void Open(const std::filesystem::path &path) {
        std::lock_guard lock(mutex_);

        if (stream_.is_open()) return;

        if (!std::filesystem::exists(path.parent_path())) CreateDirectory(path.parent_path());

        stream_.open(path, std::ios::binary | std::ios::out);

        if (!stream_.is_open())
            throw std::runtime_error("Failed to open " + path.string());


        Logger(WriterStruct) << "Open file " << path << std::endl;
    }

    void CreateDirectory(const std::filesystem::path &path) const {
        if (!std::filesystem::exists(path.parent_path()))
            CreateDirectory(path.parent_path());
        std::filesystem::create_directories(path);
        Logger(FileManagerStruct) << "Create " << path << std::endl;
    }

    void CreateFile(size_t length) {
        std::lock_guard lock(mutex_);

        if (!stream_.is_open()) return;

        stream_.seekp((long long) length - 1);
        stream_.write("\0", 1);
        stream_.flush();
    }

    void Write(size_t pos, const char *data, size_t length) {
        std::lock_guard lock(mutex_);

        if (!stream_.is_open()) return;

        stream_.seekp((long) pos);
        stream_.write(data, (long) length);
        stream_.flush();
    }

    ~Writer() {
        if (stream_.is_open())
            stream_.close();
    }

private:
    std::ofstream stream_;
    std::mutex mutex_;
};


using WriterPtr = std::shared_ptr<Writer>;


class FileManager {
public:
    explicit FileManager(size_t limit);

    WriterPtr Get(const std::filesystem::path &path);

private:
    std::map<std::filesystem::path, WriterPtr> files_;
    std::list<std::filesystem::path> order_;
    size_t limit_;
    std::mutex mutex_;
};