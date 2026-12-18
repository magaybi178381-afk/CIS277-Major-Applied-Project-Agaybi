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

bool execute(DispatchQueue& queue, const std::string& line, std::ostream& out) {
    const auto text = trim(line);
    if (text.empty() || text.front() == '#') return true;
    const auto split = text.find_first_of(" \t");
    const std::string command(text.substr(0, split));
    const std::string_view rest =
        split == std::string_view::npos ? std::string_view{} : trim(text.substr(split));

    if (command == "quit" || command == "exit") return false;
    if (command == "help") {
        printHelp(out);
    } else if (command == "size") {
        out << queue.size() << '\n';
    } else if (command == "peek") {
        if (const Room* top = queue.peek()) printRoom(out, *top);
        else out << "No rooms waiting\n";
    } else if (command == "take") {
        unsigned n = 1;
        if (!rest.empty() && !parseUnsigned(rest, n)) {
            out << "ERROR: take needs a whole number\n";
        } else if (n == 0) {
            out << "ERROR: take count must be at least 1\n";
        } else {
            for (unsigned i = 0; i < n; ++i) {
                const auto room = queue.take();
                if (!room) {
                    out << "No rooms waiting\n";
                    break;
                }
                printRoom(out, *room);
            }
        }
    } else if (command == "add") {
        Room room;
        std::string error;
        if (!parseRoom(rest, room, error)) {
            out << "ERROR: " << error << '\n';
        } else {
            const unsigned id = room.id;
            if (queue.add(std::move(room))) out << "Added " << id << '\n';
            else out << "ERROR: room " << id << " already exists\n";
        }
    } else if (command == "update") {
        std::istringstream args{std::string(rest)};
        std::string idText, countText, extra;
        unsigned id = 0, count = 0;
        args >> idText >> countText;
        if (!parseUnsigned(idText, id) || !parseUnsigned(countText, count) || (args >> extra)) {
            out << "ERROR: usage: update <id> <requests>\n";
        } else if (const auto old = queue.update(id, count)) {
            out << "Updated " << id << ": " << *old << " -> " << count << '\n';
        } else {
            out << "ERROR: room " << id << " not found\n";
        }
    } else if (command == "remove") {
        unsigned id = 0;
        if (!parseUnsigned(rest, id)) out << "ERROR: usage: remove <id>\n";
        else if (queue.remove(id)) out << "Removed " << id << '\n';
        else out << "ERROR: room " << id << " not found\n";
    } else if (command == "load") {
        if (rest.empty()) out << "ERROR: usage: load <file>\n";
        else loadFile(queue, std::string(rest), out);
    } else {
        out << "ERROR: unknown command '" << command << "' (type help)\n";
    }
    return true;
}
