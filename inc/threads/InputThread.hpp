/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#pragma once

#include <QObject>
#include <QThread>

/**
 * @namespace threads
 * @brief Thread components for the application.
 */
namespace threads
{
  /**
   * @class InputThread
   * @brief Thread class for handling user input.
   */
  class InputThread : public QThread
  {
    Q_OBJECT

  public:
    /**
     * @brief Constructs an InputThread object.
     *
     * @param QObject* The parent QObject, default is nullptr.
     */
    explicit InputThread(QObject* = nullptr);

    /**
     * @brief Destroys the InputThread object.
     */
    ~InputThread() override;

    /**
     * @brief Stops the input thread.
     */
    void stop();

  signals:
    /**
     * @brief Signal emitted when new input is received.
     *
     * @param QString The input string received from the user.
     */
    void newInput(const QString&);

  protected:
    /**
     * @brief The main execution function for the input thread.
     *        Continuously reads input from the standard input while the thread is
     * running.
     */
    void run() override;
  };
} // namespace threads
