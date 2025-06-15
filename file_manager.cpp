#include "file_manager.h"

FileManager::FileManager(size_t limit) : limit_(limit) {}

WriterPtr FileManager::Get(const std::filesystem::path &path) {

    std::lock_guard lock(mutex_);

    if (files_.contains(path)) {

        auto it = std::find(order_.begin(), order_.end(), path);
        order_.splice(order_.begin(), order_, it);

    } else if (order_.size() < limit_) {

        order_.push_front(path);
        files_[path] = std::make_shared<Writer>();
        files_[path]->Open(path);

    } else {

        files_.erase(order_.back());
        order_.pop_back();
        order_.push_front(path);
        files_[path] = std::make_shared<Writer>();
        files_[path]->Open(path);

    }

    return files_[path];
}