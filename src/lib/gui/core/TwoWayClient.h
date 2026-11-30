/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>

namespace deskflow::gui {

namespace ipc {
class CoreIpcClient;
} // namespace ipc

/**
 * @brief Runs the extra client core used by two-way mode.
 *
 * In two-way mode each computer is the server for its own keyboard and mouse and,
 * at the same time, a client of the other computer's server. The GUI's normal
 * CoreProcess runs the server; this class runs the client next to it as a
 * separate, named core instance (see `--instance`) with its own settings file,
 * derived from the GUI's settings, so the two never collide.
 *
 * The client core tags the input it injects, so the server on the same computer
 * ignores it instead of swallowing it or bouncing the cursor back across an edge.
 */
class TwoWayClient : public QObject
{
  Q_OBJECT

public:
  explicit TwoWayClient(QObject *parent = nullptr);
  ~TwoWayClient() override;

  /**
   * @brief Starts the client if two-way mode is enabled and has an address; otherwise does nothing.
   */
  void start();

  /**
   * @brief Stops the client and keeps it stopped until start() is called again.
   */
  void stop();

  bool isRunning() const;

  /**
   * @brief Path of the settings file handed to the client core; sits next to the GUI's settings file.
   */
  static QString settingsFile();

  /**
   * @brief Writes the client core's settings: a copy of the GUI's settings with the client overrides applied.
   * @return true if the file was written.
   */
  static bool writeSettingsFile(const QString &path, const QString &remoteHost);

Q_SIGNALS:
  void logLine(const QString &line);
  void peerFingerprint(const QString &fingerprint);
  void connectionStateChanged(const QString &state);

private:
  void launch();
  void connectIpc();
  void onFinished(int exitCode, QProcess::ExitStatus status);
  void handleOutput(const QByteArray &data);

  QString m_appPath;
  QProcess *m_process = nullptr;
  ipc::CoreIpcClient *m_ipcClient = nullptr;
  QTimer m_retryTimer;
  bool m_wanted = false;
};

} // namespace deskflow::gui
