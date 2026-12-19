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

#include "ClassBoardWorkspace.h"

#include "ClassBoardBoardChrome.h"
#include "ClassBoardCourses.h"
#include "ClassBoardSession.h"
#include "adaptors/UBExportDocument.h"
#include "ClassBoardIcons.h"
#include "ClassBoardTheme.h"
#include "board/UBBoardController.h"
#include "board/UBBoardPaletteManager.h"
#include "core/UBApplication.h"
#include "core/UBApplicationController.h"
#include "core/UBSettings.h"
#include "document/UBDocumentController.h"
#include "gui/UBMainWindow.h"
#include "gui/UBRightPalette.h"

#include <QHBoxLayout>
#include <QMenu>
#include <QToolButton>

namespace
{
QToolButton* button(QWidget* parent, const QString& icon, const QString& label)
{
    auto* b = new QToolButton(parent);
    b->setObjectName("cbAction");
    b->setText(label);
    b->setToolTip(label);
    b->setCursor(Qt::PointingHandCursor);
    b->setIcon(ClassBoardIcons::ui(icon));
    b->setIconSize(QSize(21, 21));
    b->setMinimumSize(44, 44);
    return b;
}
}

ClassBoardWorkspace::ClassBoardWorkspace(QWidget* parent) : QFrame(parent)
{
    setObjectName("cbSheet");
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(7, 7, 7, 7);
    row->setSpacing(3);
    auto* w = UBApplication::mainWindow;
    auto add = [&](const QString& name, const QString& text, QAction* action, int mode) {
        auto* b = button(this, name, text);
        b->setProperty("iconKey", name);
        b->setProperty("mode", mode);
        b->setCheckable(true);
        b->setAutoExclusive(true);
        connect(b, &QToolButton::clicked, this, [this, action, b]() {
            const auto current = UBApplication::applicationController->displayMode();
            // La sélection représente la vue réelle. Le bureau est une fenêtre superposée.
            for (auto* tab : mButtons)
                if (tab->property("mode").toInt() == current)
                    tab->setChecked(true);
            if (b->property("mode").toInt() != current)
                action->trigger();
        });
        row->addWidget(b);
        mButtons << b;
    };
    add("board", tr("Tableau"), w->actionBoard, UBApplicationController::Board);
    add("documents", tr("Documents"), w->actionDocument, UBApplicationController::Document);
    add("web", tr("Web"), w->actionWeb, UBApplicationController::Internet);
    add("desktop", tr("Bureau"), w->actionDesktop, -1);
    refresh(UBApplicationController::Board, false);
}

void ClassBoardWorkspace::refresh(int mode, bool compact)
{
    for (auto* b : mButtons)
    {
        b->setIcon(ClassBoardIcons::ui(b->property("iconKey").toString()));
        b->setToolButtonStyle(compact ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextBesideIcon);
        b->setMinimumWidth(compact ? 44 : (b->fontMetrics().horizontalAdvance(b->text()) + 64));
        b->setChecked(b->property("mode").toInt() == mode);
    }
    adjustSize();
}

void ClassBoardWorkspace::install()
{
    auto* w = UBApplication::mainWindow;
    new ClassBoardCourses(UBApplication::documentController->mainWidget());
    auto* header = new QFrame(w);
    header->setObjectName("cbHeadingBar");
    auto* row = new QHBoxLayout(header);
    row->setContentsMargins(20, 7, 20, 7);
    auto* brand = button(header, "down", tr("ClassBoard"));
    brand->setIcon(QIcon(":/images/ClassBoard.png"));
    brand->setIconSize(QSize(37, 37));
    brand->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    row->addWidget(brand);
    row->addStretch();
    auto* nav = new ClassBoardWorkspace(header);
    row->addWidget(nav);
    row->addStretch();
    auto* theme = button(header, "moon", tr("Changer de thème"));
    auto* prefs = button(header, "settings", tr("Paramètres"));
    row->addWidget(theme);
    row->addWidget(prefs);
    connect(brand, &QToolButton::clicked, header, [brand]() {
        QMenu menu(brand);
        populate(&menu);
        menu.exec(brand->mapToGlobal(QPoint(0, brand->height())));
    });
    connect(theme, &QToolButton::clicked, header, []() {
        UBApplication::boardController->paletteManager()->chrome()->toggleDarkMode();
    });
    connect(prefs, &QToolButton::clicked, w->actionPreferences, &QAction::trigger);
    w->setMenuWidget(header);
    header->hide();
    auto update = [=]() {
        auto mode = UBApplication::applicationController->displayMode();
        header->setVisible(mode != UBApplicationController::Board);
        if (mode == UBApplicationController::Internet)
            w->webToolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
        nav->refresh(mode, w->width() < 850);
        theme->setIcon(ClassBoardIcons::ui(ClassBoardTheme::isDark() ? "sun" : "moon"));
        prefs->setIcon(ClassBoardIcons::ui("settings"));
    };
    connect(UBApplication::applicationController, &UBApplicationController::mainModeChanged, header, update);
    connect(UBApplication::boardController->paletteManager()->chrome(), &ClassBoardBoardChrome::profileChanged,
            header, update);
    for (auto* bar : {w->webToolBar, w->documentToolBar})
    {
        for (auto* action : {w->actionBoard, w->actionDocument, w->actionWeb, w->actionDesktop, w->actionMenu})
        {
            w->addAction(action);
            bar->removeAction(action);
        }
    }
}

