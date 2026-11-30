/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include <QTemporaryDir>
#include <QTest>

class TwoWayClientTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void initTestCase();
  void coreInstanceName();
  void settingsFileSitsNextToSettings();
  void writeSettingsFile();

private:
  QTemporaryDir m_dir;
};
