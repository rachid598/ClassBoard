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

#include "ClassBoardBoardChrome.h"
#include "ClassBoardWorkspace.h"
#include "adaptors/UBThumbnailAdaptor.h"
#include "core/UBApplicationController.h"
#include <QListWidget>
#include <QMessageBox>
#include <QWidgetAction>

#include "ClassBoardBackgroundPopover.h"
#include "ClassBoardIcons.h"
#include "ClassBoardProfile.h"
#include "ClassBoardTheme.h"
#include "ClassBoardToolsDrawer.h"

#include "adaptors/UBExportPDF.h"
#include "board/UBBoardController.h"
#include "board/UBBoardPaletteManager.h"
#include "board/UBDrawingController.h"
#include "core/UB.h"
#include "core/UBApplication.h"
#include "core/UBPersistenceManager.h"
#include "core/UBSettings.h"
#include "document/UBDocumentProxy.h"
#include "document/UBDocumentController.h"
#include "domain/UBGraphicsScene.h"
#include "gui/UBLeftPalette.h"
#include "gui/UBMainWindow.h"

#include "tools/UBGraphicsCache.h"

#include <QColorDialog>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSlider>
#include <QEvent>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QTime>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
    const int Margin = 18;
    const int SwatchCount = 5;

    QIcon swatchIcon(const QColor& fill, bool selected, bool darkUi)
    {
        QIcon icon;
        for (int scale : {1, 2})
        {
            const int px = 32 * scale;
            QPixmap pm(px, px);
            pm.fill(Qt::transparent);

            QPainter p(&pm);
            p.setRenderHint(QPainter::Antialiasing);

            const qreal center = px / 2.0;
            if (selected)
            {
                p.setPen(QPen(darkUi ? QColor("#60A5FA") : QColor("#4F46E5"), 2.2 * scale));
                p.setBrush(Qt::NoBrush);
                p.drawEllipse(QPointF(center, center), 14.0 * scale, 14.0 * scale);
            }

            const qreal r = (selected ? 10.5 : 11.5) * scale;
            QColor opaque = fill;
            opaque.setAlpha(255);
            p.setBrush(opaque);
            const bool veryLight = opaque.lightness() > 225;
            p.setPen(veryLight ? QPen(QColor("#CBD5E1"), 1.2 * scale) : Qt::NoPen);
            p.drawEllipse(QPointF(center, center), r, r);
            p.end();

            pm.setDevicePixelRatio(scale);
            icon.addPixmap(pm);
        }
        return icon;
    }

    QIcon dotWidthIcon(int level, bool selected, bool erasing, bool darkUi)
    {
        static const qreal radii[3] = {3.2, 5.4, 8.2};
        const qreal r = radii[qBound(0, level, 2)];

        QIcon icon;
        for (int scale : {1, 2})
        {
            const int px = 30 * scale;
            QPixmap pm(px, px);
            pm.fill(Qt::transparent);

            QPainter p(&pm);
            p.setRenderHint(QPainter::Antialiasing);

            const qreal center = px / 2.0;
            if (selected)
            {
                p.setPen(Qt::NoPen);
                p.setBrush(darkUi ? QColor(96, 165, 250, 48) : QColor("#EEF2FF"));
                p.drawEllipse(QPointF(center, center), 13.5 * scale, 13.5 * scale);
            }

            const QColor ink = selected
                ? (darkUi ? QColor("#60A5FA") : QColor("#4F46E5"))
                : (darkUi ? QColor("#CBD5E1") : QColor("#475569"));

            if (erasing)
            {
                p.setPen(QPen(ink, 1.8 * scale));
                p.setBrush(selected ? QColor(ink.red(), ink.green(), ink.blue(), 45) : Qt::NoBrush);
            }
            else
            {
                p.setPen(Qt::NoPen);
                p.setBrush(ink);
            }

            p.drawEllipse(QPointF(center, center), r * scale, r * scale);
            p.end();

            pm.setDevicePixelRatio(scale);
            icon.addPixmap(pm);
        }
        return icon;
    }

    UBGraphicsCache* spotlight()
    {
        const auto scene = UBApplication::boardController->activeScene();
        return scene ? scene->activeCache() : nullptr;
    }

    QFrame* hairlineV(QWidget* parent)
    {
        QFrame* line = new QFrame(parent);
        line->setObjectName("cbDividerV");
        line->setFixedWidth(1);
        return line;
    }
}

