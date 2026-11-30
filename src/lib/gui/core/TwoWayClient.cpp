/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "TwoWayClient.h"

#include "common/Constants.h"
#include "common/CoreInstance.h"
#include "common/Settings.h"
#include "gui/ipc/CoreIpcClient.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>

namespace deskflow::gui {

namespace {
const int kRetryDelay = 1000;
const auto kLogPrefix = QStringLiteral("[two-way] ");
} // namespace

TwoWayClient::TwoWayClient(QObject *parent) : QObject(parent)
{
  m_appPath = QStringLiteral("%1/%2").arg(QCoreApplication::applicationDirPath(), kCoreBinName);

  m_retryTimer.setSingleShot(true);
  connect(&m_retryTimer, &QTimer::timeout, this, [this] {
    if (m_wanted && !isRunning()) {
      launch();
    }
  });
}

TwoWayClient::~TwoWayClient()
{
  m_wanted = false;
  if (m_process && m_process->state() != QProcess::NotRunning) {
    m_process->terminate();
    if (!m_process->waitForFinished(kRetryDelay)) {
      m_process->kill();
    }
  }
}

QString TwoWayClient::settingsFile()
{
  const auto dir = QFileInfo(Settings::settingsFile()).absolutePath();
  return QStringLiteral("%1/%2-twoway-client.conf").arg(dir, kAppName);
}

bool TwoWayClient::writeSettingsFile(const QString &path, const QString &remoteHost)
{
  // start from the gui's own settings so the client shares this computer's name,
  // port, interface, tls certificate and trusted-servers list.
  Settings::save(false);
  QFile::remove(path);
  if (!QFile::copy(Settings::settingsFile(), path)) {
    qWarning().noquote() << "two-way: could not copy settings to" << path;
    return false;
  }
  QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);

  QSettings settings(path, QSettings::IniFormat);
  settings.setValue(Settings::Client::RemoteHost, remoteHost);
  // tells the client core it shares this computer with a server, so it tags its keys (macOS).
  settings.setValue(Settings::TwoWay::Enabled, true);
  // the gui shows the client's output in its log; don't fight the server over the log file.
  settings.setValue(Settings::Log::ToFile, false);
  // the client always runs as a plain desktop process next to the gui.
  settings.setValue(Settings::Core::ProcessMode, Settings::ProcessMode::Desktop);
  settings.sync();

  return settings.status() == QSettings::NoError;
}

bool TwoWayClient::isRunning() const
{
  return m_process && m_process->state() != QProcess::NotRunning;
}

void TwoWayClient::start()
{
  if (!Settings::value(Settings::TwoWay::Enabled).toBool()) {
    return;
  }

  if (Settings::value(Settings::TwoWay::RemoteHost).toString().trimmed().isEmpty()) {
    qWarning("two-way mode is on but the other computer's address is empty, not starting the two-way client");
    return;
  }

  m_wanted = true;
  if (!isRunning()) {
    launch();
  }
}

void TwoWayClient::stop()
{
  m_wanted = false;
  m_retryTimer.stop();

  if (!isRunning()) {
    return;
  }

  qInfo("stopping two-way client");
  if (m_ipcClient && m_ipcClient->isConnected()) {
    m_ipcClient->sendStop();
  } else {
    m_process->terminate();
  }

  // make sure it really goes away, even if it ignores the polite request.
  QTimer::singleShot(kRetryDelay * 2, this, [process = m_process] {
    if (process && process->state() != QProcess::NotRunning) {
      process->kill();
    }
  });
}

void TwoWayClient::launch()
{
  const auto remoteHost = Settings::value(Settings::TwoWay::RemoteHost).toString().trimmed();
  const auto configFile = settingsFile();
  if (!writeSettingsFile(configFile, remoteHost)) {
    qCritical().noquote() << "two-way: not starting client, settings file not written:" << configFile;
    return;
  }

  if (m_process) {
    m_process->deleteLater();
  }
  m_process = new QProcess(this);
  connect(m_process, &QProcess::finished, this, &TwoWayClient::onFinished);
  connect(m_process, &QProcess::readyReadStandardOutput, this, [this] {
    handleOutput(m_process->readAllStandardOutput());
  });
  connect(m_process, &QProcess::readyReadStandardError, this, [this] {
    handleOutput(m_process->readAllStandardError());
  });

  const QStringList args = {
      QStringLiteral("client"), QStringLiteral("--settings"), configFile, QStringLiteral("--instance"),
      kTwoWayCoreInstance
  };
  qInfo().noquote() << "starting two-way client, connecting to" << remoteHost;
  m_process->start(m_appPath, args);

  if (!m_process->waitForStarted()) {
    qCritical().noquote() << "two-way: client core failed to start:" << m_process->errorString();
    return;
  }

  // give the core a moment to open its ipc server.
  QTimer::singleShot(kRetryDelay, this, &TwoWayClient::connectIpc);
}

void TwoWayClient::connectIpc()
{
  if (!isRunning()) {
    return;
  }

  if (m_ipcClient) {
    m_ipcClient->disconnectFromServer();
    m_ipcClient->deleteLater();
  }

  m_ipcClient = new ipc::CoreIpcClient(this, coreInstanceName(kTwoWayCoreInstance));
  connect(
      m_ipcClient, &ipc::CoreIpcClient::commandReceived, this,
      [this](const QString &command, const QString &args) {
        if (command == QStringLiteral("peerFingerprint")) {
          Q_EMIT peerFingerprint(args);
        } else if (command == QStringLiteral("connectionState")) {
          Q_EMIT connectionStateChanged(args);
        }
      },
      Qt::QueuedConnection
  );
  connect(m_ipcClient, &ipc::CoreIpcClient::serverShutdown, this, [this, client = m_ipcClient] {
    client->deleteLater();
    if (m_ipcClient == client) {
      m_ipcClient = nullptr;
    }
  });
  m_ipcClient->connectToServer();
}

void TwoWayClient::onFinished(int exitCode, QProcess::ExitStatus)
{
  qInfo("two-way client exited with code %d", exitCode);
  Q_EMIT connectionStateChanged(QStringLiteral("Disconnected"));

  if (m_wanted) {
    // keep it alive for as long as the server runs, e.g. after the other computer restarts.
    m_retryTimer.start(kRetryDelay);
  }
}

void TwoWayClient::handleOutput(const QByteArray &data)
{
  static const auto lineSplit = QRegularExpression(QStringLiteral("\r\n|\r|\n"));
  const auto lines = QString::fromUtf8(data).split(lineSplit, Qt::SkipEmptyParts);
  for (const auto &line : lines) {
    Q_EMIT logLine(kLogPrefix + line);
  }
}

} // namespace deskflow::gui
