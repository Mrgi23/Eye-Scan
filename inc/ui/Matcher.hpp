/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#pragma once

#include "utility/Types.hpp"

#include <QLabel>
#include <QString>
#include <QWidget>

/**
 * @namespace ui
 * @brief User interface components for the application.
 */
namespace ui
{
  class Matcher : public QWidget
  {
    Q_OBJECT

  public:
    /**
     * @brief Construct a new Matcher widget.
     *
     * @param QWidget* The parent QWidget, default is nullptr.
     */
    explicit Matcher(QWidget* = nullptr);

  public slots:
    /**
     * @brief Slot called when a new person is received.
     *
     * @param types::PersonView The new person data.
     */
    void onNewPerson(const types::PersonView&);

  private:
    QLabel m_imageLabel;
    QLabel m_matchLabel;
    QLabel m_idLabel;
    QLabel m_firstNameLabel;
    QLabel m_lastNameLabel;
    QLabel m_modifiedAtLabel;
    QLabel m_countLabel;
    QLabel m_codeFileLabel;
    QLabel m_imageFileLabel;
  };
} // namespace ui