ClassBoardBoardChrome::ClassBoardBoardChrome(QWidget* container, QObject* parent)
    : QObject(parent)
    , mContainer(container)
{
    UBMainWindow* w = UBApplication::mainWindow;

    // --- En haut à gauche : logo + nom du cours + témoin discret de sauvegarde ---
    mDocumentBar = createPill("cbDocumentBar", 22);
    {
        QHBoxLayout* row = new QHBoxLayout(mDocumentBar);
        row->setContentsMargins(8, 6, 16, 6);
        row->setSpacing(10);

        mMenuButton = new QToolButton(mDocumentBar);
        mMenuButton->setObjectName("cbLogoBtn");
        mMenuButton->setIcon(QIcon(":/images/ClassBoard.png"));
        mMenuButton->setIconSize(QSize(34, 34));
        mMenuButton->setFixedSize(55, 40);
        mMenuButton->setText(QStringLiteral("⌄"));
        mMenuButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        mMenuButton->setCursor(Qt::PointingHandCursor);
        mMenuButton->setFocusPolicy(Qt::NoFocus);
        mMenuButton->setToolTip(tr("Menu ClassBoard"));
        connect(mMenuButton, &QToolButton::clicked, this, &ClassBoardBoardChrome::showMainMenu);
        row->addWidget(mMenuButton);

        mTitleButton = new QToolButton(mDocumentBar);
        mTitleButton->setObjectName("cbTitleBtn");
        mTitleButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
        mTitleButton->setCursor(Qt::PointingHandCursor);
        mTitleButton->setFocusPolicy(Qt::NoFocus);
        mTitleButton->setToolTip(tr("Cliquer pour renommer ce cours"));
        connect(mTitleButton, &QToolButton::clicked, this, &ClassBoardBoardChrome::renameCurrentDocument);
        auto* title = new QVBoxLayout;
        title->setSpacing(1);
        title->addWidget(mTitleButton, 0, Qt::AlignLeft);
        mSaveDot = new QLabel(mDocumentBar);
        mSaveDot->setObjectName("cbSaveDot");
        mSaveDot->setMinimumWidth(132);
        title->addWidget(mSaveDot);
        row->addWidget(hairlineV(mDocumentBar));
        row->addLayout(title);
    }
    mNavigation = new ClassBoardWorkspace(mContainer);
    auto* shadow = new QGraphicsDropShadowEffect(mNavigation);
    shadow->setBlurRadius(24);
    shadow->setOffset(0, 5);
    shadow->setColor(QColor(21, 29, 65, 30));
    mNavigation->setGraphicsEffect(shadow);

    mModeBar = createPill("cbModeBar", 22);
    {
        QHBoxLayout* row = new QHBoxLayout(mModeBar);
        row->setContentsMargins(8, 6, 8, 6);
        row->setSpacing(4);

        mBackgroundsButton = new QToolButton(mModeBar);
        mBackgroundsButton->setObjectName("cbTopBtn");
        mBackgroundsButton->setText(tr("Fonds"));
        mBackgroundsButton->setCheckable(true);
        mBackgroundsButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        mBackgroundsButton->setIconSize(QSize(20, 20));
        mBackgroundsButton->setCursor(Qt::PointingHandCursor);
        mBackgroundsButton->setFocusPolicy(Qt::NoFocus);
        mBackgroundsButton->setToolTip(tr("Changer le fond de page (Blanc, Quadrillé, Seyès, Ardoise)"));
        connect(mBackgroundsButton, &QToolButton::clicked, this, &ClassBoardBoardChrome::toggleBackgroundPopover);
        row->addWidget(mBackgroundsButton);


        row->addWidget(hairlineV(mModeBar));

        mThemeButton = createIconButton(mModeBar, "moon", tr("Basculer clair / ardoise sombre"));
        connect(mThemeButton, &QToolButton::clicked, this, &ClassBoardBoardChrome::toggleDarkMode);
        row->addWidget(mThemeButton);

        mMoreButton = createIconButton(mModeBar, "settings", tr("Paramètres"));
        connect(mMoreButton, &QToolButton::clicked, w->actionPreferences, &QAction::trigger);
        row->addWidget(mMoreButton);
    }

    // --- Barre verticale moderne à droite (ou à gauche) : 6 outils essentiels ---
    mToolRail = createPill("cbToolRail", 26);
    {
        QVBoxLayout* col = new QVBoxLayout(mToolRail);
        col->setContentsMargins(8, 10, 8, 10);
        col->setSpacing(4);

        mSelectBtn = createToolRailButton(tr("Choisir"), tr("Sélectionner et déplacer un élément"));
        mPenBtn    = createToolRailButton(tr("Stylo"), tr("Écrire au stylo"));
        mMarkerBtn = createToolRailButton(tr("Surligner"), tr("Surligner un texte ou une formule"));
        mEraserBtn = createToolRailButton(tr("Gomme"), tr("Effacer au doigt ou au stylet"));
        mTextBtn   = createToolRailButton(tr("Texte"), tr("Ajouter du texte au clavier"));
        mToolsBtn  = createToolRailButton(tr("Outils"), tr("Ouvrir les outils pédagogiques (minuteur, vocabulaire, rideau…)"));

        connect(mSelectBtn, &QToolButton::clicked, this, [this]() { selectTool(UBStylusTool::Selector); });
        connect(mPenBtn,    &QToolButton::clicked, this, [this]() { selectTool(UBStylusTool::Pen); });
        connect(mMarkerBtn, &QToolButton::clicked, this, [this]() { selectTool(UBStylusTool::Marker); });
        connect(mEraserBtn, &QToolButton::clicked, this, [this]() { selectTool(UBStylusTool::Eraser); });
        connect(mTextBtn,   &QToolButton::clicked, this, [this]() { selectTool(UBStylusTool::Text); });
        connect(mToolsBtn,  &QToolButton::clicked, this, &ClassBoardBoardChrome::toggleToolsDrawer);

        mShapesBtn = createToolRailButton(tr("Formes"), tr("Insérer une forme ou tracer une ligne"));
        connect(mShapesBtn, &QToolButton::clicked, this, [this]() {
            const bool open = mToolsDrawer->isHidden() || !mToolsDrawer->shapesOnly();
            closePopovers();
            if (open)
            {
                mToolsDrawer->setShapesOnly(true);
                mToolsDrawer->show();
                mShapesBtn->setChecked(true);
                placeToolsDrawer();
            }
        });
        mUndoBtn = createIconButton(mToolRail, "undo", tr("Annuler (Ctrl+Z)"));
        mUndoBtn->setObjectName("cbMiniBtn");
        mUndoBtn->setFixedSize(32, 32);
        connect(mUndoBtn, &QToolButton::clicked, w->actionUndo, &QAction::trigger);
        connect(w->actionUndo, &QAction::changed, this, [this, w]() { mUndoBtn->setEnabled(w->actionUndo->isEnabled()); });
        mUndoBtn->setEnabled(w->actionUndo->isEnabled());

        mRedoBtn = createIconButton(mToolRail, "redo", tr("Rétablir (Ctrl+Y)"));
        mRedoBtn->setObjectName("cbMiniBtn");
        mRedoBtn->setFixedSize(32, 32);
        connect(mRedoBtn, &QToolButton::clicked, w->actionRedo, &QAction::trigger);
        connect(w->actionRedo, &QAction::changed, this, [this, w]() { mRedoBtn->setEnabled(w->actionRedo->isEnabled()); });
        mRedoBtn->setEnabled(w->actionRedo->isEnabled());

    }

    mToolPopover = createPill("cbToolPopover", 20);
    {
        QHBoxLayout* popCol = new QHBoxLayout(mToolPopover);
        popCol->setContentsMargins(12, 10, 12, 10);
        popCol->setSpacing(8);

        mColorsRow = new QWidget(mToolPopover);
        QHBoxLayout* colorLayout = new QHBoxLayout(mColorsRow);
        colorLayout->setContentsMargins(0, 0, 0, 0);
        colorLayout->setSpacing(6);
        for (int i = 0; i < SwatchCount; ++i)
        {
            QToolButton* swatch = new QToolButton(mColorsRow);
            swatch->setObjectName("cbSwatchBtn");
            swatch->setFixedSize(34, 34);
            swatch->setIconSize(QSize(32, 32));
            swatch->setCursor(Qt::PointingHandCursor);
            swatch->setFocusPolicy(Qt::NoFocus);
            connect(swatch, &QToolButton::clicked, this, [this, i]() { selectColor(i); });
            colorLayout->addWidget(swatch);
            mColorButtons << swatch;
        }
        popCol->addWidget(mColorsRow);

        mWidthsRow = new QWidget(mToolPopover);
        QHBoxLayout* widthLayout = new QHBoxLayout(mWidthsRow);
        widthLayout->setContentsMargins(0, 0, 0, 0);
        widthLayout->setSpacing(10);
        widthLayout->addStretch(1);
        for (int i = 0; i < 3; ++i)
        {
            QToolButton* wBtn = new QToolButton(mWidthsRow);
            wBtn->setObjectName("cbWidthBtn");
            wBtn->setFixedSize(32, 32);
            wBtn->setIconSize(QSize(30, 30));
            wBtn->setCursor(Qt::PointingHandCursor);
            wBtn->setFocusPolicy(Qt::NoFocus);
            connect(wBtn, &QToolButton::clicked, this, [this, i]() { selectWidth(i); });
            widthLayout->addWidget(wBtn);
            mWidthButtons << wBtn;
        }
        widthLayout->addStretch(1);
        popCol->addWidget(mWidthsRow);

        mClearPageBtn = new QPushButton(tr("Tout effacer"), mToolPopover);
        mClearPageBtn->setObjectName("cbClearBtn");
        mClearPageBtn->setCursor(Qt::PointingHandCursor);
        mClearPageBtn->setFocusPolicy(Qt::NoFocus);
        connect(mClearPageBtn, &QPushButton::clicked, this, [this, w]() {
            w->actionClearPage->trigger();
        });
        popCol->addWidget(mClearPageBtn);
        popCol->addWidget(hairlineV(mToolPopover));
        popCol->addWidget(mUndoBtn);
        popCol->addWidget(mRedoBtn);
    }

    // --- En bas à gauche : zoom et déplacement toujours accessibles au tactile ---
    mZoomBar = createPill("cbZoomBar", 20);
    {
        QHBoxLayout* row = new QHBoxLayout(mZoomBar);
        row->setContentsMargins(6, 5, 6, 5);
        row->setSpacing(2);

        mZoomOutBtn = createIconButton(mZoomBar, "zoom-out", tr("Zoom arrière (réduire le document)"));
        mZoomOutBtn->setFixedSize(36, 36);
        connect(mZoomOutBtn, &QToolButton::clicked, this, []() { UBApplication::boardController->zoomOut(); });
        row->addWidget(mZoomOutBtn);

        mZoomLabel = new QLabel(mZoomBar);
        mZoomLabel->setObjectName("cbCounter");
        mZoomLabel->setAlignment(Qt::AlignCenter);
        mZoomLabel->setMinimumWidth(48);
        row->addWidget(mZoomLabel);

        mZoomInBtn = createIconButton(mZoomBar, "zoom-in", tr("Zoom avant (agrandir le document)"));
        mZoomInBtn->setFixedSize(36, 36);
        connect(mZoomInBtn, &QToolButton::clicked, this, []() { UBApplication::boardController->zoomIn(); });
        row->addWidget(mZoomInBtn);

        mFitBtn = createIconButton(mZoomBar, "fit", tr("Ajuster à 100 %"));
        mFitBtn->setFixedSize(36, 36);
        connect(mFitBtn, &QToolButton::clicked, this, []() {
            UBApplication::boardController->zoomRestore();
            UBApplication::boardController->centerRestore();
        });
        row->addWidget(mFitBtn);

        row->addWidget(hairlineV(mZoomBar));

        mHandBtn = createIconButton(mZoomBar, "hand", tr("Déplacer la page (main)"));
        mHandBtn->setCheckable(true);
        mHandBtn->setFixedSize(36, 36);
        connect(mHandBtn, &QToolButton::clicked, this, [this]() { selectTool(UBStylusTool::Hand); });
        row->addWidget(mHandBtn);
    }

    // --- En bas à droite : pagination compacte (< 1 / 1 > + Page) ---------------
    mPageBar = createPill("cbPageBar", 20);
    {
        QHBoxLayout* row = new QHBoxLayout(mPageBar);
        row->setContentsMargins(6, 5, 6, 5);
        row->setSpacing(2);

        mPrevPageBtn = createIconButton(mPageBar, "previous", tr("Page précédente"));
        mPrevPageBtn->setFixedSize(36, 36);
        connect(mPrevPageBtn, &QToolButton::clicked, w->actionBack, &QAction::trigger);
        connect(w->actionBack, &QAction::changed, this, [this, w]() { mPrevPageBtn->setEnabled(w->actionBack->isEnabled()); });
        mPrevPageBtn->setEnabled(w->actionBack->isEnabled());
        row->addWidget(mPrevPageBtn);

        mPageLabelBtn = new QToolButton(mPageBar);
        mPageLabelBtn->setObjectName("cbPageCountBtn");
        mPageLabelBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
        mPageLabelBtn->setCursor(Qt::PointingHandCursor);
        mPageLabelBtn->setFocusPolicy(Qt::NoFocus);
        mPageLabelBtn->setToolTip(tr("Afficher / masquer les miniatures de pages"));
        mPageLabelBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        connect(mPageLabelBtn, &QToolButton::clicked, this, &ClassBoardBoardChrome::showPages);
        row->addWidget(mPageLabelBtn);

        mNextPageBtn = createIconButton(mPageBar, "next", tr("Page suivante"));
        mNextPageBtn->setFixedSize(36, 36);
        connect(mNextPageBtn, &QToolButton::clicked, w->actionForward, &QAction::trigger);
        connect(w->actionForward, &QAction::changed, this, [this, w]() { mNextPageBtn->setEnabled(w->actionForward->isEnabled()); });
        mNextPageBtn->setEnabled(w->actionForward->isEnabled());
        row->addWidget(mNextPageBtn);

        row->addSpacing(4);

        mNewPageBtn = new QToolButton(mPageBar);
        mNewPageBtn->setObjectName("cbNewPageBtn");
        mNewPageBtn->setText(tr("+ Page"));
        mNewPageBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
        mNewPageBtn->setCursor(Qt::PointingHandCursor);
        mNewPageBtn->setFocusPolicy(Qt::NoFocus);
        mNewPageBtn->setToolTip(tr("Ajouter une nouvelle page"));
        connect(mNewPageBtn, &QToolButton::clicked, w->actionNewPage, &QAction::trigger);
        row->addWidget(mNewPageBtn);
    }

    // --- Popover moderne des fonds + Tiroir Outils pédagogiques -----------------
    mBackgroundPopover = new ClassBoardBackgroundPopover(mContainer);
    mBackgroundPopover->hide();
    connect(mBackgroundPopover, &ClassBoardBackgroundPopover::backgroundChosen, this, [this]() {
        mBackgroundsButton->setChecked(false);
        refreshColorSwatches();
    });

    mToolsDrawer = new ClassBoardToolsDrawer(mContainer);
    mToolsDrawer->hide();
    connect(mToolsDrawer, &ClassBoardToolsDrawer::closed, this, [this]() {
        mToolsBtn->setChecked(false);
        mShapesBtn->setChecked(false);
    });

    buildSpotlightBar();
    connect(UBApplication::boardController, &UBBoardController::activeSceneChanged,
            this, &ClassBoardBoardChrome::refreshSpotlight);

    // Garder tous les raccourcis clavier d'OpenBoard actifs (Ctrl+Z, flèches...)
    w->addActions(w->boardToolBar->actions());

    connect(UBApplication::boardController, &UBBoardController::activeSceneChanged, this, &ClassBoardBoardChrome::refreshDocumentInfo);
    connect(UBApplication::boardController, &UBBoardController::activeSceneChanged, this, &ClassBoardBoardChrome::refreshColorSwatches);
    connect(UBApplication::boardController, &UBBoardController::backgroundChanged, this, &ClassBoardBoardChrome::refreshColorSwatches);
    connect(UBApplication::boardController, &UBBoardController::zoomChanged, this, &ClassBoardBoardChrome::refreshZoom);
    connect(UBDrawingController::drawingController(), &UBDrawingController::stylusToolChanged, this, &ClassBoardBoardChrome::stylusToolChanged);
    connect(UBDrawingController::drawingController(), &UBDrawingController::colorIndexChanged, this, &ClassBoardBoardChrome::refreshColorSwatches);
    connect(UBDrawingController::drawingController(), &UBDrawingController::colorPaletteChanged, this, &ClassBoardBoardChrome::refreshColorSwatches);
    connect(UBDrawingController::drawingController(), &UBDrawingController::lineWidthIndexChanged, this, &ClassBoardBoardChrome::refreshWidthSelection);

    QTimer* refresh = new QTimer(this);
    connect(refresh, &QTimer::timeout, this, &ClassBoardBoardChrome::refreshDocumentInfo);
    refresh->start(1000);

    applyStyles();
    rebuildToolIcons();
    refreshDocumentInfo();
    refreshZoom();
    stylusToolChanged(UBDrawingController::drawingController()->stylusTool());
}

