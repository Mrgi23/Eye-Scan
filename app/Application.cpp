/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "Application.hpp"
#include "database/Database.hpp"
#include "database/Storage.hpp"
#include "threads/InputThread.hpp"
#include "utility/Logger.hpp"

#include <QApplication>

namespace app
{
  Application::Application(const Config& config, QObject* parent)
    : QObject(parent), m_config(std::make_unique<Config>(config))
  {
    m_debugger.setVisible(true);

    db::Storage::instance().initialize(m_config->auth, m_config->database);
    db::Database::instance().initialize(m_config->database);

    if (m_cameraThread.initialize() != types::Status::SUCCESS)
      logger::Error(
        "Failed to initialize camera thread", types::Error::RUNTIME_ERROR
      );

    registerCommands();
    connectSignals();
  }

  void Application::registerCommands()
  {
    m_commands["start"] = [this](const auto&)
    { m_cameraThread.run(CMode::FEED, m_config->feed, m_config->controls); };

    m_commands["stop"] = [this](const auto&) { m_cameraThread.stop(); };

    m_commands["register"] = [this](const auto& args)
    {
      m_processingThread.run(PMode::REGISTER, args);
      m_cameraThread.run(CMode::CAPTURE, m_config->capture, m_config->controls);
    };

    m_commands["update"] = [this](const auto& args)
    {
      m_processingThread.run(PMode::UPDATE, args);
      m_cameraThread.run(CMode::CAPTURE, m_config->capture, m_config->controls);
    };

    m_commands["find"] = [this](const auto&)
    {
      m_processingThread.run(PMode::FIND);
      m_cameraThread.run(CMode::CAPTURE, m_config->capture, m_config->controls);
    };

    m_commands["logs"] = [this](const auto&)
    {
      if (m_debugger.isVisible() && m_debugger.isActiveWindow())
        m_debugger.hide();
      else
      {
        m_debugger.setWindowFlag(Qt::WindowStaysOnTopHint, true);
        m_debugger.show();
        m_debugger.raise();
        m_debugger.activateWindow();
      }
    };

    m_commands["sync"] = [this](const auto&) { db::Storage::instance().sync(); };

    m_commands["clear"] = [this](const auto&) { db::Storage::instance().clear(); };

    m_commands["exit"] = [this](const auto&) { emit quit(); };
  }

  void Application::connectSignals()
  {
    connect(
      &m_cameraThread, &threads::CameraThread::newFeedFrame, &m_display,
      &ui::Display::onNewFrame, Qt::QueuedConnection
    );

    connect(
      &m_processingThread, &threads::ProcessingThread::newPerson, &m_matcher,
      &ui::Matcher::onNewPerson, Qt::QueuedConnection
    );

    connect(
      &m_cameraThread, &QThread::finished, &m_display, &QWindow::hide,
      Qt::QueuedConnection
    );

    connect(
      &m_cameraThread, &QThread::started, &m_matcher, &QWidget::hide,
      Qt::QueuedConnection
    );

    connect(
      &m_cameraThread, &threads::CameraThread::newCaptureFrame, &m_processingThread,
      &threads::ProcessingThread::onNewFrame, Qt::QueuedConnection
    );
  }

  void Application::onNewInput(const QString& line)
  {
    QStringList args = line.split(' ', Qt::SkipEmptyParts);
    if (args.isEmpty())
      return;

    const QString& command = args[0];
    args = args.mid(1);

    auto it = m_commands.find(command);
    if (it != m_commands.end())
      it->second(args);
  }
} // namespace app

int main(int argc, char** argv)
{
  qputenv("QT_QPA_PLATFORMTHEME", "");
  if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", "wayland");

  QApplication main(argc, argv);

  threads::InputThread inputThread;
  app::Application application;

  QObject::connect(
    &inputThread, &threads::InputThread::newInput, &application,
    &app::Application::onNewInput, Qt::QueuedConnection
  );

  QObject::connect(
    &application, &app::Application::quit, &inputThread, &threads::InputThread::stop
  );

  QObject::connect(
    &application, &app::Application::quit, &main, &QApplication::quit
  );

  inputThread.start();
  return main.exec();
}
