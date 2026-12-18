#pragma once

#include "DispatchQueue.h"
#include <iosfwd>
#include <string>
#include <string_view>

bool parseUnsigned(std::string_view text, unsigned& out);
bool parseRoom(std::string_view line, Room& room, std::string& error);
bool execute(DispatchQueue& queue, const std::string& line, std::ostream& out);
