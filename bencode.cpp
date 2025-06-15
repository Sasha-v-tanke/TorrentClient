#include "bencode.h"

namespace Bencode {
    std::pair<BencodeValue, String> decodeBencode(const std::string &data) {
        size_t pos = 0;
        std::string item;
        BencodeValue val;
        std::stack<String> keys;
        String info_hash;
        size_t start = 0;
        std::stack<BencodeValue> st;
        int depth = 0;
        while (pos < data.size()) {
            item = "";
            if (data[pos] == 'i') {
                pos++;
                int sign = 1;
                if (data[pos] == '-') {
                    sign *= -1;
                    pos++;
                }
                Int cnt = 0;
                while (isdigit(data[pos])) {
                    cnt = cnt * 10 + (data[pos] - '0');
                    pos++;
                }
                val = cnt * sign;
            } else if (data[pos] == 'd') {
                st.emplace(Map());
                depth++;
                pos++;
                continue;
            } else if (data[pos] == 'l') {
                st.emplace(List());
                pos++;
                continue;
            } else if (data[pos] == 'e') {
                if (st.size() == 1) {
                    return make_pair(st.top(), CalculateSHA1(info_hash));
                }

                val = st.top();
                st.pop();

                if (std::get_if<Map>(&val))
                    depth--;
            } else if (isdigit(data[pos])) {
                Int cnt = 0;
                while (isdigit(data[pos])) {
                    cnt = 10 * cnt + (data[pos] - '0');
                    pos++;
                }
                pos++;
                item = data.substr(pos, cnt);
                pos += cnt - 1;
                val = item;
            }

            if (auto *listPtr = std::get_if<List>(&st.top())) {
                listPtr->push_back(val);
            }
            if (auto *mapPtr = std::get_if<Map>(&st.top())) {
                if (depth > keys.size() || keys.empty()) {
                    keys.push(item);
                    if (item == "info") start = pos + 1;
                } else {
                    if (keys.top() == "info")
                        info_hash = data.substr(start, pos - start + 1);
                    (*mapPtr)[keys.top()] = val;
                    keys.pop();
                }
            }
            pos++;
        }
        return {"", ""};
    }
}