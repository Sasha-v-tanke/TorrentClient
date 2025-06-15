#pragma once

#include <chrono>
#include <vector>

using namespace std::chrono_literals;

enum StructName {
    ProducerStruct = 0,
    PieceStorageStruct,
    PieceStruct,
    TcpConnectStruct,
    TorrentFileStruct,
    TrackerStruct,
    FileManagerStruct,
    BencodeStruct,
    ByteToolsStruct,
    MessageStruct,
    RunStruct,
    Main,
    WriterStruct,
};

constexpr std::string_view toString(StructName name) {
    switch (name) {
        case StructName::ProducerStruct:
            return "  Producer  ";
        case StructName::PieceStorageStruct:
            return "PieceStorage";
        case StructName::PieceStruct:
            return "    Piece   ";
        case StructName::TcpConnectStruct:
            return " TcpConnect ";
        case StructName::TorrentFileStruct:
            return "TorrentFile ";
        case StructName::TrackerStruct:
            return "  Tracker   ";
        case StructName::FileManagerStruct:
            return "FileManager ";
        case StructName::BencodeStruct:
            return "  Bencode   ";
        case StructName::ByteToolsStruct:
            return " ByteTools  ";
        case StructName::MessageStruct:
            return "  Message   ";
        case StructName::RunStruct:
            return "    Run     ";
        case StructName::Main:
            return "    Main    ";
        default:
            return "  Unknown   ";
    }
}

struct Config {
private:


    const std::vector<StructName> enabledStructures = {
            RunStruct,
            ProducerStruct,
//            TcpConnectStruct,
//            PieceStorageStruct,
            Main,
//            WriterStruct,
    };

public:
    const std::chrono::milliseconds seedConnectTimeout_ = 2000ms;
    const std::chrono::milliseconds connectTimeout_ = 2s;
    const std::chrono::milliseconds readTimeout_ = 2000ms;
    const std::chrono::milliseconds sendTimeout_ = 2000ms;

    const size_t threadCount = 50;

    const size_t openedFileCount = 50;

    bool IsStructureEnable(const StructName &name) const {
        return std::find(enabledStructures.begin(), enabledStructures.end(), name) != enabledStructures.end();
    }

};

static const Config config;