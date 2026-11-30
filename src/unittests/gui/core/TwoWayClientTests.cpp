/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "TwoWayClientTests.h"

#include "common/CoreInstance.h"
#include "common/Settings.h"
#include "gui/core/TwoWayClient.h"

#include <QFileInfo>
#include <QSettings>

using namespace deskflow::gui;

void TwoWayClientTests::initTestCase()
{
  QVERIFY(m_dir.isValid());
  Settings::setSettingsFile(m_dir.filePath(QStringLiteral("Deskflow.conf")));
  Settings::setValue(Settings::Core::ComputerName, QStringLiteral("WHITETOWER"));
  Settings::setValue(Settings::Core::Port, 24800);
  Settings::setValue(Settings::Log::ToFile, true);
  Settings::setValue(Settings::TwoWay::Enabled, true);
  Settings::setValue(Settings::TwoWay::RemoteHost, QStringLiteral("macbook.local"));
  Settings::save(false);
}

void TwoWayClientTests::coreInstanceName()
{
  // the default instance keeps the historic name so existing setups are untouched.
  QCOMPARE(::coreInstanceName(), QString::fromUtf8(kCoreIpcName));
  QCOMPARE(::coreInstanceName(kTwoWayCoreInstance), QStringLiteral("%1-%2").arg(kCoreIpcName, kTwoWayCoreInstance));
  QVERIFY(::coreInstanceName(kTwoWayCoreInstance) != ::coreInstanceName());
}

void TwoWayClientTests::settingsFileSitsNextToSettings()
{
  // same folder means the client shares the tls certificate and trusted-servers list.
  QCOMPARE(QFileInfo(TwoWayClient::settingsFile()).absolutePath(), QFileInfo(Settings::settingsFile()).absolutePath());
  QVERIFY(TwoWayClient::settingsFile() != Settings::settingsFile());
}

void TwoWayClientTests::writeSettingsFile()
{
  const auto path = TwoWayClient::settingsFile();
  QVERIFY(TwoWayClient::writeSettingsFile(path, QStringLiteral("macbook.local")));

  QSettings client(path, QSettings::IniFormat);
  QCOMPARE(client.value(Settings::Client::RemoteHost).toString(), QStringLiteral("macbook.local"));
  QCOMPARE(client.value(Settings::TwoWay::Enabled).toBool(), true);
  QCOMPARE(client.value(Settings::Log::ToFile).toBool(), false);
  QCOMPARE(client.value(Settings::Core::ProcessMode).toInt(), static_cast<int>(Settings::ProcessMode::Desktop));

  // carried over from the gui's own settings.
  QCOMPARE(client.value(Settings::Core::ComputerName).toString(), QStringLiteral("WHITETOWER"));
  QCOMPARE(client.value(Settings::Core::Port).toInt(), 24800);

  // the gui's own settings are left alone.
  QCOMPARE(Settings::value(Settings::Log::ToFile).toBool(), true);
}

QTEST_MAIN(TwoWayClientTests)
