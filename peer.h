#pragma once

#include <string>
#include <atomic>

struct Peer {
    std::string ip;
    int port;
//    std::atomic<int> rating = 0;

    bool operator==(const Peer &other) const {
        return ip == other.ip && port == other.port;
    }

    bool operator<(const Peer &other) const {
        return std::make_pair(ip, port) < std::make_pair(other.ip, other.port);
    }
};