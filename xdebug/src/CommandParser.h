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

#pragma once

#include <string>
#include <vector>

namespace xdebug {

struct ParseResult {
    bool ok = true;
    std::vector<std::string> tokens;
    std::string error;
};

ParseResult parseCommandLine(const std::string& line);
std::string trimLineTerminators(std::string line);

} // namespace xdebug
