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

#include "xdebug/DebugServer.h"

#include "CommandParser.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <climits>
#include <cstring>
#include <map>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace xdebug {
namespace {

constexpr int kBacklog = 16;
constexpr std::size_t kReadBufferSize = 4096;

#if defined(_WIN32)
using SocketHandle = SOCKET;
using PollDescriptor = WSAPOLLFD;
constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
#else
using SocketHandle = int;
using PollDescriptor = pollfd;
constexpr SocketHandle kInvalidSocket = -1;
#endif

bool initializeSockets() {
#if defined(_WIN32)
    static std::once_flag once;
    static bool initialized = false;
    std::call_once(once, [] {
        WSADATA data{};
        initialized = ::WSAStartup(MAKEWORD(2, 2), &data) == 0;
    });
    return initialized;
#else
    return true;
#endif
}

bool interruptedSocketCall() {
#if defined(_WIN32)
    return ::WSAGetLastError() == WSAEINTR;
#else
    return errno == EINTR;
#endif
}

void closeFd(SocketHandle& fd) {
    if (fd != kInvalidSocket) {
#if defined(_WIN32)
        ::closesocket(fd);
#else
        ::close(fd);
#endif
        fd = kInvalidSocket;
    }
}

bool sendAll(SocketHandle fd, const std::string& text) {
    const char* data = text.data();
    std::size_t remaining = text.size();
    while (remaining > 0) {
#if defined(_WIN32)
        const int requested = static_cast<int>(
            remaining > INT_MAX ? INT_MAX : remaining);
        const int sent = ::send(fd, data, requested, 0);
        if (sent == SOCKET_ERROR) {
#else
        const ssize_t sent = ::send(fd, data, remaining, 0);
        if (sent < 0) {
#endif
            if (interruptedSocketCall()) {
                continue;
            }
            return false;
        }
        if (sent == 0) {
            return false;
        }
        data += sent;
        remaining -= static_cast<std::size_t>(sent);
    }
    return true;
}

bool setReuseAddress(SocketHandle fd) {
    constexpr int reuse = 1;
#if defined(_WIN32)
    return ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR,
                        reinterpret_cast<const char*>(&reuse), sizeof(reuse)) == 0;
#else
    return ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR,
                        &reuse, sizeof(reuse)) == 0;
#endif
}

bool createWakePair(SocketHandle& receiver, SocketHandle& sender) {
#if defined(_WIN32)
    receiver = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (receiver == kInvalidSocket) return false;
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (::bind(receiver, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
        closeFd(receiver);
        return false;
    }
    int addressLength = sizeof(address);
    if (::getsockname(receiver, reinterpret_cast<sockaddr*>(&address),
                      &addressLength) != 0) {
        closeFd(receiver);
        return false;
    }
    sender = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sender == kInvalidSocket ||
        ::connect(sender, reinterpret_cast<sockaddr*>(&address),
                  sizeof(address)) != 0) {
        closeFd(sender);
        closeFd(receiver);
        return false;
    }
    return true;
#else
    int descriptors[2] = {-1, -1};
    if (::pipe(descriptors) != 0) return false;
    receiver = descriptors[0];
    sender = descriptors[1];
    return true;
#endif
}

int pollDescriptors(std::vector<PollDescriptor>& descriptors) {
#if defined(_WIN32)
    return ::WSAPoll(descriptors.data(),
                     static_cast<ULONG>(descriptors.size()), -1);
#else
    return ::poll(descriptors.data(), descriptors.size(), -1);
#endif
}

void wakeSocket(SocketHandle fd) {
    constexpr char wake = 1;
#if defined(_WIN32)
    (void)::send(fd, &wake, sizeof(wake), 0);
#else
    (void)::write(fd, &wake, sizeof(wake));
#endif
}

void drainWakeSocket(SocketHandle fd) {
    char buffer[64] = {0};
#if defined(_WIN32)
    (void)::recv(fd, buffer, sizeof(buffer), 0);
#else
    (void)::read(fd, buffer, sizeof(buffer));
#endif
}

std::string ensureTrailingNewline(std::string text) {
    if (text.empty() || text.back() != '\n') {
        text.push_back('\n');
    }
    return text;
}

