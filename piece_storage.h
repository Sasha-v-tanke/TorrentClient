#pragma once

#include "torrent_file.h"
#include "piece.h"
#include "file_manager.h"
#include "logger.h"
#include "config.h"

#include <unordered_set>
#include <mutex>
#include <shared_mutex>

class PieceStorage {
public:
    explicit PieceStorage(const Torrent &tf);

    PiecePtr GetNextPiece();

    bool AllDownloaded() const;

    void PieceProcessed(const PiecePtr &piece);

    bool QueueIsEmpty() const;

    void ResetUnsavedPieces();

private:
    Torrent torrent_;
    FileManager fileManager_;
    std::size_t pieceLength_;
    std::atomic<size_t> totalCount_;
    std::queue<PiecePtr> pieces_;
    std::unordered_set<size_t> savedIndexes_;

    mutable std::shared_mutex mutex_;

    void SavePieceToDisk(const PiecePtr &piece);
};