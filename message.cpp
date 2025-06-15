#include "message.h"

Message Message::Parse(const std::string &messageString) {
    Message msg;
    if (messageString.empty()) {
        msg.id = MessageId::KeepAlive;
        msg.messageLength = 0;
        msg.payload = "";
        return msg;
    }
    auto messageId = static_cast<uint8_t>(messageString[0]);
    msg.id = static_cast<MessageId>(messageId);

    if (messageString.size() > 1) {
        msg.payload = messageString.substr(1);
    } else {
        msg.payload = "";
    }
    msg.messageLength = messageString.size();
    return msg;
}

Message Message::Init(MessageId id, const std::string &payload) {
    return {id, 1 + payload.size(), payload};
}

std::string Message::ToString() const {
    //todo check
    if (id == MessageId::KeepAlive) {
        return {4, '\0'};
    }
    std::string result;
    auto len = static_cast<uint32_t>(messageLength);
    result.push_back(static_cast<char>((len >> 24) & 0xFF));
    result.push_back(static_cast<char>((len >> 16) & 0xFF));
    result.push_back(static_cast<char>((len >> 8) & 0xFF));
    result.push_back(static_cast<char>(len & 0xFF));
    result.push_back(static_cast<char>(id));
    result += payload;
    return std::move(result);
}