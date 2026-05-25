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

#include "xdebug/Config.h"
#include "xdebug/DebugServer.h"

#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

std::atomic<bool> g_stopRequested{false};
constexpr int kDefaultEncoderFps = 60;
constexpr int kMaxEncoderFps = 240;
constexpr int kDefaultPlayerVolume = 50;
constexpr int kMinPlayerVolume = 0;
constexpr int kMaxPlayerVolume = 100;

void onSignal(int) {
    g_stopRequested = true;
}

int toInt(const std::string& value, const std::string& name) {
    try {
        std::size_t consumed = 0;
        int parsed = std::stoi(value, &consumed);
        if (consumed != value.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return parsed;
    } catch (const std::exception&) {
        throw std::invalid_argument(name + " must be an integer");
    }
}

class PlayerModule final : public xdebug::DebugModule {
public:
    PlayerModule() {
        xdebug::DebugServer::instance().registerModule(this);
    }

    ~PlayerModule() override {
        xdebug::DebugServer::instance().unregisterModule(this);
    }

    std::string name() const override {
        return "player";
    }

    std::string help() const override {
        return "player commands:\n"
               "  player show\n"
               "  player play\n"
               "  player stop\n"
               "  player set-volume <0-100>";
    }

    xdebug::CommandResult handle(const xdebug::CommandRequest& request) override {
        if (request.tokens.empty() || request.tokens[0] == "help") {
            return xdebug::CommandResult::ok(help());
        }

        const std::string& command = request.tokens[0];
        if (command == "show") {
            std::ostringstream oss;
            oss << "player state=" << (playing_ ? "playing" : "stopped") << " volume=" << volume_;
            return xdebug::CommandResult::ok(oss.str());
        }
        if (command == "play") {
            playing_ = true;
            return xdebug::CommandResult::ok("player started");
        }
        if (command == "stop") {
            playing_ = false;
            return xdebug::CommandResult::ok("player stopped");
        }
        if (command == "set-volume") {
            if (request.tokens.size() != 2) {
                return xdebug::CommandResult::error("usage: player set-volume <0-100>");
            }
            int volume = 0;
            try {
                volume = toInt(request.tokens[1], "volume");
            } catch (const std::exception& ex) {
                return xdebug::CommandResult::error(ex.what());
            }
            if (volume < kMinPlayerVolume || volume > kMaxPlayerVolume) {
                return xdebug::CommandResult::error("volume must be in range 0-100");
            }
            volume_ = volume;
            return xdebug::CommandResult::ok("volume updated");
        }

        return xdebug::CommandResult::error("unknown player command: " + command);
    }

private:
    bool playing_ = false;
    int volume_ = kDefaultPlayerVolume;
};

class EncoderModule final : public xdebug::DebugModule {
public:
    EncoderModule() {
        xdebug::DebugServer::instance().registerModule(this);
    }

    ~EncoderModule() override {
        xdebug::DebugServer::instance().unregisterModule(this);
    }

    std::string name() const override {
        return "encoder";
    }

    std::string help() const override {
        return "encoder commands:\n"
               "  encoder show\n"
               "  encoder set-fps <int>\n"
               "  encoder request-idr";
    }

    xdebug::CommandResult handle(const xdebug::CommandRequest& request) override {
        if (request.tokens.empty() || request.tokens[0] == "help") {
            return xdebug::CommandResult::ok(help());
        }

        const std::string& command = request.tokens[0];
        if (command == "show") {
            std::ostringstream oss;
            oss << "encoder fps=" << fps_ << " idr_requests=" << idrRequests_;
            return xdebug::CommandResult::ok(oss.str());
        }
        if (command == "set-fps") {
            if (request.tokens.size() != 2) {
                return xdebug::CommandResult::error("usage: encoder set-fps <int>");
            }
            int fps = 0;
            try {
                fps = toInt(request.tokens[1], "fps");
            } catch (const std::exception& ex) {
                return xdebug::CommandResult::error(ex.what());
            }
            if (fps <= 0 || fps > kMaxEncoderFps) {
                return xdebug::CommandResult::error("fps must be in range 1-240");
            }
            fps_ = fps;
            return xdebug::CommandResult::ok("fps updated");
        }
        if (command == "request-idr") {
            ++idrRequests_;
            return xdebug::CommandResult::ok("idr requested");
        }

        return xdebug::CommandResult::error("unknown encoder command: " + command);
    }

private:
    int fps_ = kDefaultEncoderFps;
    int idrRequests_ = 0;
};

struct Options {
    std::string host = xdebug::kDefaultHost;
    std::uint16_t port = xdebug::kDefaultPort;
};

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) {
            options.host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            int port = toInt(argv[++i], "port");
            if (port < xdebug::kMinTcpPort || port > xdebug::kMaxTcpPort) {
                std::ostringstream oss;
                oss << "port must be in range " << xdebug::kMinTcpPort << '-' << xdebug::kMaxTcpPort;
                throw std::invalid_argument(oss.str());
            }
            options.port = static_cast<std::uint16_t>(port);
        } else if (arg == "--help") {
            std::cout << "usage: xdebug_demo [--host " << xdebug::kDefaultHost
                      << "] [--port " << xdebug::kDefaultPort << "]\n";
            std::exit(0);
        } else {
            throw std::invalid_argument("unknown option: " + arg);
        }
    }
    return options;
}

} // namespace

int main(int argc, char** argv) {
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    Options options;
    try {
        options = parseOptions(argc, argv);
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 2;
    }

    PlayerModule playerModule;
    EncoderModule encoderModule;
    xdebug::DebugServer& server = xdebug::DebugServer::instance();

    server.registerCommand(
        "ping",
        [](const xdebug::CommandRequest&) {
            return xdebug::CommandResult::ok("pong");
        },
        "ping - health check");

    if (!server.start(options.host, options.port)) {
        std::cerr << "failed to start debug server on " << options.host << ':' << options.port << '\n';
        return 1;
    }

    std::cout << "debug server listening on " << options.host << ':' << options.port << '\n';
    std::cout << "try locally: nc 127.0.0.1 " << options.port << '\n';
    std::cout << "try from LAN: nc <this-device-ip> " << options.port << '\n';
    std::cout << "press Ctrl+C to stop\n";

    while (!g_stopRequested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    server.stop();
    std::cout << "debug server stopped\n";
    return 0;
}
