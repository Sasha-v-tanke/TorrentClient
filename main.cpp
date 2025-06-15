#include "logger.h"
#include "run.h"
#include "config.h"

#include <iostream>

int main(int argc, char *argv[]) {
    std::string output_directory, torrent_file;
    bool show_help = false;

    // Parse arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            show_help = true;
            break;
        } else if (arg == "-d" || arg == "--output-directory") {
            if (i + 1 >= argc) {
                std::cerr << "Error: Missing argument for " << arg << "\n";
                return 1;
            }
            output_directory = argv[++i];
        } else {
            if (!torrent_file.empty()) {
                std::cerr << "Error: Multiple torrent files specified: '"
                          << torrent_file << "' and '" << arg << "'\n";
                return 1;
            }
            torrent_file = arg;
        }
    }

    freopen("output.txt", "w", stdout);

    if (show_help || output_directory.empty() || torrent_file.empty()) {
        std::cout << "Usage: " << argv[0] << " [OPTIONS] <torrent-file>\n"
                  << "Options:\n"
                  << "  -d, --output-directory DIR  Set output directory\n"
                  << "  -h, --help                  Show this help message\n";
        return show_help ? 0 : 1;
    }

    Logger(Main) << "Start downloading \"" << torrent_file
                 << "\" to \"" << output_directory << "\"\n";

    auto start = std::chrono::steady_clock::now();

    int result = RunDownload(output_directory, torrent_file, config.threadCount);

    if (result != 0) {
        Logger(Main, std::cerr) << "Error " << result << std::endl;
    }

    auto stop = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(stop - start);

    if (result == 0)
        Logger(Main) << "Job done! Time: " << duration.count() / 1000.0 << " seconds\n";


    freopen("/dev/tty", "w", stdout);

    return 0;
}