void ClassBoardBoardChrome::buildSpotlightBar()
{
    mSpotlightBar = createPill("cbSpotlightBar");
    mSpotlightBar->hide();
    auto* row = new QHBoxLayout(mSpotlightBar);
    row->setContentsMargins(10, 6, 10, 6);
    row->setSpacing(6);

    mSpotlightColor = createIconButton(mSpotlightBar, "spotlight", tr("Couleur et opacité du masque"));
    mSpotlightColor->setIconSize(QSize(32, 32));
    row->addWidget(mSpotlightColor);
    connect(mSpotlightColor, &QToolButton::clicked, this, [this]() {
        auto scene = UBApplication::boardController->activeScene();
        if (!scene || !scene->activeCache())
            return;
        const QColor color = QColorDialog::getColor(scene->activeCache()->maskColor(), mContainer,
            tr("Couleur du projecteur"), QColorDialog::ShowAlphaChannel);
        if (color.isValid() && scene->activeCache())
        {
            scene->activeCache()->setMaskColor(color);
            scene->setModified(true);
            refreshSpotlight();
        }
    });

    mSpotlightSize = new QSlider(Qt::Horizontal, mSpotlightBar);
    mSpotlightSize->setRange(50, 200);
    mSpotlightSize->setFixedWidth(126);
    mSpotlightSize->setAccessibleName(tr("Taille de la zone éclairée"));
    row->addWidget(mSpotlightSize);
    connect(mSpotlightSize, &QSlider::valueChanged, this, [](int size) {
        if (auto* cache = spotlight())
        {
            cache->setShapeWidth(size);
            UBApplication::boardController->activeScene()->setModified(true);
        }
    });

    auto button = [this, row](const QString& text, const QString& tip) {
        auto* b = new QToolButton(mSpotlightBar);
        b->setObjectName("cbTopBtn");
        b->setText(text);
        b->setToolTip(tip);
        b->setCheckable(true);
        row->addWidget(b);
        return b;
    };
    mSpotlightSquare = button(tr("Carré"), tr("Passer du cercle au carré"));
    connect(mSpotlightSquare, &QToolButton::clicked, this, [](bool square) {
        if (auto* cache = spotlight())
        {
            cache->setMaskShape(square ? eMaskShap_Rectangle : eMaskShape_Circle);
            UBApplication::boardController->activeScene()->setModified(true);
        }
    });
    mSpotlightPin = button(tr("Fixer"), tr("Garder la zone éclairée en relevant le stylet"));
    connect(mSpotlightPin, &QToolButton::clicked, this, [](bool pinned) {
        if (auto* cache = spotlight())
            cache->setPinned(pinned);
    });
    row->addWidget(hairlineV(mSpotlightBar));
    auto* close = button(tr("Fermer le projecteur"), tr("Retour au tableau (Échap)"));
    close->setObjectName("cbBureauBtn");
    close->setCheckable(false);
    connect(close, &QToolButton::clicked, this, []() {
        if (auto scene = UBApplication::boardController->activeScene())
            scene->closeCache();
    });
    auto* escape = new QShortcut(QKeySequence(Qt::Key_Escape), mSpotlightBar);
    connect(escape, &QShortcut::activated, close, &QToolButton::click);
}

