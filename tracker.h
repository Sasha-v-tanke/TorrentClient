#pragma once

#include "torrent_file.h"
#include "peer.h"
#include "config.h"
#include "logger.h"

#include <string>
#include <cpr/cpr.h>
#include <arpa/inet.h>
#include <mutex>
#include <future>
#include <random>
#include <set>

std::vector<Peer> LoadAllPeers(const Torrent &torrent, const std::string &peerId);

std::vector<Peer>
LoadPeers(const std::string &url, const std::string &infoHash, const std::string &port,
          const std::string &left, const std::string &peerId);
