#pragma once

#include "byte_tools.h"
#include "logger.h"
#include "peer.h"
#include "config.h"
#include "rated_list.h"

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
               std::chrono::milliseconds sendTimeout,
               std::shared_ptr<RatedPeerList> &ratedList);

    ~TcpConnect();

    void CreateConnection(const Peer &peer);

    void SendData(const std::string &data);

    std::string ReceiveData(size_t bufferSize = 0);

    void CloseConnection();

private:
    Peer peer_;
    int sock_ = -1;
    std::chrono::milliseconds connectTimeout_, readTimeout_, sendTimeout_;
    std::shared_ptr<RatedPeerList> &ratedList_;
    mutable std::shared_mutex mutex_;

    void Success() const {
        Logger(TcpConnectStruct) << "Success\n";
        ratedList_->UpdatePeerRating(peer_, true);
    }

    void Fail() {
//        CloseConnection();
        ratedList_->UpdatePeerRating(peer_, false);
    }
};
