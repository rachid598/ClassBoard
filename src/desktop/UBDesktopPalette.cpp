/*
 * Copyright (C) 2015-2022 Département de l'Instruction Publique (DIP-SEM)
 *
 * Copyright (C) 2013 Open Education Foundation
 *
 * Copyright (C) 2010-2013 Groupement d'Intérêt Public pour
 * l'Education Numérique en Afrique (GIP ENA)
 *
 * This file is part of OpenBoard.
 *
 * OpenBoard is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License,
 * with a specific linking exception for the OpenSSL project's
 * "OpenSSL" library (or with modified versions of it that use the
 * same license as the "OpenSSL" library).
 *
 * OpenBoard is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenBoard. If not, see <http://www.gnu.org/licenses/>.
 */




#include "UBDesktopPalette.h"

#include <QtGui>

#include "frameworks/UBPlatformUtils.h"

#include "core/UBSettings.h"
#include "core/UBSetting.h"
#include "core/UBApplication.h"
#include "core/UBApplicationController.h"

#include "board/UBDrawingController.h"

#include "gui/UBMainWindow.h"

#include "classboard/ClassBoardIcons.h"
#include "classboard/ClassBoardProfile.h"
#include "classboard/ClassBoardTheme.h"

#include "core/memcheck.h"

UBDesktopPalette::UBDesktopPalette(QWidget *parent, UBRightPalette* _rightPalette)
    : UBActionPalette(Qt::TopRightCorner, parent, Qt::Vertical)
    , mShowHideAction(NULL)
    , mDisplaySelectAction(NULL)
    , rightPalette(_rightPalette)
{
    QList<QAction*> actions;

    mActionUniboard = new QAction(ClassBoardIcons::ui("board", QColor("#6651EF")), tr("Tableau"), this);
    connect(mActionUniboard, SIGNAL(triggered()), this, SIGNAL(uniboardClick()));

    // ClassBoard : bascule évidente Souris (naviguer sur Windows) / Écrire / Surligner / Gommer / Annuler
    actions << UBApplication::mainWindow->actionSelector;
    actions << UBApplication::mainWindow->actionPen;
    actions << UBApplication::mainWindow->actionMarker;
    actions << UBApplication::mainWindow->actionEraser;

    mActionUndo = new QAction(ClassBoardIcons::ui("undo"), tr("Annuler"), this);
    mActionUndo->setToolTip(tr("Annuler le dernier trait sur le bureau (Ctrl+Z)"));
    connect(mActionUndo, SIGNAL(triggered()), this, SIGNAL(undoClick()));
    actions << mActionUndo;

    if (UBPlatformUtils::hasVirtualKeyboard())
        actions << UBApplication::mainWindow->actionVirtualKeyboard;

    mActionCustomSelect = new QAction(ClassBoardIcons::ui("capture"), tr("Capture"), this);
    connect(mActionCustomSelect, SIGNAL(triggered()), this, SIGNAL(customClick()));
    actions << mActionCustomSelect;

    mDisplaySelectAction = new QAction(ClassBoardIcons::ui("trash", QColor("#E11D48")), tr("Effacer"), this);
    connect(mDisplaySelectAction, SIGNAL(triggered()), UBApplication::mainWindow->actionEraseDesktopAnnotations, SLOT(trigger()));
    actions << mDisplaySelectAction;

    QIcon showHideIcon;
    showHideIcon.addPixmap(QPixmap(":/images/toolbar/eyeOpened.png"), QIcon::Normal , QIcon::On);
    showHideIcon.addPixmap(QPixmap(":/images/toolbar/eyeClosed.png"), QIcon::Normal , QIcon::Off);
    mShowHideAction = new QAction(showHideIcon, "", this);
    mShowHideAction->setCheckable(true);

    connect(mShowHideAction, SIGNAL(triggered(bool)), this, SLOT(showHideClick(bool)));
    actions << mShowHideAction << mActionUniboard;

    setActions(actions);
    setButtonIconSize(QSize(27, 27));
    setToolButtonStyle(Qt::ToolButtonTextUnderIcon); // ClassBoard : libellés clairs en mode bureau

    adjustSizeAndPosition();

    //  This palette can be minimized
    QIcon maximizeIcon;
    maximizeIcon.addPixmap(QPixmap(":/images/toolbar/stylusTab.png"), QIcon::Normal, QIcon::On);
    mMaximizeAction = new QAction(maximizeIcon, tr("Show the stylus palette"), this);
    connect(mMaximizeAction, SIGNAL(triggered()), this, SLOT(maximizeMe()));
    connect(this, SIGNAL(maximizeStart()), this, SLOT(maximizeMe()));
    connect(this, SIGNAL(minimizeStart(eMinimizedLocation)), this, SLOT(minimizeMe(eMinimizedLocation)));
    setMinimizePermission(true);

    connect(rightPalette, SIGNAL(resized()), this, SLOT(parentResized()));
}


UBDesktopPalette::~UBDesktopPalette()
{

}


void UBDesktopPalette::adjustPosition()
{
    QPoint pos = this->pos();
    if(this->pos().y() < 30){
        pos.setY(30);
        moveInsideParent(pos);
    }
}

void UBDesktopPalette::disappearForCapture()
{
    setWindowOpacity(0.0);
    qApp->processEvents();
}


