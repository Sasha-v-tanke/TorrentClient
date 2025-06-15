#pragma once

#include "byte_tools.h"

#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <sstream>
#include <variant>
#include <stack>

namespace Bencode {
    struct BencodeValue;

    using String = std::string;
    using Int = std::int64_t;
    using List = std::vector<BencodeValue>;
    using Map = std::map<String, BencodeValue>;

    struct BencodeValue : std::variant<String, Int, List, Map> {
        using variant::variant;
    };

    std::pair<BencodeValue, String> decodeBencode(const std::string &data);
}