std::string endpointAddress(const sockaddr_in& address) {
    char buffer[INET_ADDRSTRLEN] = {0};
    const char* converted = ::inet_ntop(AF_INET, &address.sin_addr, buffer, sizeof(buffer));
    return converted == nullptr ? "unknown" : std::string(converted);
}

} // namespace

class DebugServer::Impl {
public:
    ~Impl() {
        stop();
    }

    bool start(const std::string& bindHost, std::uint16_t bindPort) {
        std::lock_guard<std::mutex> lock(lifecycleMutex_);
        if (running_) {
            return true;
        }
        if (!initializeSockets()) {
            return false;
        }

        SocketHandle listenFd = ::socket(AF_INET, SOCK_STREAM, 0);
        if (listenFd == kInvalidSocket) {
            return false;
        }

        if (!setReuseAddress(listenFd)) {
            closeFd(listenFd);
            return false;
        }

        sockaddr_in bindAddress{};
        bindAddress.sin_family = AF_INET;
        bindAddress.sin_port = htons(bindPort);
        if (::inet_pton(AF_INET, bindHost.c_str(), &bindAddress.sin_addr) != 1) {
            closeFd(listenFd);
            return false;
        }

        if (::bind(listenFd, reinterpret_cast<sockaddr*>(&bindAddress), sizeof(bindAddress)) < 0) {
            closeFd(listenFd);
            return false;
        }

        if (::listen(listenFd, kBacklog) < 0) {
            closeFd(listenFd);
            return false;
        }

        SocketHandle wakeReadFd = kInvalidSocket;
        SocketHandle wakeWriteFd = kInvalidSocket;
        if (!createWakePair(wakeReadFd, wakeWriteFd)) {
            closeFd(listenFd);
            return false;
        }

        host_ = bindHost;
        port_ = bindPort;
        listenFd_ = listenFd;
        wakeReadFd_ = wakeReadFd;
        wakeWriteFd_ = wakeWriteFd;
        running_ = true;
        worker_ = std::thread([this] { eventLoop(); });
        return true;
    }

    void stop() {
        {
            std::lock_guard<std::mutex> lock(lifecycleMutex_);
            if (!running_) {
                return;
            }
            running_ = false;
            // One byte is enough to wake the platform poller.
            wakeSocket(wakeWriteFd_);
        }

        if (worker_.joinable()) {
            worker_.join();
        }

        std::lock_guard<std::mutex> lock(lifecycleMutex_);
        closeFd(listenFd_);
        closeFd(wakeReadFd_);
        closeFd(wakeWriteFd_);
    }

    bool isRunning() const {
        return running_;
    }

    bool registerCommand(const std::string& name, CommandHandler handler, std::string helpText) {
        if (name.empty() || !handler) {
            return false;
        }

        std::lock_guard<std::mutex> lock(registryMutex_);
        if (commands_.find(name) != commands_.end() || modules_.find(name) != modules_.end()) {
            return false;
        }

        commands_.emplace(name, CommandEntry{std::move(handler), std::move(helpText)});
        return true;
    }

    bool registerModule(DebugModule* module) {
        if (!module || module->name().empty()) {
            return false;
        }

        std::lock_guard<std::mutex> lock(registryMutex_);
        if (commands_.find(module->name()) != commands_.end() || modules_.find(module->name()) != modules_.end()) {
            return false;
        }

        modules_.emplace(module->name(), module);
        return true;
    }

    bool unregisterModule(const std::string& name) {
        std::lock_guard<std::mutex> lock(registryMutex_);
        return modules_.erase(name) > 0;
    }

    bool unregisterModule(const DebugModule* module) {
        std::lock_guard<std::mutex> lock(registryMutex_);
        for (auto it = modules_.begin(); it != modules_.end(); ++it) {
            if (it->second == module) {
                modules_.erase(it);
                return true;
            }
        }
        return false;
    }

    std::string host() const {
        return host_;
    }

    std::uint16_t port() const {
        return port_;
    }

private:
    struct Client {
        SocketHandle fd = kInvalidSocket;
        std::string peerAddress;
        std::uint16_t peerPort = 0;
        std::string inputBuffer;
    };

    struct CommandEntry {
        CommandHandler handler;
        std::string helpText;
    };

