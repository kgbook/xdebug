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

#include "xdebug/Command.h"

#include <utility>

namespace xdebug {

CommandResult::CommandResult(CommandStatus resultStatus, std::string resultOutput)
    : status(resultStatus), output(std::move(resultOutput)) {}

CommandResult CommandResult::ok(std::string text) {
    return CommandResult(CommandStatus::Ok, std::move(text));
}

CommandResult CommandResult::error(std::string text) {
    return CommandResult(CommandStatus::Error, std::move(text));
}

CommandResult CommandResult::close(std::string text) {
    return CommandResult(CommandStatus::CloseSession, std::move(text));
}

} // namespace xdebug
