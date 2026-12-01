#include "GameRecordIO.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include "SolitaireGame.h"

namespace {
    const char* kHeader = "SOLITAIRE-RECORD 1";

    const char* typeName(BoardType t) {
        switch (t) {
        case BoardType::Hexagon: return "Hexagon";
        case BoardType::Diamond: return "Diamond";
        default:                 return "English";
        }
    }

    [[noreturn]] void fail(int lineNo, const std::string& why) {
        throw std::runtime_error("Bad record file (line " + std::to_string(lineNo) + "): " + why);
    }

    // Reads the next non-blank line, dropping a trailing '\r' (files written on Windows).
    bool nextLine(std::istream& in, std::string& line, int& lineNo) {
        while (std::getline(in, line)) {
            ++lineNo;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) return true;
        }
        return false;
    }

    // Splits "KEY rest of line" at the first space.
    void splitKey(const std::string& line, std::string& key, std::string& rest) {
        std::size_t sp = line.find(' ');
        key = line.substr(0, sp);
        rest = sp == std::string::npos ? std::string() : line.substr(sp + 1);
    }
}

namespace GameRecordIO {

    void write(const GameRecord& record, std::ostream& out) {
        out << kHeader << '\n'
            << "TYPE " << typeName(record.type) << '\n'
            << "SIZE " << record.size << '\n'
            << "MODE " << (record.mode == GameMode::Automated ? "Automated" : "Manual") << '\n';
        for (const GameEvent& e : record.events) {
            if (e.kind == GameEvent::Kind::Jump)
                out << "MOVE " << e.move.fr << ' ' << e.move.fc << ' ' << e.move.tr << ' ' << e.move.tc << '\n';
            else
                out << "RANDOMIZE " << e.layout << '\n';
        }
        out << "END\n";
    }

    GameRecord read(std::istream& in) {
        GameRecord rec;
        std::string line, key, rest;
        int lineNo = 0;

        if (!nextLine(in, line, lineNo) || line != kHeader) fail(lineNo, "this is not a Solitaire record file");

        if (!nextLine(in, line, lineNo)) fail(lineNo, "missing TYPE line");
        splitKey(line, key, rest);
        if (key != "TYPE") fail(lineNo, "expected TYPE");
        if (rest == "English") rec.type = BoardType::English;
        else if (rest == "Hexagon") rec.type = BoardType::Hexagon;
        else if (rest == "Diamond") rec.type = BoardType::Diamond;
        else fail(lineNo, "unknown board type '" + rest + "'");

        if (!nextLine(in, line, lineNo)) fail(lineNo, "missing SIZE line");
        splitKey(line, key, rest);
        if (key != "SIZE") fail(lineNo, "expected SIZE");
        try { rec.size = SolitaireGame::parseSize(rest); }
        catch (const std::invalid_argument&) { fail(lineNo, "invalid board size '" + rest + "'"); }

        if (!nextLine(in, line, lineNo)) fail(lineNo, "missing MODE line");
        splitKey(line, key, rest);
        if (key != "MODE") fail(lineNo, "expected MODE");
        if (rest == "Manual") rec.mode = GameMode::Manual;
        else if (rest == "Automated") rec.mode = GameMode::Automated;
        else fail(lineNo, "unknown game mode '" + rest + "'");

        bool sawEnd = false;
        while (nextLine(in, line, lineNo)) {
            if (line == "END") { sawEnd = true; break; }
            splitKey(line, key, rest);
            if (key == "MOVE") {
                std::istringstream nums(rest);
                Move m; std::string extra;
                if (!(nums >> m.fr >> m.fc >> m.tr >> m.tc) || (nums >> extra)) fail(lineNo, "MOVE needs four numbers");
                int n = rec.size;
                if (m.fr < 0 || m.fr >= n || m.fc < 0 || m.fc >= n || m.tr < 0 || m.tr >= n || m.tc < 0 || m.tc >= n)
                    fail(lineNo, "MOVE is outside the board");
                rec.events.push_back(GameEvent::jump(m));
            }
            else if (key == "RANDOMIZE") {
                if (rest.empty()) fail(lineNo, "RANDOMIZE needs a layout");
                rec.events.push_back(GameEvent::randomize(rest));
            }
            else fail(lineNo, "unknown line '" + line + "'");
        }
        if (!sawEnd) fail(lineNo, "missing END line (file looks cut off)");
        return rec;
    }

    void saveToFile(const GameRecord& record, const std::string& path) {
        std::ofstream out(path);
        if (!out) throw std::runtime_error("Could not open '" + path + "' for writing.");
        write(record, out);
        out.flush();
        if (!out) throw std::runtime_error("Could not write to '" + path + "'.");
    }

    GameRecord loadFromFile(const std::string& path) {
        std::ifstream in(path);
        if (!in) throw std::runtime_error("Could not open '" + path + "'.");
        return read(in);
    }

}  // namespace GameRecordIO