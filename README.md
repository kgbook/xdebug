<!--
  Copyright (C) 2026  kgbook

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.
-->

# xdebug

`xdebug` is a lightweight, cross-platform TCP text-command debug service for
native C++ programs on POSIX systems and Windows.

It is designed for embedded and media-service debugging: link either `libxdebug.so` or `libxdebug.a`, register module commands in the module owner's constructor, start one process-wide debug server, and inspect or change runtime state with tools such as `nc` or `telnet`.

## Features

- Process-wide singleton server: `xdebug::DebugServer::instance()`
- Module lifecycle owned by module owners, not by the server
- RAII-friendly module registration and unregistration
- Plain line-based TCP command protocol
- Default listener: `xdebug::kDefaultHost:xdebug::kDefaultPort` (`0.0.0.0:59695`)
- Multi-interface support: loopback, Ethernet, Wi-Fi, and other reachable IPv4 interfaces
- Native readiness/wakeup backends: `poll` + pipe on POSIX and `WSAPoll` + UDP
  wakeup sockets on Windows
- CMake builds:
  - `libxdebug.so`
  - `libxdebug.a`
  - `xdebug.dll` / `xdebug.lib` on Windows
  - `xdebug_demo`

## Build

```bash
cmake -S . -B build
cmake --build build
```

Outputs:

```text
build/xdebug/libxdebug.so
build/xdebug/libxdebug.a
build/demo/xdebug_demo
```

## Run Demo

```bash
./build/demo/xdebug_demo
```

The demo binds `<xdebug::kDefaultHost>:<xdebug::kDefaultPort>` by default (`0.0.0.0:59695`), so it accepts connections through any local IPv4 interface.

Local loopback:

```bash
nc 127.0.0.1 59695
```

Ethernet or Wi-Fi:

```bash
nc 10.48.11.15 59695
nc 192.168.1.104 59695
```

## nc And telnet

`nc` is the preferred client because it sends raw TCP bytes. It is predictable for line-based debug protocols:

```bash
nc 127.0.0.1 59695
```

`telnet` can also be useful when `nc` is not available:

```bash
telnet 127.0.0.1 59695
```

However, telnet is not just a raw TCP client. Some implementations send telnet option negotiation bytes. `xdebug` uses a simple text protocol, so `nc` is cleaner for automated tests and scripts. Use telnet mainly for manual checks on constrained systems where telnet is already installed.

## Demo Commands

```text
help
modules
ping
server status
player show
player play
player stop
player set-volume 80
encoder show
encoder set-fps 30
encoder request-idr
quit
```

## Module Lifecycle Pattern

```cpp
class EncoderModule final : public xdebug::DebugModule {
public:
    EncoderModule() {
        xdebug::DebugServer::instance().registerModule(this);
    }

    ~EncoderModule() override {
        xdebug::DebugServer::instance().unregisterModule(this);
    }

    std::string name() const override { return "encoder"; }
    std::string help() const override { return "encoder show"; }

    xdebug::CommandResult handle(const xdebug::CommandRequest& request) override {
        return xdebug::CommandResult::ok("encoder state");
    }
};
```

The server stores non-owning module pointers. The module owner must ensure the module outlives its registration.

## Documents

- [Technical design](docs/technical-design.md)
- [Usage](docs/usage.md)
- [Architecture PlantUML](docs/architecture.puml)
- [Class PlantUML](docs/class-diagram.puml)
- [Command sequence PlantUML](docs/sequence-command.puml)

## License

GNU Lesser General Public License v2.1 or later. See [LICENSE](LICENSE).
