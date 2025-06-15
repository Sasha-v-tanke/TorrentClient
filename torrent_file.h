#pragma once

#include "bencode.h"
#include "byte_tools.h"

#include <string>
#include <vector>
#include <openssl/sha.h>
#include <fstream>
#include <variant>
#include <sstream>
#include <filesystem>

namespace fs = std::filesystem;

struct TorrentFile {
    std::string path;
    size_t length;
};

struct Torrent {
    std::vector<std::string> announceList;
    std::string comment;
    std::vector<std::string> pieceHashes;
    size_t pieceLength;
    std::string name;
    std::string infoHash;
    std::vector<TorrentFile> files;
    size_t length;
};

Torrent LoadTorrent(const std::string &filename, const std::string &output_directory);