void ClassBoardBoardChrome::refreshSpotlight()
{
    auto* cache = mVisible ? spotlight() : nullptr;
    // À la réouverture d’une page masquée, le premier geste déplace la zone éclairée.
    if (cache && mSpotlightBar->isHidden())
        UBDrawingController::drawingController()->setStylusTool(UBStylusTool::Selector);
    mSpotlightBar->setVisible(cache != nullptr);
    if (!cache)
        return;

    const QSignalBlocker block(mSpotlightSize);
    mSpotlightSize->setValue(cache->shapeWidth());
    mSpotlightColor->setIcon(swatchIcon(cache->maskColor(), false, ClassBoardTheme::isDark()));
    mSpotlightSquare->setChecked(cache->maskshape() == eMaskShap_Rectangle);
    mSpotlightPin->setChecked(cache->isPinned());
    mSpotlightBar->adjustSize();
    mSpotlightBar->move(mArea.center().x() - mSpotlightBar->width() / 2,
                        mModeBar->geometry().bottom() + 12);
    mSpotlightBar->raise();
}

QFrame* ClassBoardBoardChrome::createPill(const QString& name, int radius)
{
    Q_UNUSED(radius);
    QFrame* pill = new QFrame(mContainer);
    pill->setObjectName(name);

    QGraphicsDropShadowEffect* shadow = new QGraphicsDropShadowEffect(pill);
    shadow->setBlurRadius(28);
    shadow->setOffset(0, 6);
    shadow->setColor(QColor(15, 23, 42, ClassBoardTheme::isDark() ? 115 : 30));
    pill->setGraphicsEffect(shadow);

    return pill;
}

QToolButton* ClassBoardBoardChrome::createToolRailButton(const QString& label, const QString& tooltip)
{
    QToolButton* btn = new QToolButton(mToolRail);
    btn->setObjectName("cbRailBtn");
    btn->setCheckable(true);
    btn->setText(label);
    btn->setToolTip(tooltip);
    btn->setAccessibleName(label);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFocusPolicy(Qt::NoFocus);
    btn->setToolButtonStyle(ClassBoardProfile::showToolLabels() ? Qt::ToolButtonTextUnderIcon : Qt::ToolButtonIconOnly);
    return btn;
}

