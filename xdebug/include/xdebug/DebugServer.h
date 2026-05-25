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

#include "xdebug/Command.h"
#include "xdebug/Config.h"
#include "xdebug/DebugModule.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace xdebug {

class DebugServer {
public:
    using CommandHandler = std::function<CommandResult(const CommandRequest&)>;

    static DebugServer& instance();

    ~DebugServer();

    DebugServer(const DebugServer&) = delete;
    DebugServer& operator=(const DebugServer&) = delete;

    bool start(const std::string& host = kDefaultHost, std::uint16_t port = kDefaultPort) const;
    void stop() const;
    bool isRunning() const;

    bool registerCommand(const std::string& name, CommandHandler handler, std::string helpText) const;
    bool registerModule(DebugModule* module) const;
    bool unregisterModule(const std::string& name) const;
    bool unregisterModule(const DebugModule* module) const;

    std::string host() const;
    std::uint16_t port() const;

private:
    DebugServer();

    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace xdebug
