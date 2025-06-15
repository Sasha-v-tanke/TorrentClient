#pragma once

#include "peer.h"

#include <vector>
#include <algorithm>
#include <mutex>
#include <atomic>

class RatedPeerList {
public:
    RatedPeerList(size_t updateInterval = 10)
            : updateInterval_(updateInterval), actionCounter_(0) {}

    // Добавление пира в список (изначальный рейтинг = 0)
    void AddPeer(const Peer &peer) {
        std::lock_guard<std::mutex> lock(mutex_);
        peers_.push_back({peer, 0});
    }

    // Обновление рейтинга пира (+success, -fail)
    void UpdatePeerRating(const Peer &peer, bool success) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = FindPeer(peer);
        if (it != peers_.end()) {
            it->rating += (success ? 1 : -1);
            actionCounter_++;

            // Обновляем список, если достигли лимита действий
            if (actionCounter_ >= updateInterval_) {
                SortPeers();
                actionCounter_ = 0;
            }
        }
    }

    // Получить топ-N пиров
    std::vector<Peer> GetTopPeers(size_t n) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Peer> result;
        for (size_t i = 0; i < std::min(n, peers_.size()); ++i) {
            result.push_back(peers_[i].peer);
        }
        return result;
    }

private:
    struct RatedPeer {
        Peer peer;
        int rating;
    };

    std::vector<RatedPeer> peers_;
    std::mutex mutex_;
    size_t updateInterval_;
    std::atomic<size_t> actionCounter_;

    std::vector<RatedPeer>::iterator FindPeer(const Peer &peer) {
        return std::find_if(peers_.begin(), peers_.end(),
                            [&peer](const RatedPeer &rp) { return rp.peer == peer; });
    }

    void SortPeers() {
        std::sort(peers_.begin(), peers_.end(),
                  [](const RatedPeer &a, const RatedPeer &b) {
                      return a.rating > b.rating;
                  });
    }
};