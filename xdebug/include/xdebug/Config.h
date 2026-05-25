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

namespace xdebug {

inline constexpr const char* kDefaultHost = "0.0.0.0";
inline constexpr std::uint16_t kDefaultPort = 59695;
inline constexpr int kMinTcpPort = 1;
inline constexpr int kMaxTcpPort = 65535;

} // namespace xdebug
