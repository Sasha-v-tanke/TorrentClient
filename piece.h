#pragma once

#include <string>
#include <vector>
#include <optional>
#include <memory>


struct Block {

    enum Status {
        Missing = 0,
        Pending,
        Retrieved,
    };

    uint32_t piece;
    uint32_t offset;
    uint32_t length;
    Status status;
    std::string data;
};


class Piece {
public:

    Piece(size_t index, size_t length, std::string hash);

    bool HashMatches() const;

    Block *FirstMissingBlock();

    size_t GetIndex() const;

    void SaveBlock(size_t blockOffset, std::string data);

    bool AllBlocksRetrieved() const;

    std::string GetData() const;

    std::string GetDataHash() const;

    const std::string &GetHash() const;

    void Reset();

private:
    const size_t index_, length_;
    const std::string hash_;
    std::vector<Block> blocks_;
};

using PiecePtr = std::shared_ptr<Piece>;