void ClassBoardWorkspace::populate(QMenu* menu)
{
    auto* w = UBApplication::mainWindow;
    auto* chrome = UBApplication::boardController->paletteManager()->chrome();
    auto* docs = UBApplication::documentController;
    menu->setMinimumWidth(316);
    auto item = [menu](const QString& icon, const QString& label, auto fn) {
        auto* a = menu->addAction(ClassBoardIcons::ui(icon), label);
        connect(a, &QAction::triggered, menu, fn);
        return a;
    };
    item("new", tr("Nouveau cours"), [docs]() {
        UBApplication::boardController->persistCurrentScene();
        docs->createNewDocumentInUntitledFolder();
        docs->clearThumbnailsSelection();
        docs->openSelectedItem();
    });
    item("documents", tr("Mes documents"), [w]() { w->actionDocument->trigger(); });
    item("import", tr("Importer…"), [docs, w]() {
        w->actionDocument->trigger();
        docs->importFile();
    });
    auto* file = menu->addMenu(ClassBoardIcons::ui("export"), tr("Exporter et imprimer"));
    auto* pdf = file->addAction(ClassBoardIcons::ui("pdf"), tr("Exporter le cours actif en PDF…"));
    connect(pdf, &QAction::triggered, chrome, &ClassBoardBoardChrome::exportCurrentDocumentPdf);
    auto* ubz = file->addAction(ClassBoardIcons::ui("documents"), tr("Exporter le cours actif en UBZ…"));
    connect(ubz, &QAction::triggered, file, []() {
        auto* board = UBApplication::boardController;
        if (!board->selectedDocument())
            return;
        board->persistCurrentScene(false, true);
        UBExportDocument exporter;
        exporter.persist(board->selectedDocument());
    });
    connect(file->addAction(ClassBoardIcons::ui("print"), tr("Imprimer le cours actif…")),
            &QAction::triggered, file, &ClassBoardSession::print);
    auto* formats = file->addAction(tr("Autres formats dans Documents…"));
    connect(formats, &QAction::triggered, file, [w]() {
        w->actionDocument->trigger();
        if (auto* b = qobject_cast<QToolButton*>(w->documentToolBar->widgetForAction(w->actionExport)))
            b->showMenu();
    });
    menu->addSeparator();
    item("pages", tr("Pages du cours"), [chrome, w]() {
        w->actionBoard->trigger();
        chrome->showPages();
    });
    item("library", tr("Bibliothèque"), [w]() {
        w->actionBoard->trigger();
        auto* pane = UBApplication::boardController->paletteManager()->rightPalette();
        pane->setVisible(!pane->isVisible());
        if (pane->isVisible())
        {
            pane->showTabWidget(0);
            pane->raise();
        }
    });
    item("capture", tr("Capturer une zone"), [w]() { w->actionBoard->trigger(); w->actionCapture->trigger(); });
    item("video", tr("Enregistrer l’écran"), [w]() { w->actionPodcast->trigger(); })
        ->setEnabled(w->actionPodcast->isEnabled() && w->actionPodcast->isVisible());
    auto* edit = menu->addMenu(ClassBoardIcons::ui("edit"), tr("Cours et édition"));
    connect(edit->addAction(tr("Renommer le cours actif…")), &QAction::triggered, chrome,
            &ClassBoardBoardChrome::renameCurrentDocument);
    edit->addActions({w->actionNewPage, w->actionDuplicatePage, w->actionImportPage});
    auto* size = edit->addMenu(tr("Format de page"));
    size->addActions({w->actionWidePageSize, w->actionRegularPageSize, w->actionCustomPageSize});
    edit->addActions({w->actionCut, w->actionCopy, w->actionPaste, w->actionEraseAnnotations,
                      w->actionEraseItems, w->actionEraseBackground, w->actionClearPage});
    auto* display = menu->addMenu(ClassBoardIcons::ui("desktop"), tr("Affichage et projection"));
    display->addActions({w->actionMultiScreen, w->actionVirtualKeyboard, w->actionPlay,
                         w->actionSnap, w->actionHideApplication, w->actionSleep});
    menu->addSeparator();
    item("settings", tr("Paramètres"), [w]() { w->actionPreferences->trigger(); });
    auto* help = menu->addMenu(ClassBoardIcons::ui("help"), tr("Aide et raccourcis"));
    connect(help->addAction(ClassBoardIcons::ui("keyboard"), tr("Raccourcis clavier")),
            &QAction::triggered, help, &ClassBoardSession::shortcuts);
    help->addActions({w->actionOpenTutorial, w->actionHintsAndTips});
    if (!UBSettings::settings()->appHideCheckForSoftwareUpdate->get().toBool())
        help->addAction(w->actionCheckUpdate);
    menu->addSeparator();
    item("exit", tr("Quitter ClassBoard"), [w]() { w->actionQuit->trigger(); });
}
