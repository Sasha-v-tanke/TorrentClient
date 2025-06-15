#include "byte_tools.h"
#include "piece.h"
#include <iostream>
#include <algorithm>
#include "peer.h"

namespace {
    constexpr size_t BLOCK_SIZE = 1 << 14;
}

Piece::Piece(size_t index, size_t length, std::string hash)
        : index_(index), length_(length), hash_(std::move(hash)) {

    size_t numBlocks = (length_ + BLOCK_SIZE - 1) / BLOCK_SIZE;
    blocks_.reserve(numBlocks);

    for (size_t i = 0; i < numBlocks; ++i) {
        size_t offset = i * BLOCK_SIZE;
        size_t blockLength = std::min(BLOCK_SIZE, length_ - offset);
        blocks_.emplace_back(index_, offset, blockLength, Block::Missing, "");
    }
}

Block *Piece::FirstMissingBlock() {
    for (size_t i = 0; i < blocks_.size(); ++i) {
        if (blocks_[i].status == Block::Status::Missing) {
            return &blocks_[i];
        }
    }
    return nullptr;
}

size_t Piece::GetIndex() const {
    return index_;
}

void Piece::SaveBlock(size_t blockOffset, std::string data) {
    blocks_[blockOffset / BLOCK_SIZE].data = std::move(data);
    blocks_[blockOffset / BLOCK_SIZE].status = Block::Status::Retrieved;
}

bool Piece::AllBlocksRetrieved() const {
    for (auto &block: blocks_) {
        if (block.status != Block::Status::Retrieved) {
            return false;
        }
    }
    return true;
}

bool Piece::HashMatches() const {
    if (!AllBlocksRetrieved()) return false;
    return GetDataHash() == hash_;
}

std::string Piece::GetData() const {
    std::string result;
    result.reserve(length_);

    for (const auto &block: blocks_) {
        result += block.data;
    }

    return result;
}

std::string Piece::GetDataHash() const {
    return CalculateSHA1(GetData());
}

const std::string &Piece::GetHash() const {
    return hash_;
}

void Piece::Reset() {
    for (auto &block: blocks_) {
        block.status = Block::Missing;
        block.data.clear();
    }
}