QToolButton* ClassBoardBoardChrome::createIconButton(QWidget* parent, const QString& iconName, const QString& tooltip)
{
    QToolButton* btn = new QToolButton(parent);
    btn->setObjectName("cbIconBtn");
    btn->setIcon(ClassBoardIcons::icon(iconName, ClassBoardIcons::Style::Toolbar));
    btn->setIconSize(QSize(20, 20));
    btn->setFixedSize(38, 38);
    btn->setToolTip(tooltip);
    btn->setAccessibleName(tooltip);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFocusPolicy(Qt::NoFocus);
    return btn;
}

void ClassBoardBoardChrome::applyStyles()
{
    const ClassBoardTheme::Colors c = ClassBoardTheme::colors();
    const bool dark = ClassBoardTheme::isDark();
    const QString surface = ClassBoardTheme::colorName(c.surface);
    const QString border = ClassBoardTheme::colorName(c.border);
    const QString text = ClassBoardTheme::colorName(c.text);
    const QString muted = ClassBoardTheme::colorName(c.textSecondary);
    const QString hover = ClassBoardTheme::colorName(c.surfaceAlt);
    const QString accent = ClassBoardTheme::colorName(c.accent);
    const QString accentSoft = ClassBoardTheme::colorName(c.accentSoft);
    const QString primaryBg = QStringLiteral("#5644DF");
    const QString primaryHover = dark ? QStringLiteral("#2563EB") : QStringLiteral("#4338CA");
    const QString clearBg = dark ? QStringLiteral("rgba(251, 113, 133, 36)") : QStringLiteral("#FFF1F2");
    const QString clearFg = dark ? QStringLiteral("#FDA4AF") : QStringLiteral("#E11D48");

    const QString sharedPill = QStringLiteral(R"(
        QFrame#cbDocumentBar, QFrame#cbModeBar, QFrame#cbPageBar, QFrame#cbZoomBar {
            background: %1; border: 1px solid %2; border-radius: 22px;
        }
        QFrame#cbToolRail {
            background: %1; border: 1px solid %2; border-radius: 23px;
        }
        QFrame#cbSpotlightBar, QFrame#cbToolPopover {
            background: %1; border: 1px solid %2; border-radius: 20px;
        }
        QLabel { background: transparent; color: %3; }
        QLabel#cbTitle { font-size: 14px; font-weight: 700; color: %3; }
        QLabel#cbSaveDot { font-size: 11px; color: %4; }
        QLabel#cbCounter { font-size: 13px; font-weight: 700; color: %3; }
        QFrame#cbDividerH { background: %2; min-height: 1px; max-height: 1px; margin: 2px 6px; }
        QFrame#cbDividerV { background: %2; min-width: 1px; max-width: 1px; margin: 6px 4px; }

        QToolButton#cbLogoBtn {
            background: transparent; border: none; border-radius: 12px; padding: 2px;
        }
        QToolButton#cbLogoBtn:hover { background: %5; }

        QToolButton#cbTitleBtn {
            background: transparent; border: none; border-radius: 12px; color: %3;
            font-size: 14px; font-weight: 700; padding: 0px;
        }
        QToolButton#cbTitleBtn:hover { background: %5; }

        QToolButton#cbTopBtn {
            background: transparent; border: none; border-radius: 14px; color: %3;
            font-size: 13px; font-weight: 600; padding: 8px 12px; min-height: 22px;
        }
        QToolButton#cbTopBtn:hover { background: %5; }
        QToolButton#cbTopBtn:checked { background: %7; color: %6; }

        QToolButton#cbBureauBtn {
            background: %8; border: none; border-radius: 16px; color: #FFFFFF;
            font-size: 13px; font-weight: 700; padding: 8px 16px; min-height: 22px;
        }
        QToolButton#cbBureauBtn:hover { background: %9; }

        QToolButton#cbIconBtn, QToolButton#cbMiniBtn {
            background: transparent; border: none; border-radius: 14px; color: %3;
        }
        QToolButton#cbIconBtn:hover, QToolButton#cbMiniBtn:hover { background: %5; }
        QToolButton#cbIconBtn:checked { background: %7; color: %6; }
        QToolButton#cbIconBtn:disabled, QToolButton#cbMiniBtn:disabled { color: %4; }

        QToolButton#cbRailBtn {
            background: transparent; border: none; border-radius: 16px; color: %3;
            font-size: 11px; font-weight: 700; padding: 6px 4px;
        }
        QToolButton#cbRailBtn:hover { background: %5; }
        QToolButton#cbRailBtn:checked { background: %8; color: white; }

        QToolButton#cbSwatchBtn, QToolButton#cbWidthBtn {
            background: transparent; border: none; border-radius: 16px; padding: 0;
        }
        QToolButton#cbSwatchBtn:hover, QToolButton#cbWidthBtn:hover { background: %5; }

        QPushButton#cbClearBtn {
            background: %10; color: %11; border: none; border-radius: 12px;
            font-size: 12px; font-weight: 700; padding: 7px 14px; min-height: 28px;
        }
        QPushButton#cbClearBtn:hover { background: %11; color: #FFFFFF; }

        QToolButton#cbPageCountBtn {
            background: transparent; border: none; border-radius: 12px; color: %3;
            font-size: 13px; font-weight: 700; padding: 6px 10px; min-width: 52px;
        }
        QToolButton#cbPageCountBtn:hover { background: %5; }

        QToolButton#cbNewPageBtn {
            background: %8; border: none; border-radius: 12px; color: white;
            font-size: 13px; font-weight: 700; padding: 8px 14px;
        }
        QToolButton#cbNewPageBtn:hover { background: %8; color: #FFFFFF; }
    )").arg(surface, border, text, muted, hover, accent, accentSoft, primaryBg, primaryHover)
       .arg(clearBg, clearFg);

    for (QFrame* pill : {mDocumentBar, mModeBar, mToolRail, mToolPopover, mZoomBar, mPageBar, mSpotlightBar})
    {
        pill->setStyleSheet(sharedPill);
        if (auto* shadow = qobject_cast<QGraphicsDropShadowEffect*>(pill->graphicsEffect()))
            shadow->setColor(QColor(15, 23, 42, dark ? 115 : 30));
    }

    if (mBackgroundPopover)
        mBackgroundPopover->applyTheme();
    if (mToolsDrawer)
        mToolsDrawer->applyTheme();
}

