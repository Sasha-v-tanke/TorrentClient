#include "run.h"

const std::string PeerId = "TESTAPPDONTWORRY" + RandomString(4);

int RunDownload(const std::string &output_directory, const std::string &torrent_file, size_t thread_count) {

    std::string path =
            fs::path(output_directory).parent_path() / "output" /
            ("output_" + fs::path(torrent_file).filename().string() + ".txt");
    freopen(path.data(), "w", stdout);

    auto err = PrepareDirectory(output_directory);
    if (err) {
        Logger(RunStruct, std::cerr) << "Ошибка: " << err.message()
                                     << " (код: " << err.value() << ")\n";
        return 1;
    }
    Logger(RunStruct) << "Directory created\n";

    Torrent torrent = LoadTorrent(torrent_file, output_directory);
    Logger(RunStruct) << "Torrent loaded\n";
    Logger(RunStruct) << "Pieces: " << torrent.pieceHashes.size() << std::endl;

    PieceStorage pieceStorage(torrent);
    Logger(RunStruct) << "PieceStorage created" << std::endl;

    std::vector<Peer> peers;
    int attempt = 0;
    do {
        peers = LoadAllPeers(torrent, PeerId);
        attempt++;
    } while (peers.empty() && attempt <= 3);

    if (peers.empty()) return 1;

    Logger(RunStruct) << "Peers found: " << peers.size() << std::endl;
    auto peersStorage = std::make_shared<RatedPeerList>();
    for (auto &peer: peers)
        peersStorage->AddPeer(peer);

    std::vector<std::thread> threads;
    std::vector<std::unique_ptr<Producer>> producers;

    while (!pieceStorage.AllDownloaded()) {
        producers.reserve(thread_count);
        threads.reserve(thread_count);

        for (size_t index = 0; index < thread_count; ++index) {
            producers.emplace_back(
                    std::make_unique<Producer>(pieceStorage, peersStorage, torrent, PeerId)
            );
        }

        for (size_t index = 0; index < thread_count; ++index) {
            threads.emplace_back([&producer = producers[index]] {
                producer->Run();
            });
        }

        Logger(RunStruct) << "Thread started: " << thread_count << std::endl;

        while (!pieceStorage.AllDownloaded()) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        for (auto &thread: threads) {
            thread.join();
        }
        if (!pieceStorage.AllDownloaded()) {
            threads.clear();
            producers.clear();
            pieceStorage.ResetUnsavedPieces();
        }
    }

    Logger(RunStruct) << "Job done!\n";
    freopen("/dev/tty", "w", stdout);
    return 0;
}

std::error_code PrepareDirectory(const fs::path &path, bool create_if_not_exist) {
    std::error_code ec;

    // 1. Проверка существования папки
    bool exists = fs::exists(path, ec);
    if (ec) return ec;

    if (exists) {
        // 2. Проверка что это действительно папка
        if (!fs::is_directory(path, ec)) {
            if (!ec) ec = std::make_error_code(std::errc::not_a_directory);
            return ec;
        }

        // 3. Проверка что папка пуста
//        if (!fs::is_empty(path, ec)) {
//            if (!ec) ec = std::make_error_code(std::errc::directory_not_empty);
//            return ec;
//        }

        // 4. Проверка прав на запись
        fs::path test_file = path / "test_write.tmp";
        std::ofstream ofs(test_file);
        if (!ofs) {
            ec = std::make_error_code(std::errc::permission_denied);
            return ec;
        }
        ofs.close();
        fs::remove(test_file, ec);
    } else {
        // 5. Попытка создать папку если нужно
        if (create_if_not_exist) {
            if (!fs::create_directories(path, ec)) {
                if (!ec) ec = std::make_error_code(std::errc::io_error);
                return ec;
            }
        } else {
            ec = std::make_error_code(std::errc::no_such_file_or_directory);
            return ec;
        }
    }

    return ec;
}

std::string RandomString(size_t length) {
    std::random_device random;
    std::mt19937 gen(random());
    std::uniform_int_distribution<> dis('A', 'Z');
    std::string result;
    result.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        result.push_back(static_cast<char>(dis(gen)));
    }
    return result;
}