#include "tcp_connect.h"
#include "byte_tools.h"

#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdexcept>
#include <cstring>
#include <iostream>
#include <chrono>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/poll.h>
#include <limits>
#include <utility>

TcpConnect::TcpConnect(std::chrono::milliseconds connectTimeout,
                       std::chrono::milliseconds readTimeout, std::chrono::milliseconds sendTimeout)
        : connectTimeout_(connectTimeout), readTimeout_(readTimeout), sendTimeout_(sendTimeout) {}

TcpConnect::~TcpConnect() {
    CloseConnection();
}

void TcpConnect::CreateConnection(const std::string &ip, int port) {
    std::lock_guard lock(mutex_);
    if (sock_ >= 0) {
        close(sock_);
        sock_ = -1;
    }
    ip_ = ip;
    port_ = port;

    sock_ = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_ < 0) {
        throw std::runtime_error("Socket creation failed");
    }

    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port_);

    if (inet_pton(AF_INET, ip_.c_str(), &serv_addr.sin_addr) <= 0) {
        throw std::runtime_error("Invalid address");
    }

    int flags = fcntl(sock_, F_GETFL, 0);
    fcntl(sock_, F_SETFL, flags | O_NONBLOCK);

    connect(sock_, (struct sockaddr *) &serv_addr, sizeof(serv_addr));

    pollfd pfd{};
    pfd.fd = sock_;
    pfd.events = POLLOUT;

    int pollResult = poll(&pfd, 1, connectTimeout_.count());
    if (pollResult <= 0) {
        throw std::runtime_error("Connection timeout");
    }

    int so_error;
    socklen_t len = sizeof(so_error);
    getsockopt(sock_, SOL_SOCKET, SO_ERROR, &so_error, &len);
    if (so_error != 0) {
        throw std::runtime_error("Connection failed");
    }

    flags = fcntl(sock_, F_GETFL, 0);
    fcntl(sock_, F_SETFL, flags & ~O_NONBLOCK);
}

void TcpConnect::SendData(const std::string &data) const {
    std::lock_guard lock(mutex_);
    if (sock_ < 0) {
        throw std::runtime_error("Socket not connected");
    }

    ssize_t sent = send(sock_, data.data(), data.size(), 0);
    if (sent != static_cast<ssize_t>(data.size())) {
        throw std::runtime_error("Failed to send data");
    }
}

std::string TcpConnect::ReceiveData(size_t bufferSize) const {
    std::lock_guard lock(mutex_);
    if (sock_ < 0) {
        throw std::runtime_error("Socket not connected");
    }

    pollfd pfd{};
    pfd.fd = sock_;
    pfd.events = POLLIN;

    int pollResult = poll(&pfd, 1, readTimeout_.count());
    if (pollResult <= 0) {
        throw std::runtime_error("Receive timeout");
    }

    if (bufferSize == 0) {
        std::string lengthBytes(4, '\0');
        ssize_t received = recv(sock_, lengthBytes.data(), 4, MSG_WAITALL);
        if (received != 4) {
            throw std::runtime_error("Failed to receive message length");
        }
        bufferSize = BytesToInt(lengthBytes);
    }

    std::string data(bufferSize, '\0');
    ssize_t received = recv(sock_, data.data(), bufferSize, MSG_WAITALL);
    if (received != static_cast<ssize_t>(bufferSize)) {
        throw std::runtime_error("Failed to receive data");
    }

    return data;
}

void TcpConnect::CloseConnection() {
    std::lock_guard lock(mutex_);
    if (sock_ >= 0) {
        close(sock_);
        sock_ = -1;
    }
}

const std::string &TcpConnect::GetIp() const {
    return ip_;
}

int TcpConnect::GetPort() const {
    return port_;
}