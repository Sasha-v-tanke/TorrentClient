#include "logger.h"

std::mutex Logger::mutex_;
size_t Logger::threadCount_ = 0;
std::map<std::__thread_id, std::string> Logger::threadId_;