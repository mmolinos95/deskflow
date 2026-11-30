/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "common/Constants.h"

#include <QString>

/**
 * @brief Instance name the GUI gives the extra client core it runs in two-way mode.
 */
inline const auto kTwoWayCoreInstance = QStringLiteral("twoway");

/**
 * @brief Name of a core instance's IPC socket and single-instance lock.
 *
 * The default (unnamed) instance keeps the historic name so existing setups are
 * unaffected; a named instance (e.g. the two-way client) gets its own, so it can
 * run next to the default one.
 */
inline QString coreInstanceName(const QString &instance = {})
{
  const auto base = QString::fromUtf8(kCoreIpcName);
  return instance.isEmpty() ? base : QStringLiteral("%1-%2").arg(base, instance);
}