    void eventLoop() {
        std::map<SocketHandle, Client> clients;

        while (running_) {
            std::vector<PollDescriptor> fds;
            fds.push_back({listenFd_, POLLIN, 0});
            fds.push_back({wakeReadFd_, POLLIN, 0});
            for (std::map<SocketHandle, Client>::const_iterator it = clients.begin();
                 it != clients.end(); ++it) {
                fds.push_back({it->first, POLLIN, 0});
            }

            int ready = pollDescriptors(fds);
            if (ready < 0) {
                if (interruptedSocketCall()) {
                    continue;
                }
                break;
            }

            for (const auto& fdInfo : fds) {
                if ((fdInfo.revents & POLLIN) == 0) {
                    if ((fdInfo.revents & (POLLHUP | POLLERR | POLLNVAL)) != 0) {
                        closeClient(clients, fdInfo.fd);
                    }
                    continue;
                }

                if (fdInfo.fd == listenFd_) {
                    acceptClient(clients);
                } else if (fdInfo.fd == wakeReadFd_) {
                    drainWakePipe();
                } else {
                    readClient(clients, fdInfo.fd);
                }
            }
        }

        for (std::map<SocketHandle, Client>::iterator it = clients.begin();
             it != clients.end(); ++it) {
            closeFd(it->second.fd);
        }
        clients.clear();
    }

    void acceptClient(std::map<SocketHandle, Client>& clients) const {
        sockaddr_in clientAddress{};
#if defined(_WIN32)
        int addressLength = sizeof(clientAddress);
#else
        socklen_t addressLength = sizeof(clientAddress);
#endif
        SocketHandle clientFd = ::accept(
            listenFd_, reinterpret_cast<sockaddr*>(&clientAddress), &addressLength);
        if (clientFd == kInvalidSocket) {
            return;
        }

        Client client;
        client.fd = clientFd;
        client.peerAddress = endpointAddress(clientAddress);
        client.peerPort = ntohs(clientAddress.sin_port);
        clients.emplace(clientFd, std::move(client));
        (void)sendAll(clientFd, "xdebug ready. type 'help' for commands.\n");
    }

    void readClient(std::map<SocketHandle, Client>& clients, SocketHandle fd) {
        const auto it = clients.find(fd);
        if (it == clients.end()) {
            return;
        }

        char buffer[kReadBufferSize] = {0};
#if defined(_WIN32)
        const int received = ::recv(fd, buffer, sizeof(buffer), 0);
#else
        const ssize_t received = ::recv(fd, buffer, sizeof(buffer), 0);
#endif
        if (received <= 0) {
            closeClient(clients, fd);
            return;
        }

        Client& client = it->second;
        client.inputBuffer.append(buffer, static_cast<std::size_t>(received));

        std::size_t newlinePos = std::string::npos;
        while ((newlinePos = client.inputBuffer.find('\n')) != std::string::npos) {
            std::string line = client.inputBuffer.substr(0, newlinePos + 1);
            client.inputBuffer.erase(0, newlinePos + 1);

            CommandResult result = executeLine(client, trimLineTerminators(std::move(line)));
            if (!sendAll(fd, ensureTrailingNewline(std::move(result.output)))) {
                closeClient(clients, fd);
                return;
            }

            if (result.status == CommandStatus::CloseSession) {
                closeClient(clients, fd);
                return;
            }
        }
    }

    CommandResult executeLine(const Client& client, const std::string& line) {
        ParseResult parsed = parseCommandLine(line);
        if (!parsed.ok) {
            return CommandResult::error(parsed.error);
        }
        if (parsed.tokens.empty()) {
            return CommandResult::ok("");
        }

        CommandRequest request;
        request.line = line;
        request.tokens = parsed.tokens;
        request.context.peerAddress = client.peerAddress;
        request.context.peerPort = client.peerPort;
        return dispatch(request);
    }

    CommandResult dispatch(const CommandRequest& request) {
        const std::string& head = request.tokens.front();

        if (head == "help") {
            return CommandResult::ok(helpText(request.tokens));
        }
        if (head == "modules") {
            return CommandResult::ok(moduleList());
        }
        if (head == "quit" || head == "exit") {
            return CommandResult::close("bye");
        }
        if (head == "server") {
            return handleServerCommand(request);
        }

        CommandEntry command;
        DebugModule* module = nullptr;
        {
            std::lock_guard<std::mutex> lock(registryMutex_);
            auto commandIt = commands_.find(head);
            if (commandIt != commands_.end()) {
                command = commandIt->second;
            }
            auto moduleIt = modules_.find(head);
            if (moduleIt != modules_.end()) {
                module = moduleIt->second;
            }
        }

        if (command.handler) {
            return command.handler(request);
        }
        if (module) {
            CommandRequest moduleRequest = request;
            moduleRequest.tokens.assign(request.tokens.begin() + 1, request.tokens.end());
            return module->handle(moduleRequest);
        }

        return CommandResult::error("unknown command: " + head + "\ntry: help");
    }

