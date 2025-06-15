#include "byte_tools.h"

int BytesToInt(std::string_view bytes) {
    return (static_cast<unsigned char>(bytes[0]) << 24) |
           (static_cast<unsigned char>(bytes[1]) << 16) |
           (static_cast<unsigned char>(bytes[2]) << 8) |
           static_cast<unsigned char>(bytes[3]);
}


std::string CalculateSHA1(const std::string &msg) {
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1(reinterpret_cast<const unsigned char *>(msg.c_str()), msg.size(), hash);
    return {reinterpret_cast<char *>(hash), SHA_DIGEST_LENGTH};
}

std::string HexEncode(const std::string &input) {
    std::string result = "Bytes (";
    result += std::to_string(input.size()) + "): [";
    for (size_t i = 0; i < input.size(); ++i) {
        if (i != 0) result += ", ";
        result += std::to_string(static_cast<int>(static_cast<unsigned char>(input[i])));
        if (i == 9 && input.size() > 10) {
            result += ", ... ";
            break;
        }
    }
    result += "]";
    assert(!result.empty());
    return std::move(result);
}