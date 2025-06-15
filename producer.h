#pragma once

#include "tcp_connect.h"
#include "peer.h"
#include "torrent_file.h"
#include "piece_storage.h"
#include <atomic>
#include <mutex>
#include "message.h"
#include "logger.h"

using namespace std::chrono_literals;

/*
 * Структура, хранящая информацию о доступности частей скачиваемого файла у данного пира
 */
class PeerPiecesAvailability {
public:
    PeerPiecesAvailability() = default;

    /*
     * bitfield -- массив байтов, в котором i-й бит означает наличие или отсутствие i-й части файла у пира
     * https://wiki.theory.org/BitTorrentSpecification#bitfield:_.3Clen.3D0001.2BX.3E.3Cid.3D5.3E.3Cbitfield.3E
     */
    explicit PeerPiecesAvailability(std::string bitfield) {
        bitfield_ = std::move(bitfield);
    }

    void AddBitfield(std::string bitfield) {
        if (bitfield_.empty()) {
            std::swap(bitfield, bitfield_);
            return;
        }

        for (size_t i = 0; i < bitfield.size(); ++i) {
            bitfield_[i] |= bitfield[i];
        }
    }

    /*
     * Если ли часть под номером `pieceIndex` у пира?
     */
    bool IsPieceAvailable(size_t pieceIndex) const {
        if (pieceIndex / 8 >= bitfield_.size()) return false;
        return static_cast<unsigned char>(bitfield_[pieceIndex / 8]) & (1 << (7 - (pieceIndex % 8)));
    }

    /*
     * Пометить часть под номером `pieceIndex` как доступную
     */
    void SetPieceAvailability(size_t pieceIndex) {
        if (pieceIndex / 8 >= bitfield_.size()) return;
        bitfield_[pieceIndex / 8] |= static_cast<unsigned char>(1 << (7 - pieceIndex % 8));
    }

    /*
     * Сколько бит хранится в bitfield'е
     */
    size_t Size() const {
        return bitfield_.size() * 8;
    }

private:
    std::string bitfield_;
};


class Producer {
public:
    Producer(PieceStorage &pieceStorage, const std::vector<Peer> &peers, const Torrent &torrent,
             std::string selfPeerId, size_t peerIndex);

    void Run();

    bool EstablishConnection();

private:
    const Torrent &tf_;
    TcpConnect socket_;
    PieceStorage &pieceStorage_;
    size_t peerIndex_ = 0;
    std::vector<Peer> peers_;
    std::string selfPeerId_;
    std::string peerId_;
    PeerPiecesAvailability piecesAvailability_;
    bool choked_ = false;
    bool pendingBlock_ = false;
    bool terminate_ = false;
    PiecePtr pieceInProgress_;

    void PerformHandshake();

    void ReceiveBitfield();

    void SendInterested();

    void RequestPiece();

    void MainLoop();
};
