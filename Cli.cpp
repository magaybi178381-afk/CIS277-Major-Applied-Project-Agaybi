#include "Cli.h"
#include <charconv>
#include <fstream>
#include <ostream>
#include <sstream>
#include <vector>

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
