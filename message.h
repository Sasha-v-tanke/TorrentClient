#pragma once

#include "byte_tools.h"

#include <cstdint>
#include <string>
#include <sstream>

enum class MessageId : uint8_t {
    Choke = 0,
    Unchoke,
    Interested,
    NotInterested,
    Have,
    BitField,
    Request,
    Piece,
    Cancel,
    Port,
    KeepAlive,
};

struct Message {
    MessageId id;
    size_t messageLength;
    std::string payload;

    static Message Parse(const std::string &messageString);

    static Message Init(MessageId id, const std::string &payload);

    std::string ToString() const;
};
