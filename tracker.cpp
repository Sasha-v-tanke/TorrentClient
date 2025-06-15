#include "tracker.h"

std::vector<Peer> LoadAllPeers(const Torrent &torrent, const std::string &peerId) {
    std::vector<Peer> peers;
    std::mutex mutex;
    std::vector<std::future<void>> futures;
    int port = 12345;

    for (const auto &announce: torrent.announceList) {
        futures.push_back(std::async(std::launch::async, [&, announce, port] {
            auto newPeers = LoadPeers(announce,
                                      torrent.infoHash,
                                      std::to_string(port),
                                      std::to_string(torrent.length), peerId);

            std::lock_guard lock(mutex);
            for (auto &peer: newPeers)
                peers.push_back(peer);

        }));
        port++;
    }

    for (auto &future: futures) {
        future.get();
    }

    std::set<Peer> uniqueSet(peers.begin(), peers.end());
    return {uniqueSet.begin(), uniqueSet.end()};
}

std::vector<Peer>
LoadPeers(const std::string &url, const std::string &infoHash, const std::string &port,
          const std::string &left, const std::string &peerId) {
    try {
        cpr::Response res = cpr::Get(
                cpr::Url{url},
                cpr::Parameters{
                        {"info_hash",  infoHash},
                        {"peer_id",    peerId},
                        {"port",       port},
                        {"uploaded",   "0"},
                        {"downloaded", "0"},
                        {"left",       left},
                        {"compact",    "1"},
                        {"event",      "started"}
                },
                cpr::Timeout{config.seedConnectTimeout_}
        );

        auto decoded = Bencode::decodeBencode(res.text);

        std::vector<Peer> peers;

        if (decoded.second.empty()) return {};

        auto response = get<Bencode::Map>(decoded.first);
        auto peersBin = get<Bencode::String>(response["peers"]);
        const auto *binary = reinterpret_cast<const uint8_t *>(peersBin.data());
        size_t peersSize = 6;
        size_t numPeers = peersBin.size() / peersSize;

        for (size_t i = 0; i < numPeers; i++) {
            size_t offset = i * peersSize;

            char ipStr[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &binary[offset], ipStr, INET_ADDRSTRLEN);

            auto peerPort = ntohs(*reinterpret_cast<const uint16_t *>(&binary[offset + 4]));

            peers.push_back({ipStr, peerPort});
        }
        Logger(TrackerStruct) << "Loaded " << peers.size() << "peers from " << url << std::endl;
        return peers;

    } catch (std::exception &e) {
        Logger(TrackerStruct, std::cerr) << "Error during loading peers: " << e.what() << std::endl;
        return {};
    }
}