    CommandResult handleServerCommand(const CommandRequest& request) const {
        if (request.tokens.size() == 2 && request.tokens[1] == "status") {
            std::ostringstream oss;
            oss << "server running on " << host_ << ':' << port_;
            return CommandResult::ok(oss.str());
        }
        return CommandResult::error("usage: server status");
    }

    std::string helpText(const std::vector<std::string>& tokens) const {
        std::lock_guard<std::mutex> lock(registryMutex_);
        if (tokens.size() == 2) {
            auto moduleIt = modules_.find(tokens[1]);
            if (moduleIt != modules_.end()) {
                return moduleIt->second->help();
            }
            auto commandIt = commands_.find(tokens[1]);
            if (commandIt != commands_.end()) {
                return commandIt->second.helpText;
            }
            return "no help for: " + tokens[1];
        }

        std::ostringstream oss;
        oss << "built-in commands:\n";
        oss << "  help [command|module]\n";
        oss << "  modules\n";
        oss << "  server status\n";
        oss << "  quit\n";
        if (!commands_.empty()) {
            oss << "registered commands:\n";
            for (const auto& item : commands_) {
                oss << "  " << item.first << " - " << item.second.helpText << '\n';
            }
        }
        if (!modules_.empty()) {
            oss << "modules:\n";
            for (const auto& item : modules_) {
                oss << "  " << item.first << '\n';
            }
        }
        return oss.str();
    }

    std::string moduleList() const {
        std::lock_guard<std::mutex> lock(registryMutex_);
        if (modules_.empty()) {
            return "no modules registered";
        }

        std::ostringstream oss;
        for (const auto& item : modules_) {
            oss << item.first << '\n';
        }
        return oss.str();
    }

    static void closeClient(std::map<SocketHandle, Client>& clients,
                            SocketHandle fd) {
        const auto it = clients.find(fd);
        if (it == clients.end()) {
            return;
        }
        closeFd(it->second.fd);
        clients.erase(it);
    }

    void drainWakePipe() const {
        drainWakeSocket(wakeReadFd_);
    }

    mutable std::mutex lifecycleMutex_;
    mutable std::mutex registryMutex_;
    std::atomic<bool> running_{false};
    std::thread worker_;
    SocketHandle listenFd_ = kInvalidSocket;
    SocketHandle wakeReadFd_ = kInvalidSocket;
    SocketHandle wakeWriteFd_ = kInvalidSocket;
    std::string host_ = kDefaultHost;
    std::uint16_t port_ = kDefaultPort;
    std::map<std::string, CommandEntry> commands_;
    std::map<std::string, DebugModule*> modules_;
};

DebugServer& DebugServer::instance() {
    static DebugServer server;
    return server;
}

DebugServer::DebugServer() : impl_(new Impl) {}

DebugServer::~DebugServer() = default;

bool DebugServer::start(const std::string& host, const std::uint16_t port) const {
    return impl_->start(host, port);
}

void DebugServer::stop() const {
    impl_->stop();
}

bool DebugServer::isRunning() const {
    return impl_->isRunning();
}

bool DebugServer::registerCommand(const std::string& name, CommandHandler handler, std::string helpText) const
{
    return impl_->registerCommand(name, std::move(handler), std::move(helpText));
}

bool DebugServer::registerModule(DebugModule* module) const {
    return impl_->registerModule(module);
}

bool DebugServer::unregisterModule(const std::string& name) const {
    return impl_->unregisterModule(name);
}

bool DebugServer::unregisterModule(const DebugModule* module) const {
    return impl_->unregisterModule(module);
}

std::string DebugServer::host() const {
    return impl_->host();
}

std::uint16_t DebugServer::port() const {
    return impl_->port();
}

} // namespace xdebug
