#pragma once

#include "byte_tools.h"
#include "logger.h"
#include "peer.h"
#include "config.h"

#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdexcept>
#include <cstring>
#include <iostream>
#include <chrono>
#include <netinet/in.h>
#include <fcntl.h>
#include <sys/poll.h>
#include <string>
#include <unistd.h>
#include <shared_mutex>

class TcpConnect {
public:
    TcpConnect(std::chrono::milliseconds connectTimeout,
               std::chrono::milliseconds readTimeout,
               std::chrono::milliseconds sendTimeout);

    ~TcpConnect();

    void CreateConnection(const std::string &ip, int port);

    void SendData(const std::string &data) const;

    std::string ReceiveData(size_t bufferSize = 0) const;

    void CloseConnection();

    const std::string &GetIp() const;

    int GetPort() const;

private:
    std::string ip_;
    int port_ = 0;
    int sock_ = -1;
    bool connected_ = false;
    std::chrono::milliseconds connectTimeout_, readTimeout_, sendTimeout_;
    mutable std::shared_mutex mutex_;
};
