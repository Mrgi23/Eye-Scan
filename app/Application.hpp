/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#pragma once

#include "Config.hpp"
#include "threads/CameraThread.hpp"
#include "threads/ProcessingThread.hpp"
#include "ui/Debugger.hpp"
#include "ui/Display.hpp"
#include "ui/Matcher.hpp"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QThread>

#include <functional>
#include <map>
#include <memory>
#include <utility>

namespace app
{
  class Application : public QObject
  {
    Q_OBJECT

    using CMode = threads::CameraThread::Mode;
    using PMode = threads::ProcessingThread::Mode;
    using Handler = std::function<void(const QStringList&)>;

  public:
    /**
     * @brief Constructs new Application object.
     *
     * @param Config The configuration object for the application.
     * @param QObject* The parent QObject, default is nullptr.
     */
    explicit Application(const Config& = Config(), QObject* = nullptr);

    /**
     * @brief Registers all available commands for the application.
     */
    void registerCommands();

    /**
     * @brief Connects all necessary signals for the application.
     */
    void connectSignals();

  public slots:
    /**
     * @brief Slot called when a new input line is received from the user.
     *
     * @param QString The input line from the user.
     */
    void onNewInput(const QString&);

  signals:
    /**
     * @brief Signal emitted when the application is requested to quit.
     */
    void quit();

  private:
    std::unique_ptr<Config> m_config;
    std::map<QString, Handler> m_commands;

    ui::Debugger m_debugger;
    ui::Display m_display;
    ui::Matcher m_matcher;
    threads::CameraThread m_cameraThread;
    threads::ProcessingThread m_processingThread;
  };
} // namespace app
