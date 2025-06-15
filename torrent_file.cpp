#include "torrent_file.h"

Torrent LoadTorrent(const std::string &filename, const std::string &output_directory) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) throw std::runtime_error("Failed to open torrent file \"" + filename + "\"");

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    file.close();

    Torrent torrent;
    try {
        auto [decoded, info_hash] = Bencode::decodeBencode(content);

        auto decoded_map = get<Bencode::Map>(decoded);
        if (decoded_map.contains("announce-list")) {

            const auto &announce_list = get<Bencode::List>(decoded_map["announce-list"]);
            for (auto &entry: announce_list) {
                for (auto &url: get<Bencode::List>(entry)) {
                    std::string url_string = get<Bencode::String>(url);
                    if (url_string.starts_with("http"))
                        torrent.announceList.push_back(url_string);
                }
            }
        }

        std::string url_string = get<Bencode::String>(decoded_map["announce"]);
        if (url_string.starts_with("http"))
            torrent.announceList.push_back(url_string);

        torrent.comment = get<Bencode::String>(decoded_map["comment"]);

        auto &info = get<Bencode::Map>(decoded_map["info"]);
        torrent.name = get<Bencode::String>(info["name"]);
        torrent.pieceLength = get<Bencode::Int>(info["piece length"]);

        auto &pieces = get<Bencode::String>(info["pieces"]);
        for (size_t i = 0; i < pieces.size(); i += 20) {
            torrent.pieceHashes.push_back(pieces.substr(i, 20));
        }
        torrent.infoHash = info_hash;

        if (info.contains("files")) {
            for (auto &entry: get<Bencode::List>(info["files"])) {
                auto &fileInfo = get<Bencode::Map>(entry);
                TorrentFile torrentFile;
                torrentFile.path = (fs::path) output_directory /
                                   torrent.name;
                for (auto &path_piece: get<Bencode::List>(fileInfo["path"])) {
                    torrentFile.path = torrentFile.path / (fs::path) get<Bencode::String>(path_piece);
                }

                torrentFile.length = get<Bencode::Int>(fileInfo["length"]);
                torrent.files.push_back(torrentFile);
                torrent.length += torrentFile.length;
            }
        } else {
            TorrentFile torrentFile((fs::path) output_directory / get<Bencode::String>(info["name"]),
                                    get<Bencode::Int>(info["length"]));
            torrent.files.push_back(torrentFile);
            torrent.length += torrentFile.length;
        }

    } catch (...) {
        throw std::runtime_error("Failed to parse torrent file");
    }

    return torrent;
}