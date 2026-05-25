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

# xdebug Usage

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/demo/xdebug_demo --port 59695
```

By default the demo binds `xdebug::kDefaultHost:xdebug::kDefaultPort` (`0.0.0.0:59695`), so it accepts IPv4 TCP connections arriving on any local interface.

From the same machine:

```bash
nc 127.0.0.1 59695
```

From another machine on a reachable network, use the target interface address:

```bash
nc 10.48.11.15 59695
nc 192.168.1.104 59695
```

`nc` is preferred for automation because it behaves like a raw TCP client.

`telnet` can be used for manual checks when `nc` is unavailable:

```bash
telnet 127.0.0.1 59695
telnet 10.48.11.15 59695
```

Some telnet implementations send option negotiation bytes before user input. If commands look garbled, use `nc` for the clean raw TCP path.

Example commands:

```text
help
modules
ping
server status
player show
player set-volume 80
encoder show
encoder set-fps 30
encoder request-idr
quit
```
