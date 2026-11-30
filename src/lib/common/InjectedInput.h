/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

/**
 * @brief Marker stamped on every input event a Deskflow client injects into the OS.
 *
 * Two-way mode runs a server and a client on the same computer: the server
 * shares this computer's own keyboard and mouse, while the client lets the other
 * computer's server drive this one. The server must not mistake the client's
 * injected events for local input, or it would swallow them while it is
 * controlling the other computer and bounce the cursor straight back across an
 * edge when it is not.
 *
 * - Windows: stored in the `dwExtraInfo` field of `INPUT` and read back from the
 *   low-level hooks (`KBDLLHOOKSTRUCT` / `MSLLHOOKSTRUCT`).
 * - macOS: stored in the `kCGEventSourceUserData` field of the posted `CGEvent`
 *   and read back in the Quartz event tap.
 *
 * The value is arbitrary; it spells "DSKF" in ASCII.
 */
constexpr std::uint32_t kInjectedInputTag = 0x44534B46;
