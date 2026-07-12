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

# xdebug Technical Design

## Goal

`xdebug` is a small TCP text-command debug service for native C++ programs. It keeps the useful interaction model of an in-process debug utility: run a service in the process, connect with `nc`, send a command, and receive a plain-text response.

`nc` and `telnet` are client tools for exercising the TCP protocol. They are not part of the library.

## Build Layout

```text
xdebug/include/xdebug/ public API
xdebug/src/            library implementation
demo/                  standalone xdebug_demo app
docs/                  markdown and PlantUML documentation
CMakeLists.txt         workspace entrypoint
xdebug/CMakeLists.txt  builds libxdebug.so and libxdebug.a
demo/CMakeLists.txt    builds xdebug_demo
```

## Public API

`DebugServer` is a process-wide singleton accessed with `xdebug::DebugServer::instance()`. It owns the TCP listener and event-loop thread. Applications explicitly call `start(host, port)` and `stop()`.

`DebugModule` is the extension point. Each module has a unique name, help text, and a `handle()` method that receives tokenized command arguments. `DebugServer` stores non-owning module pointers; module owners register in their constructor and unregister in their destructor.

`CommandRequest` carries the original line, parsed tokens, and peer information. `CommandResult` carries response text and whether the current TCP session should stay open or close.

## Command Protocol

- Transport: TCP.
- Client: any line-oriented TCP client; tested local path is `nc 127.0.0.1 59695`.
- `nc` is preferred because it sends raw TCP bytes. `telnet` is acceptable for manual debugging, but some implementations may send telnet option negotiation bytes before the text command stream.
- Default bind address and port are centralized as `xdebug::kDefaultHost` and `xdebug::kDefaultPort` (`0.0.0.0:59695`). This accepts IPv4 connections delivered to any local interface, such as `127.0.0.1`, `10.48.11.15`, or `192.168.1.104`.
- Framing: one command per newline-terminated line.
- Tokenization: whitespace separated, with double quotes and backslash escape support.
- Response: UTF-8/plain text ending with newline.

Built-in commands:

```text
help [command|module]
modules
server status
quit
```

Demo commands:

```text
ping
player show
player play
player stop
player set-volume <0-100>
encoder show
encoder set-fps <int>
encoder request-idr
```

## Network Model

The server uses POSIX sockets and `poll()` in a single worker thread. The listener accepts multiple clients. Each client has an input buffer so fragmented TCP reads are safe as long as commands are newline terminated.

`stop()` flips the running flag, wakes the polling thread with a pipe, joins the thread, and closes all file descriptors.

## Design Notes

- Singleton access through `xdebug::DebugServer::instance()`, but lifecycle remains explicit.
- Modules are non-owned; module owners register in constructors and unregister in destructors.
- No hard-coded loopback bind or scattered default port; callers can pass another host or port.
- Registry operations are protected by a mutex.
- Command parsing supports quoted arguments and reports parse errors.
- Built-in command dispatch is separated from module dispatch.
- Public headers do not depend on logging or socket implementation details.

## Diagrams

- Architecture: `docs/architecture.puml`
- Class UML: `docs/class-diagram.puml`
- Command sequence: `docs/sequence-command.puml`

Render example:

```bash
plantuml docs/*.puml
```
