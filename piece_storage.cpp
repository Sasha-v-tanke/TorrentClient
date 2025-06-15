#include "piece_storage.h"

PieceStorage::PieceStorage(const Torrent &tf) : torrent_(tf), pieceLength_(tf.pieceLength),
                                                fileManager_(config.openedFileCount),
                                                totalCount_(tf.pieceHashes.size()) {
    for (auto &torrentFile: tf.files) {
        auto writer = fileManager_.Get(torrentFile.path);
        writer->CreateFile(torrentFile.length);
    }

    for (size_t i = 0; i < totalCount_; ++i) {
        size_t length = (i == totalCount_ - 1)
                        ? tf.length - (i * pieceLength_)
                        : pieceLength_;

        pieces_.push(std::make_shared<Piece>(i, length, tf.pieceHashes[i]));
    }
}

PiecePtr PieceStorage::GetNextPiece() {
    std::unique_lock lock(mutex_);
    if (pieces_.empty()) return nullptr;
    PiecePtr piecePtr = pieces_.front();
    pieces_.pop();
    Logger(PieceStorageStruct) << "Pieces left: " << pieces_.size() << std::endl;
    return piecePtr;
}

bool PieceStorage::AllDownloaded() const {
    std::shared_lock lock(mutex_);
    return savedIndexes_.size() == totalCount_;
}

bool PieceStorage::QueueIsEmpty() const {
    std::shared_lock lock(mutex_);
    return pieces_.empty();
}

void PieceStorage::PieceProcessed(const PiecePtr &piece) {
    std::unique_lock lock(mutex_);
    savedIndexes_.insert(piece->GetIndex());
    SavePieceToDisk(piece);
}

void PieceStorage::SavePieceToDisk(const PiecePtr &piece) {
//    std::shared_lock lock(mutex_);
    Logger(PieceStorageStruct) << "Save piece " << piece->GetIndex() << std::endl;
    size_t pieceStart = pieceLength_ * piece->GetIndex();
    size_t pieceEnd = pieceStart + pieceLength_;
    size_t fileStart = 0;

    for (const auto &torrentFile: torrent_.files) {
        size_t fileEnd = fileStart + torrentFile.length;

        if (pieceStart < fileEnd && pieceEnd > fileStart) {
            size_t offsetInFile = std::max(pieceStart, fileStart) - fileStart;
            size_t dataLength = std::min(pieceEnd, fileEnd) - std::max(pieceStart, fileStart);

            auto writer = fileManager_.Get(torrentFile.path);

            const auto &pieceDataContainer = piece->GetData();
            const char *pieceData = pieceDataContainer.data();
            size_t offsetInPiece = std::max(pieceStart, fileStart) - pieceStart;
            const char *dataStart = pieceData + offsetInPiece;

            writer->Write(offsetInFile, dataStart, dataLength);
            Logger(PieceStorageStruct) << "Save piece to file: " << torrentFile.path << std::endl;
        }

        fileStart = fileEnd;
    }
}

void PieceStorage::ResetUnsavedPieces() {
    std::unique_lock lock(mutex_);
    for (size_t i = 0; i < totalCount_; ++i) {
        size_t length = (i == totalCount_ - 1)
                        ? torrent_.length - (i * pieceLength_)
                        : pieceLength_;
        if (!savedIndexes_.contains(i))
            pieces_.push(std::make_shared<Piece>(i, length, torrent_.pieceHashes[i]));
    }
}