void UBDesktopPalette::appear()
{
    setWindowOpacity(1.0);
}


void UBDesktopPalette::showHideClick(bool checked)
{
    UBApplication::applicationController->mirroringEnabled(checked);
}


void UBDesktopPalette::updateShowHideState(bool pShowEnabled)
{
    mShowHideAction->setChecked(pShowEnabled);

    if (mShowHideAction->isChecked())
        mShowHideAction->setToolTip(tr("Show Board on Secondary Screen"));
    else
        mShowHideAction->setToolTip(tr("Show Desktop on Secondary Screen"));

    if (pShowEnabled)
        raise();
}


void UBDesktopPalette::setShowHideButtonVisible(bool visible)
{
    mShowHideAction->setVisible(visible);
}


void UBDesktopPalette::setDisplaySelectButtonVisible(bool visible)
{
    mDisplaySelectAction->setVisible(visible);
}

//  Called when the palette is near the border and must be minimized
void UBDesktopPalette::minimizeMe(eMinimizedLocation location)
{
    Q_UNUSED(location);
    QList<QAction*> actions;
    clearLayout();

    actions << mMaximizeAction;
    setActions(actions);
    applyAppearance();
    adjustSizeAndPosition();

#ifdef UB_REQUIRES_MASK_UPDATE
        emit refreshMask();
#endif
}

//  Called when the user wants to maximize the palette
void UBDesktopPalette::maximizeMe()
{
    QList<QAction*> actions;
    clearLayout();

    actions << UBApplication::mainWindow->actionSelector;
    actions << UBApplication::mainWindow->actionPen;
    actions << UBApplication::mainWindow->actionMarker;
    actions << UBApplication::mainWindow->actionEraser;
    if (mActionUndo)
        actions << mActionUndo;
    if (UBPlatformUtils::hasVirtualKeyboard())
        actions << UBApplication::mainWindow->actionVirtualKeyboard;

    actions << mActionCustomSelect;
    actions << mDisplaySelectAction;
    actions << mShowHideAction << mActionUniboard;

    setActions(actions);
    applyAppearance();
    adjustSizeAndPosition();

    // Notify that the maximization has been done
    emit maximized();
#ifdef UB_REQUIRES_MASK_UPDATE
        emit refreshMask();
#endif
}

// ClassBoard : garder les actions et les sous-palettes du moteur.
void UBDesktopPalette::applyAppearance()
{
    auto* w = UBApplication::mainWindow;
    const auto c = ClassBoardTheme::colors();
    w->actionSelector->setIconText(tr("Souris"));
    w->actionPen->setIconText(tr("Stylo"));
    w->actionEraser->setIconText(tr("Gomme"));
    w->actionSelector->setIcon(ClassBoardIcons::ui("selector", c.text, Qt::white));
    w->actionPen->setIcon(ClassBoardIcons::ui("pen", c.accent, Qt::white));
    w->actionMarker->setIcon(ClassBoardIcons::ui("marker", QColor("#DD7610"), Qt::white));
    w->actionEraser->setIcon(ClassBoardIcons::ui("eraser", c.danger, Qt::white));
    mActionUndo->setIcon(ClassBoardIcons::ui("undo"));
    mActionCustomSelect->setIcon(ClassBoardIcons::ui("capture"));
    const int height = qBound(34, (parentWidget()->height() - 115) / qMax(1, int(mButtons.size())), 70);
    const int icon = qMin(height - 8, 27);
    setButtonIconSize(QSize(icon, icon));
    setToolButtonStyle(ClassBoardProfile::showToolLabels() && height >= 50 ?
                       Qt::ToolButtonTextUnderIcon : Qt::ToolButtonIconOnly);
    for (auto* b : mButtons)
    {
        b->setFixedSize(80, height);
        b->setStyleSheet(QString("QToolButton { font-size: 12px; color: %1; background: transparent;"
                                 "border: none; border-radius: 14px; padding: 1px; }"
                                 "QToolButton:hover { background: %2; }"
                                 "QToolButton:checked { background: #5644DF; color: white; }")
                         .arg(c.text.name(), c.accentSoft.name()));
    }
}

void UBDesktopPalette::showEvent(QShowEvent *event)
{
    Q_UNUSED(event);
    applyAppearance();
    adjustSizeAndPosition();
    adjustPosition();
}

void UBDesktopPalette::hideEvent(QHideEvent *event)
{
    Q_UNUSED(event);
    ClassBoardIcons::applyToMainWindow(UBApplication::mainWindow);
}

QPoint UBDesktopPalette::buttonPos(QAction *action)
{
    QPoint p;

    UBActionPaletteButton* pB = mMapActionToButton[action];
    if(NULL != pB)
    {
        p = pB->pos();
    }

    return p;
}


int UBDesktopPalette::getParentRightOffset()
{
    // ClassBoard : ne pas décaler si l'ancien panneau latéral est masqué
    return (rightPalette && rightPalette->isVisible()) ? rightPalette->width() : 0;
}

void UBDesktopPalette::parentResized()
{
    QPoint p = pos();
    if (minimizedLocation() == eMinimizedLocation_Right)
    {
        p.setX(parentWidget()->width() - getParentRightOffset() -width());
    }

    moveInsideParent(p);
}
