#pragma once

#include "peer.h"

#include <vector>
#include <algorithm>
#include <mutex>
#include <atomic>

class RatedPeerList {
public:
    explicit RatedPeerList(size_t updateInterval = 10)
            : updateInterval_(updateInterval), actionCounter_(0) {}

    void AddPeer(const Peer &peer) {
        std::lock_guard<std::mutex> lock(mutex_);
        peers_.push_back({peer, 0});
    }

    void UpdatePeerRating(const Peer &peer, bool success) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = FindPeer(peer);
        if (it != peers_.end()) {
            it->rating += (success ? 1 : -1);
            actionCounter_++;

            if (actionCounter_ >= updateInterval_) {
                SortPeers();
                actionCounter_ = 0;
            }
        }
    }

    Peer GetTopPeer() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (peers_.empty()) throw std::runtime_error("empty peersStorage");
        auto peer = peers_[0].peer;
        peers_[0].rating -= 5;
        actionCounter_++;
        return peer;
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