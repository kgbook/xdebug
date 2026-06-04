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

#include <cstdint>
#include <string>
#include <vector>

namespace xdebug {

enum class CommandStatus {
    Ok,
    Error,
    CloseSession,
};

struct CommandContext {
    std::string peerAddress;
    std::uint16_t peerPort = 0;
};

struct CommandRequest {
    std::string line;
    std::vector<std::string> tokens;
    CommandContext context;
};

struct CommandResult {
    CommandStatus status = CommandStatus::Ok;
    std::string output;

    CommandResult() = default;
    CommandResult(CommandStatus resultStatus, std::string resultOutput);

    static CommandResult ok(std::string text);
    static CommandResult error(std::string text);
    static CommandResult close(std::string text);
};

} // namespace xdebug
