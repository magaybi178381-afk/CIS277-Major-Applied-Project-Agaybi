#include "Cli.h"
#include <charconv>
#include <fstream>
#include <ostream>
#include <sstream>
#include <vector>

namespace {

std::string_view trim(std::string_view s) {
    const char* ws = " \t\r\n";
    const auto first = s.find_first_not_of(ws);
    if (first == std::string_view::npos) return {};
    return s.substr(first, s.find_last_not_of(ws) - first + 1);
}

void printRoom(std::ostream& out, const Room& r) {
    out << r.id << " | " << r.location << " | " << r.openRequests << '\n';
}

void loadFile(DispatchQueue& queue, const std::string& path, std::ostream& out) {
    std::ifstream file(path);
    if (!file) {
        out << "ERROR: cannot open " << path << '\n';
        return;
    }
    std::vector<Room> rooms;
    std::string line;
    for (int number = 1; std::getline(file, line); ++number) {
        const auto text = trim(line);
        if (text.empty() || text.front() == '#') continue;
        Room room;
        std::string error;
        if (!parseRoom(text, room, error)) {
            out << "ERROR: line " << number << ": " << error << "; nothing loaded\n";
            return;
        }
        rooms.push_back(std::move(room));
    }
    const std::size_t count = rooms.size();
    if (!queue.assign(std::move(rooms))) {
        out << "ERROR: duplicate room ID in file; nothing loaded\n";
        return;
    }
    out << "Loaded " << count << " rooms\n";
}

void printHelp(std::ostream& out) {
    out << "Commands:\n"
           "  load <file>          replace the queue with rooms from a CSV file\n"
           "  add <id>,<location>,<requests>\n"
           "  update <id> <requests>\n"
           "  remove <id>\n"
           "  take [n]             dispatch the n busiest rooms (default 1)\n"
           "  peek                 show the busiest room without removing it\n"
           "  size\n"
           "  quit\n";
}

}  // namespace

bool parseUnsigned(std::string_view text, unsigned& out) {
    text = trim(text);
    if (text.empty()) return false;
    const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), out);
    return ec == std::errc{} && end == text.data() + text.size();
}

bool parseRoom(std::string_view line, Room& room, std::string& error) {
    const auto first = line.find(',');
    const auto last = line.rfind(',');
    if (first == std::string_view::npos || first == last) {
        error = "expected id,location,requests";
        return false;
    }
    if (!parseUnsigned(line.substr(0, first), room.id)) {
        error = "room ID must be a whole number";
        return false;
    }
    if (!parseUnsigned(line.substr(last + 1), room.openRequests)) {
        error = "request count must be a whole number";
        return false;
    }
    room.location = std::string(trim(line.substr(first + 1, last - first - 1)));
    return true;
}