void ClassBoardBoardChrome::rebuildToolIcons()
{
    const bool dark = ClassBoardTheme::isDark();
    const bool showLabels = ClassBoardProfile::showToolLabels();
    const int scalePct = ClassBoardProfile::toolbarScale();
    const int btnW = qBound(68, qRound(79 * scalePct / 125.0), 96);
    const int btnH = qMin(mRailHeight > 0 ? mRailHeight : 90, showLabels ? btnW - 5 : btnW - 14);
    const bool captions = showLabels && btnH >= 48;
    const int iconPx = qMin(qRound(27 * scalePct / 125.0), btnH - (captions ? 24 : 6));
    const auto c = ClassBoardTheme::colors();
    const QHash<QString, QToolButton*> buttons = {{"selector", mSelectBtn}, {"pen", mPenBtn},
        {"marker", mMarkerBtn}, {"eraser", mEraserBtn}, {"text", mTextBtn},
        {"shapes", mShapesBtn}, {"tools", mToolsBtn}};
    const QHash<QString, QColor> colors = {{"pen", QColor("#2860F0")}, {"marker", QColor("#B85204")},
        {"eraser", QColor("#E11D48")}, {"shapes", QColor("#008675")}, {"tools", QColor("#6250E8")}};
    const bool colored = ClassBoardProfile::coloredTools();
    for (const auto& key : ClassBoardProfile::toolOrder())
    {
        auto* b = buttons.value(key);
        if (!b)
            continue;
        mToolRail->layout()->removeWidget(b);
        mToolRail->layout()->addWidget(b);
        QColor fg = c.text;
        if (colored && colors.contains(key))
            fg = dark ? colors.value(key).lighter(165) : colors.value(key);
        b->setIcon(ClassBoardIcons::ui(key, fg, Qt::white));
        b->setIconSize(QSize(iconPx, iconPx));
        b->setFixedSize(btnW, btnH);
        b->setToolButtonStyle(captions ? Qt::ToolButtonTextUnderIcon : Qt::ToolButtonIconOnly);
    }
    mNavigation->refresh(UBApplicationController::Board, mCompact);
    mPageLabelBtn->setIcon(ClassBoardIcons::ui("pages"));
    mBackgroundsButton->setIcon(ClassBoardIcons::ui("backgrounds"));

    mThemeButton->setIcon(ClassBoardIcons::ui(dark ? "sun" : "moon"));
    mThemeButton->setToolTip(dark ? tr("Passer en fond clair") : tr("Passer en mode ardoise sombre"));
    mMoreButton->setIcon(ClassBoardIcons::ui("settings"));
    mUndoBtn->setIcon(ClassBoardIcons::ui("undo"));
    mRedoBtn->setIcon(ClassBoardIcons::ui("redo"));
    mZoomOutBtn->setIcon(ClassBoardIcons::ui("minus"));
    mZoomInBtn->setIcon(ClassBoardIcons::ui("plus"));
    mFitBtn->setIcon(ClassBoardIcons::ui("fit"));
    mHandBtn->setIcon(ClassBoardIcons::ui("hand"));
    mPrevPageBtn->setIcon(ClassBoardIcons::ui("previous"));
    mNextPageBtn->setIcon(ClassBoardIcons::ui("next"));

    refreshColorSwatches();
    refreshWidthSelection();
}

void ClassBoardBoardChrome::setInkAnchor(QWidget* anchor)
{
    Q_UNUSED(anchor);
}

bool ClassBoardBoardChrome::eventFilter(QObject* watched, QEvent* event)
{
    return QObject::eventFilter(watched, event);
}

void ClassBoardBoardChrome::place(const QRect& area)
{
    mArea = area;
    if (!mArea.isValid())
        return;

    const int cap = qBound(32, (area.height() - 230) / 7, 90);
    if (mCompact != (area.width() < 1120) || mRailHeight != cap)
    {
        mCompact = area.width() < 1120;
        mRailHeight = cap;
        rebuildToolIcons();
    }
    const bool title = area.width() >= 900 && ClassBoardProfile::showTitle();
    mTitleButton->setVisible(title);
    mSaveDot->setVisible(title);
    mBackgroundsButton->setToolButtonStyle(area.width() < 760 ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextBesideIcon);
    for (QFrame* pill : {mDocumentBar, mModeBar, mToolRail, mToolPopover, mZoomBar, mPageBar})
        pill->adjustSize();
    mNavigation->move(area.center().x() - mNavigation->width() / 2, area.top() + Margin);

    mDocumentBar->move(area.left() + Margin, area.top() + Margin);
    mModeBar->move(area.right() - Margin - mModeBar->width(), area.top() + Margin);
    mZoomBar->move(area.left() + Margin, area.bottom() - Margin - mZoomBar->height());
    mPageBar->move(area.right() - Margin - mPageBar->width(), area.bottom() - Margin - mPageBar->height());

    // Barre verticale à droite par défaut (ou à gauche si choisi dans le profil)
    const bool onLeft = ClassBoardProfile::toolbarSide() == ClassBoardProfile::ToolbarSide::Left;
    const int railX = onLeft ? (area.left() + Margin) : (area.right() - Margin - mToolRail->width());
    const int minRailY = mModeBar->geometry().bottom() + 12;
    const int maxRailY = mPageBar->geometry().top() - 12 - mToolRail->height();
    const int centeredY = area.top() + (area.height() - mToolRail->height()) / 2;
    const int railY = qBound(minRailY, centeredY, qMax(minRailY, maxRailY));
    mToolRail->move(railX, railY);

    placeToolPopover();
    refreshSpotlight();
    placeBackgroundPopover();
    placeToolsDrawer();
    raiseAll();
}

void ClassBoardBoardChrome::placeToolPopover()
{
    if (!mToolPopover || !mToolRail)
        return;

    mToolPopover->adjustSize();
    const int x = mArea.center().x() - mToolPopover->width() / 2;
    const bool overlap = x < mZoomBar->geometry().right() + 10 ||
            x + mToolPopover->width() > mPageBar->x() - 10;
    const int y = overlap ? mPageBar->y() - 10 : mArea.bottom() - Margin;
    mToolPopover->move(x, y - mToolPopover->height());
    mToolPopover->raise();
}

void ClassBoardBoardChrome::placeBackgroundPopover()
{
    if (!mBackgroundPopover || !mModeBar)
        return;

    mBackgroundPopover->adjustSize();
    const int maxX = mToolRail ? (mToolRail->geometry().left() - 12 - mBackgroundPopover->width())
                               : (mArea.right() - Margin - mBackgroundPopover->width());
    const int x = qBound(mArea.left() + Margin, mModeBar->geometry().left(), qMax(mArea.left() + Margin, maxX));
    const int y = mModeBar->geometry().bottom() + 10;
    mBackgroundPopover->move(x, y);
    mBackgroundPopover->raise();
}

void ClassBoardBoardChrome::placeToolsDrawer()
{
    if (!mToolsDrawer || !mToolRail)
        return;

    const int maxH = qMax(320, mArea.height() - TopReservedHeight - Margin * 2 - 24);
    mToolsDrawer->setFixedHeight(qMin(540, maxH));

    const bool onLeft = ClassBoardProfile::toolbarSide() == ClassBoardProfile::ToolbarSide::Left;
    const int x = onLeft
        ? (mToolRail->geometry().right() + 14)
        : (mToolRail->geometry().left() - 14 - mToolsDrawer->width());
    int y = mToolRail->geometry().bottom() - mToolsDrawer->height();
    y = qBound(mArea.top() + TopReservedHeight, y,
               qMax(mArea.top() + TopReservedHeight, mArea.bottom() - Margin - mToolsDrawer->height()));

    mToolsDrawer->move(x, y);
    mToolsDrawer->raise();
}

