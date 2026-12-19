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

#include <QWidget>
#include <QPersistentModelIndex>

class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QToolButton;
class UBDocumentTreeView;

class ClassBoardCourses : public QWidget
{
    Q_OBJECT
public:
    explicit ClassBoardCourses(QWidget* container);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void setDetail(bool detail);
    void refresh();
    void refreshFolders();
    void refreshPages();
    void showFolder(const QModelIndex& index);
    void addFolder();
    void showCollection(int section);
    void select(QListWidgetItem* item, bool menu, bool star);
    void updateSize();
    QListWidget* mCards;
    QListWidget* mFolders;
    QWidget* mFolderPanel;
    QWidget* mSortKind;
    QWidget* mSortOrder;
    QPersistentModelIndex mFolder;
    QList<QToolButton*> mFolderActions;
    QLineEdit* mSearch;
    QLabel* mTitle;
    QLabel* mEmpty;
    QPushButton* mBack;
    UBDocumentTreeView* mTree;
    QWidget* mPages;
    QWidget* mZoom;
    QList<QToolButton*> mLinks;
    QList<QPersistentModelIndex> mIndexes;
    int mSection = 0;
    bool mList = false;
};
