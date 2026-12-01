#pragma once
#include <iosfwd>
#include <string>
#include "GameRecord.h"

// Turns a GameRecord into text and back. All read/write problems throw std::runtime_error.
namespace GameRecordIO {
    void write(const GameRecord& record, std::ostream& out);
    GameRecord read(std::istream& in);
    void saveToFile(const GameRecord& record, const std::string& path);
    GameRecord loadFromFile(const std::string& path);
}