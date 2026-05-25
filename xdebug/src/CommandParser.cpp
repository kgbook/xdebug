/**
 *  Copyright (C) 2026  kgbook
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 */

#include "CommandParser.h"

#include <cctype>

namespace xdebug {

std::string trimLineTerminators(std::string line) {
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
        line.pop_back();
    }
    return line;
}

ParseResult parseCommandLine(const std::string& line) {
    ParseResult result;
    std::string current;
    bool inQuotes = false;
    bool escaping = false;

    for (char ch : line) {
        if (escaping) {
            current.push_back(ch);
            escaping = false;
            continue;
        }

        if (ch == '\\') {
            escaping = true;
            continue;
        }

        if (ch == '"') {
            inQuotes = !inQuotes;
            continue;
        }

        if (!inQuotes && std::isspace(static_cast<unsigned char>(ch))) {
            if (!current.empty()) {
                result.tokens.push_back(current);
                current.clear();
            }
            continue;
        }

        current.push_back(ch);
    }

    if (escaping) {
        result.ok = false;
        result.error = "parse error: dangling escape";
        return result;
    }

    if (inQuotes) {
        result.ok = false;
        result.error = "parse error: unterminated quote";
        return result;
    }

    if (!current.empty()) {
        result.tokens.push_back(current);
    }

    return result;
}

} // namespace xdebug