QRect ClassBoardBoardChrome::leftFreeArea() const
{
    const int top = mArea.top() + TopReservedHeight;
    const int bottom = mArea.bottom() - Margin;
    return QRect(mArea.left(), top, mArea.width(), qMax(0, bottom - top));
}

void ClassBoardBoardChrome::setVisible(bool visible)
{
    mVisible = visible;
    refreshSpotlight();
    mNavigation->setVisible(visible);
    if (visible)
        mNavigation->refresh(UBApplicationController::Board, mCompact);

    for (QFrame* pill : {mDocumentBar, mModeBar, mToolRail, mZoomBar, mPageBar})
        pill->setVisible(visible);

    if (!visible)
    {
        closePopovers();
        mToolPopover->hide();
    }
    else
    {
        refreshZoom();
        stylusToolChanged(UBDrawingController::drawingController()->stylusTool());
    }
}

void ClassBoardBoardChrome::reloadFromProfile()
{
    ClassBoardTheme::apply();
    ClassBoardIcons::applyToMainWindow(UBApplication::mainWindow);
    applyStyles();
    rebuildToolIcons();
    if (mToolsDrawer)
        mToolsDrawer->reloadForProfile();
    emit profileChanged();
    if (mArea.isValid())
        place(mArea);
}

void ClassBoardBoardChrome::raiseAll()
{
    mNavigation->raise();
    for (QFrame* pill : {mDocumentBar, mModeBar, mToolRail, mZoomBar, mPageBar, mToolPopover})
        pill->raise();
    if (mBackgroundPopover && mBackgroundPopover->isVisible())
        mBackgroundPopover->raise();
    if (mToolsDrawer && mToolsDrawer->isVisible())
        mToolsDrawer->raise();
}

void ClassBoardBoardChrome::closePopovers()
{
    if (mBackgroundPopover)
        mBackgroundPopover->hide();
    if (mBackgroundsButton)
        mBackgroundsButton->setChecked(false);
    if (mToolsDrawer)
        mToolsDrawer->hide();
    if (mToolsBtn)
        mToolsBtn->setChecked(false);
    mShapesBtn->setChecked(false);
}

void ClassBoardBoardChrome::refreshDocumentInfo()
{
    UBBoardController* board = UBApplication::boardController;
    if (!board || !board->selectedDocument())
        return;

    const QString name = board->selectedDocument()->name();
    if (board->selectedDocument()->persistencePath() != mDocumentPath)
    {
        mDocumentPath = board->selectedDocument()->persistencePath();
        mSaveDot->setText(tr("●  Stockage local"));
    }
    const QString display = mTitleButton->fontMetrics().elidedText(
        name.isEmpty() ? tr("Nouveau cours") : name, Qt::ElideRight, 163);
    if (mTitleButton->text() != display)
    {
        mTitleButton->setText(display);
        mDocumentBar->adjustSize();
    }

    const int count = qMax(1, board->selectedDocument()->pageCount());
    const QString pages = QString("%1 / %2").arg(board->activeSceneIndex() + 1).arg(count);
    if (mPageLabelBtn->text() != pages)
    {
        mPageLabelBtn->setText(pages);
        if (mArea.isValid())
            place(mArea);
    }
}

void ClassBoardBoardChrome::markSaved()
{
    mSaveDot->setText(tr("✓  Enregistré à %1").arg(QTime::currentTime().toString("HH:mm")));
    mDocumentBar->adjustSize();
    mSaveDot->setToolTip(tr("Enregistré automatiquement · %1").arg(QTime::currentTime().toString("HH:mm")));
}

void ClassBoardBoardChrome::refreshZoom()
{
    const qreal zoom = UBApplication::boardController ? UBApplication::boardController->currentZoom() : 1.0;
    const int pct = qRound(zoom * 100);
    mZoomLabel->setText(QString("%1 %").arg(pct));
    mZoomBar->setVisible(mVisible);
    if (mZoomBar->isVisible() && mArea.isValid())
    {
        mZoomBar->adjustSize();
        mZoomBar->move(mArea.left() + Margin, mArea.bottom() - Margin - mZoomBar->height());
    }
}

void ClassBoardBoardChrome::selectTool(int tool)
{
    closePopovers();
    stylusToolChanged(tool);
    UBDrawingController::drawingController()->setStylusTool(tool);
}

void ClassBoardBoardChrome::stylusToolChanged(int tool)
{
    mCurrentTool = tool;

    mSelectBtn->setChecked(tool == UBStylusTool::Selector);
    mPenBtn->setChecked(tool == UBStylusTool::Pen || tool == UBStylusTool::Line);
    mMarkerBtn->setChecked(tool == UBStylusTool::Marker);
    mEraserBtn->setChecked(tool == UBStylusTool::Eraser);
    mTextBtn->setChecked(tool == UBStylusTool::Text);
    if (mHandBtn)
        mHandBtn->setChecked(tool == UBStylusTool::Hand);

    const bool drawing = (tool == UBStylusTool::Pen || tool == UBStylusTool::Marker || tool == UBStylusTool::Line);
    const bool erasing = (tool == UBStylusTool::Eraser);

    mColorsRow->setVisible(drawing);
    mWidthsRow->setVisible(drawing || erasing);
    mClearPageBtn->setVisible(erasing);

    refreshColorSwatches();
    refreshWidthSelection();

    mToolPopover->setVisible(mVisible);
    if (mToolPopover->isVisible())
        placeToolPopover();
}

void ClassBoardBoardChrome::refreshColorSwatches()
{
    const bool darkScene = UBApplication::boardController && UBApplication::boardController->activeScene()
                           && UBApplication::boardController->activeScene()->isDarkBackground();
    const bool isMarker = (mCurrentTool == UBStylusTool::Marker);
    const QList<QColor> colors = isMarker
        ? UBSettings::settings()->markerColors(darkScene)
        : UBSettings::settings()->penColors(darkScene);
    const int activeIdx = isMarker
        ? UBSettings::settings()->markerColorIndex()
        : UBSettings::settings()->penColorIndex();
    const bool darkUi = ClassBoardTheme::isDark();

    for (int i = 0; i < mColorButtons.size(); ++i)
    {
        QToolButton* btn = mColorButtons.at(i);
        if (i < colors.size())
        {
            btn->setVisible(true);
            btn->setIcon(swatchIcon(colors.at(i), i == activeIdx, darkUi));
        }
        else
        {
            btn->setVisible(false);
        }
    }
}

void ClassBoardBoardChrome::refreshWidthSelection()
{
    const bool erasing = (mCurrentTool == UBStylusTool::Eraser);
    const int activeIdx = erasing
        ? UBSettings::settings()->eraserWidthIndex()
        : UBDrawingController::drawingController()->currentToolWidthIndex();
    const bool darkUi = ClassBoardTheme::isDark();

    for (int i = 0; i < mWidthButtons.size(); ++i)
        mWidthButtons.at(i)->setIcon(dotWidthIcon(i, i == activeIdx, erasing, darkUi));
}

