/*
 * Copyright (C) 2026 Contributeurs ClassBoard
 *
 * This file is part of ClassBoard, a fork of OpenBoard.
 *
 * ClassBoard is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License,
 * with a specific linking exception for the OpenSSL project's
 * "OpenSSL" library (or with modified versions of it that use the
 * same license as the "OpenSSL" library).
 *
 * ClassBoard is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with ClassBoard. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <QObject>
#include <functional>
#include <QList>

class QDialog;
class QStackedWidget;
class QTabWidget;
class QToolButton;
class QVBoxLayout;
class QWidget;
namespace Ui { class preferencesDialog; }

class ClassBoardSettings : public QObject
{
    Q_OBJECT
public:
    ClassBoardSettings(QDialog* dialog, Ui::preferencesDialog* ui);
    void open();
    QWidget* activeTab() const;
private:
    QVBoxLayout* page(const QString& icon, const QString& title, const QString& caption);
    void buildToolbar(QVBoxLayout* layout);
    void buildStorage(QVBoxLayout* layout);
    void refreshOrder();
    void refreshTheme();
    void updateReset();
    QDialog* mDialog;
    Ui::preferencesDialog* mUi;
    QVBoxLayout* mSidebar;
    QStackedWidget* mStack;
    QTabWidget* mPen;
    QTabWidget* mAbout;
    QList<std::function<void()>> mReset;
    QList<QToolButton*> mOrder;
    QList<QToolButton*> mNav;
    QList<QToolButton*> mThemes;
};

