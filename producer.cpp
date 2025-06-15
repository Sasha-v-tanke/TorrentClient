#include "producer.h"


Producer::Producer(PieceStorage &pieceStorage, const std::vector<Peer> &peers, const Torrent &torrent,
                   std::string selfPeerId, size_t peerIndex) :
        tf_(torrent),
        socket_(config.connectTimeout_, config.readTimeout_, config.sendTimeout_),
        pieceStorage_(pieceStorage),
        peerIndex_(peerIndex),
        peers_(peers),
        selfPeerId_(std::move(selfPeerId)) {
    Logger(ProducerStruct) << "Producer created\n";
}

void Producer::Run() {
    Logger(ProducerStruct) << "Producer run\n";
    while ((!pieceStorage_.AllDownloaded() && !pieceStorage_.QueueIsEmpty()) ||
           (pieceInProgress_ && !pieceInProgress_->AllBlocksRetrieved())) {
        Logger(ProducerStruct) << "Producer make new try\n";
        try {
            if (EstablishConnection()) {
                MainLoop();
            }
        } catch (std::exception &e) {
            Logger(ProducerStruct) << "Producer failed: " << e.what() << std::endl;
        }
        peerIndex_ = (peerIndex_ + 1) % peers_.size();
    }
    Logger(ProducerStruct) << "Producer finish\n";
}

bool Producer::EstablishConnection() {
    terminate_ = false;
    try {
        PerformHandshake();
        ReceiveBitfield();
        SendInterested();
    }
    catch (std::exception &e) {
        Logger(ProducerStruct) << "Producer failed to establish\n";
        Logger(ProducerStruct, std::cerr) << e.what() << std::endl;
        return false;
    }
    Logger(ProducerStruct) << "Connection established\n";
    return true;
}

void Producer::PerformHandshake() {
    socket_.CreateConnection(peers_[peerIndex_].ip, peers_[peerIndex_].port);
    Logger(ProducerStruct) << "Connect to peer " << peers_[peerIndex_].ip << std::endl;

    std::string handshake;
    handshake.reserve(68);
    handshake += static_cast<char>(19);
    handshake += "BitTorrent protocol";
    handshake += std::string(8, '\0');
    handshake += tf_.infoHash;
    handshake += selfPeerId_;

    socket_.SendData(handshake);

    auto response = socket_.ReceiveData(68);

    if (static_cast<unsigned char>(response[0]) != 19 ||
        response.substr(1, 19) != "BitTorrent protocol") {
        throw std::runtime_error("Invalid protocol");
    }

    std::string receivedInfoHash = response.substr(28, 20);
    if (receivedInfoHash != tf_.infoHash) {
        throw std::runtime_error("Wrong hash");
    }

    peerId_ = response.substr(48, 20);
    Logger(ProducerStruct) << "Make handshake\n";
}

void Producer::SendInterested() {
    Message interested = Message::Init(MessageId::Interested, "");
    socket_.SendData(interested.ToString());
    Logger(ProducerStruct) << "Send interested\n";
}

void Producer::ReceiveBitfield() {
    auto start = std::chrono::steady_clock::now();
    while (true) {

        auto now = std::chrono::steady_clock::now();
        if ((now - start) > 5s) throw std::runtime_error("Failed to receive bitField: timeout");;
        Message msg;
        try {
            auto messageStr = socket_.ReceiveData();
            msg = Message::Parse(messageStr);
        } catch (const std::exception &e) {
            std::string errorMsg = e.what();
            throw std::runtime_error("Failed to receive bitField: " + errorMsg);
        }
        switch (msg.id) {
            case MessageId::BitField:
                Logger(ProducerStruct) << "Receive bitField\n";
                piecesAvailability_.AddBitfield(msg.payload);
                return;
            case MessageId::Unchoke:
                Logger(ProducerStruct) << "Unchoke\n";
                choked_ = false;
                break;
            case MessageId::Choke:
                Logger(ProducerStruct) << "Choke\n";
                choked_ = true;
                break;
            case MessageId::Have:
                Logger(ProducerStruct) << "Have\n";
                piecesAvailability_.SetPieceAvailability(
                        ntohl(*reinterpret_cast<const uint32_t *>(msg.payload.data())));
                break;
            default:
                Logger(ProducerStruct) << "Unknown\n";
                break;
        }
    }
}

void Producer::MainLoop() {
    Logger(ProducerStruct) << "Producer start main loop\n";
    while (!terminate_) {
        auto message = socket_.ReceiveData();
        auto msg = Message::Parse(message);

        switch (msg.id) {
            case MessageId::Have: {
                uint32_t piece_index = ntohl(*reinterpret_cast<const uint32_t *>(msg.payload.data()));
                piecesAvailability_.SetPieceAvailability(piece_index);
                Logger(ProducerStruct) << "Got Have\n";
                break;
            }
            case MessageId::Piece:
                Logger(ProducerStruct) << "Got Piece\n";
                if (pendingBlock_) {
                    uint32_t index = ntohl(*reinterpret_cast<const uint32_t *>(msg.payload.data()));
                    uint32_t offset = ntohl(*reinterpret_cast<const uint32_t *>(msg.payload.data() + 4));
                    std::string data = msg.payload.substr(8);
                    pieceInProgress_->SaveBlock(offset, data);
                    if (pieceInProgress_->AllBlocksRetrieved()) {
                        pieceStorage_.PieceProcessed(pieceInProgress_);
                        Logger(ProducerStruct) << "Save_piece " << pieceInProgress_->GetIndex() << std::endl;
                    } else {
                        Logger(ProducerStruct) << "Update piece " << pieceInProgress_->GetIndex() << std::endl;
                    }
                    pendingBlock_ = false;
                }

                break;

            case MessageId::Choke:
                choked_ = true;
                Logger(ProducerStruct) << "Got Choke\n";
                break;

            case MessageId::Unchoke:
                choked_ = false;
                Logger(ProducerStruct) << "Got Unchoke\n";
                break;
            default:
                break;
        }

        if (!choked_ && !pendingBlock_) {
            if (pieceStorage_.AllDownloaded() && pieceInProgress_->AllBlocksRetrieved()) {
                return;
            }
            if (pieceStorage_.QueueIsEmpty() && pieceInProgress_->AllBlocksRetrieved()) {
                return;
            }
            try {
                RequestPiece();
            } catch (...) {

            }
        }
    }
}

void Producer::RequestPiece() {
    if (!pieceInProgress_ || pieceInProgress_->AllBlocksRetrieved()) {
        pieceInProgress_ = pieceStorage_.GetNextPiece();

        Logger(ProducerStruct) << "Take piece " << pieceInProgress_->GetIndex() << std::endl;

        if (!piecesAvailability_.IsPieceAvailable(pieceInProgress_->GetIndex())) {
            terminate_ = true;
            return;
        }
    }
    Logger(ProducerStruct) << "Request new block\n";
    Block *block = pieceInProgress_->FirstMissingBlock();
    if (!block) return;

    std::string payload;
    payload.reserve(12);

    uint32_t index = htonl(pieceInProgress_->GetIndex());
    payload.append(reinterpret_cast<const char *>(&index), 4);

    uint32_t offset = htonl(block->offset);
    payload.append(reinterpret_cast<const char *>(&offset), 4);

    uint32_t length = htonl(block->length);
    payload.append(reinterpret_cast<const char *>(&length), 4);

    Message request = Message::Init(MessageId::Request, payload);
    socket_.SendData(request.ToString());
    pendingBlock_ = true;
    block->status = Block::Pending;
}