void ClassBoardBoardChrome::selectColor(int index)
{
    if (UBApplication::boardController)
        UBApplication::boardController->setColorIndex(index);
    refreshColorSwatches();
}

void ClassBoardBoardChrome::selectWidth(int index)
{
    if (mCurrentTool == UBStylusTool::Eraser)
        UBDrawingController::drawingController()->setEraserWidthIndex(index);
    else
        UBDrawingController::drawingController()->setLineWidthIndex(index);
    refreshWidthSelection();
}

void ClassBoardBoardChrome::toggleBackgroundPopover()
{
    const bool open = mBackgroundPopover->isHidden();
    closePopovers();
    if (open)
    {
        mBackgroundPopover->syncSelection();
        mBackgroundPopover->show();
        mBackgroundsButton->setChecked(true);
        placeBackgroundPopover();
    }
}

void ClassBoardBoardChrome::toggleToolsDrawer()
{
    const bool open = mToolsDrawer->isHidden() || mToolsDrawer->shapesOnly();
    closePopovers();
    if (open)
    {
        mToolsDrawer->setShapesOnly(false);
        mToolsDrawer->show();
        mToolsBtn->setChecked(true);
        placeToolsDrawer();
    }
}

void ClassBoardBoardChrome::toggleDarkMode()
{
    closePopovers();
    const bool nextDark = !ClassBoardTheme::isDark();
    ClassBoardProfile::setTheme(nextDark ? ClassBoardProfile::Theme::Dark : ClassBoardProfile::Theme::Light);

    // Basculer aussi le fond de page courant (blanc <-> ardoise) en gardant le motif (uni/quadrillé/Seyès)
    if (UBApplication::boardController && UBApplication::boardController->activeScene())
    {
        const UBPageBackground kind = UBApplication::boardController->activeScene()->pageBackground();
        UBApplication::boardController->changeBackground(nextDark, kind);
    }

    reloadFromProfile();
}

void ClassBoardBoardChrome::renameCurrentDocument()
{
    closePopovers();
    UBBoardController* board = UBApplication::boardController;
    if (!board || !board->selectedDocument())
        return;

    auto* tree = UBPersistenceManager::persistenceManager()->mDocumentTreeStructureModel;
    renameDocument(tree->indexForProxy(board->selectedDocument()));
}

void ClassBoardBoardChrome::renameDocument(const QModelIndex& source)
{
    auto* tree = UBPersistenceManager::persistenceManager()->mDocumentTreeStructureModel;
    const QPersistentModelIndex index(source);
    if (!index.isValid() || !tree->isDocument(index) || !tree->isOkToRename(index))
        return;
    auto doc = tree->proxyForIndex(index);
    if (!doc)
        return;

    bool ok = false;
    const QString name = QInputDialog::getText(
        UBApplication::mainWindow,
        tr("Renommer ce cours"),
        tr("Nom du cours (ex. Anglais 4e B — Unit 3) :"),
        QLineEdit::Normal,
        doc->name(),
        &ok).trimmed();

    if (!ok || name.isEmpty() || name == doc->name())
        return;

    if (!index.isValid() || !tree->isOkToRename(index) || name.contains("+!##s"))
    {
        QMessageBox::warning(mContainer, tr("Renommer ce cours"), tr("Ce nom de cours ne peut pas être utilisé."));
        return;
    }
    const auto unique = tree->adjustNameForParentIndex(name, index.parent());
    if (tree->setData(index, unique, Qt::EditRole))
        emit tree->dataChanged(index, index);
    refreshDocumentInfo();
}

void ClassBoardBoardChrome::exportCurrentDocumentPdf()
{
    closePopovers();
    UBBoardController* board = UBApplication::boardController;
    if (!board || !board->selectedDocument())
        return;

    board->persistCurrentScene(false, true);
    UBExportPDF exporter;
    exporter.persist(board->selectedDocument());
}

void ClassBoardBoardChrome::showMainMenu()
{
    closePopovers();

    QMenu menu(mContainer);
    ClassBoardWorkspace::populate(&menu);
    menu.exec(mMenuButton->mapToGlobal(QPoint(0, mMenuButton->height() + 12)));
}

void ClassBoardBoardChrome::showPages()
{
    closePopovers();
    auto* board = UBApplication::boardController;
    auto doc = board->selectedDocument();
    if (!doc)
        return;

    QMenu menu(mContainer);
    auto* panel = new QWidget(&menu);
    auto* layout = new QVBoxLayout(panel);
    auto* heading = new QLabel(tr("Pages du cours"), panel);
    heading->setObjectName("cbHeading");
    layout->addWidget(heading);
    auto* pages = new QListWidget(panel);
    pages->setIconSize(QSize(132, 82));
    pages->setFixedSize(276, qBound(100, doc->pageCount() * 98, qMax(100, mArea.height() - 390)));
    pages->setUniformItemSizes(true);
    for (int i = 0; i < doc->pageCount(); ++i)
    {
        auto* item = new QListWidgetItem(QIcon(UBThumbnailAdaptor::thumbnailUrl(doc, i).toLocalFile()),
                                         tr("Page %1").arg(i + 1), pages);
        item->setSizeHint(QSize(244, 94));
    }
    pages->setCurrentRow(board->activeSceneIndex());
    pages->scrollToItem(pages->currentItem());
    connect(pages, &QListWidget::itemActivated, &menu, [&](QListWidgetItem* item) {
        menu.close();
        board->setActiveDocumentScene(pages->row(item));
    });
    connect(pages, &QListWidget::itemClicked, pages, &QListWidget::itemActivated);
    layout->addWidget(pages);
    auto* host = new QWidgetAction(&menu);
    host->setDefaultWidget(panel);
    menu.addAction(host);
    auto* w = UBApplication::mainWindow;
    menu.addActions({w->actionNewPage, w->actionDuplicatePage});
    auto* remove = menu.addAction(ClassBoardIcons::ui("trash"), tr("Supprimer cette page…"));
    remove->setEnabled(doc->pageCount() > 1);
    auto* manage = menu.addAction(ClassBoardIcons::ui("pages"), tr("Organiser les pages"));
    auto* choice = menu.exec(mPageBar->mapToGlobal(QPoint(mPageBar->width() - menu.sizeHint().width(),
                                                        -menu.sizeHint().height() - 8)));
    if (choice == remove && doc == board->selectedDocument() &&
        QMessageBox::question(mContainer, tr("Supprimer la page"),
            tr("Supprimer la page %1 de ce cours ?").arg(board->activeSceneIndex() + 1),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
        board->deleteScene(board->activeSceneIndex());
    if (choice == manage)
        ClassBoardWorkspace::togglePanel(board->paletteManager()->leftPalette());
}
