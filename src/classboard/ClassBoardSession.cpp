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

#include "ClassBoardSession.h"
#include "ClassBoardProfile.h"
#include "adaptors/UBThumbnailAdaptor.h"
#include "board/UBBoardController.h"
#include "core/UBApplication.h"
#include "core/UBApplicationController.h"
#include "core/UBPersistenceManager.h"
#include "document/UBDocumentController.h"
#include "document/UBDocumentProxy.h"
#include "domain/UBGraphicsScene.h"
#include "gui/UBMainWindow.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QGridLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPrintDialog>
#include <QPrinter>
#include <QPushButton>
#include <QSettings>
#include <QTimer>

namespace
{
const auto savedCourse = QStringLiteral("Session/LastAutosave");
const auto savedPage = QStringLiteral("Session/LastPage");

void clearSession()
{
    QSettings profile(ClassBoardProfile::profileFile(), QSettings::IniFormat);
    profile.remove(savedCourse);
    profile.remove(savedPage);
}

QModelIndex findSavedCourse(UBDocumentTreeModel* tree, const QString& id)
{
    QList<QModelIndex> folders{tree->myDocumentsIndex()};
    while (!folders.isEmpty())
    {
        const auto parent = folders.takeLast();
        for (int i = 0; i < tree->rowCount(parent); ++i)
        {
            const auto idx = tree->index(i, 0, parent);
            if (!tree->isDocument(idx))
                folders.append(idx);
            else if (auto doc = tree->proxyForIndex(idx))
            {
                if (doc->documentFolderName() == id && doc->pageCount() > 0)
                    return idx;
            }
        }
    }
    return {};
}
}

void ClassBoardSession::start(bool explicitFile)
{
    auto* board = UBApplication::boardController;
    connect(board, &UBBoardController::autosaved, board, [board]() {
        auto doc = board->selectedDocument();
        if (!doc || !QFileInfo::exists(doc->persistencePath() + "/metadata.rdf"))
            return;
        QSettings profile(ClassBoardProfile::profileFile(), QSettings::IniFormat);
        profile.setValue(savedCourse, doc->documentFolderName());
        profile.setValue(savedPage, board->activeSceneIndex());
    });
    connect(qApp, &QCoreApplication::aboutToQuit, board, &clearSession);
    QSettings profile(ClassBoardProfile::profileFile(), QSettings::IniFormat);
    const auto id = profile.value(savedCourse).toString();
    if (id.isEmpty() || explicitFile || UBApplication::applicationController->displayMode() != UBApplicationController::Board)
        return;

    auto* tree = UBPersistenceManager::persistenceManager()->mDocumentTreeStructureModel;
    const QPersistentModelIndex idx = findSavedCourse(tree, id);
    if (!idx.isValid())
        return;
    auto doc = tree->proxyForIndex(idx);
    int page = qBound(0, profile.value(savedPage).toInt(), doc->pageCount() - 1);
    QDialog dialog(UBApplication::mainWindow);
    dialog.setWindowTitle(tr("Reprendre votre cours ?"));
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(25, 22, 25, 22);
    layout->setSpacing(15);
    auto* title = new QLabel(tr("Reprendre votre cours ?"));
    title->setObjectName("cbHeading");
    layout->addWidget(title);
    layout->addWidget(new QLabel(tr("La session précédente a été interrompue. Voici la dernière page sauvegardée.")));
    auto* preview = new QLabel;
    const QPixmap pix(UBThumbnailAdaptor::thumbnailUrl(doc, page).toLocalFile());
    if (!pix.isNull())
        preview->setPixmap(pix.scaled(480, 245, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    layout->addWidget(preview, 0, Qt::AlignCenter);
    auto* name = new QLabel(tr("%1  ·  Page %2 sur %3").arg(doc->name()).arg(page + 1).arg(doc->pageCount()));
    name->setTextFormat(Qt::PlainText);
    name->setWordWrap(true);
    layout->addWidget(name);
    layout->addWidget(new QLabel(tr("Une copie s’ouvrira. Le cours d’origine restera dans Documents.")));
    auto* actions = new QDialogButtonBox;
    actions->addButton(tr("Plus tard"), QDialogButtonBox::RejectRole);
    actions->addButton(tr("Ouvrir une copie"), QDialogButtonBox::AcceptRole)->setObjectName("cbPrimary");
    connect(actions, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(actions, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    layout->addWidget(actions);
    if (dialog.exec() != QDialog::Accepted || !idx.isValid())
        return;
    const auto copy = tree->copyIndexToNewParent(idx, idx.parent(), UBDocumentTreeModel::aContentCopy);
    auto duplicate = copy.isValid() ? tree->proxyForIndex(copy) : nullptr;
    if (!duplicate || duplicate == doc)
    {
        QMessageBox::warning(&dialog, tr("Reprise impossible"), tr("Le cours d’origine reste disponible dans Documents."));
        return;
    }
    auto* docs = UBApplication::documentController;
    docs->selectDocument(duplicate);
    docs->clearThumbnailsSelection();
    docs->openSelectedItem();
    if (board->selectedDocument() == duplicate && page < duplicate->pageCount())
        board->setActiveDocumentScene(page);
}

void ClassBoardSession::print()
{
    auto* board = UBApplication::boardController;
    auto doc = board->selectedDocument();
    if (!doc || !doc->pageCount())
        return;
    board->persistCurrentScene(false, true);
    QPrinter printer(QPrinter::HighResolution);
    printer.setDocName(doc->name());
    QPrintDialog dialog(&printer, UBApplication::mainWindow);
    dialog.setMinMax(1, doc->pageCount());
    dialog.setOption(QAbstractPrintDialog::PrintPageRange);
    dialog.setOption(QAbstractPrintDialog::PrintCurrentPage);
    if (dialog.exec() != QDialog::Accepted)
        return;
    int first = 1;
    int last = doc->pageCount();
    if (printer.printRange() == QPrinter::CurrentPage)
        first = last = board->activeSceneIndex() + 1;
    else if (printer.printRange() == QPrinter::PageRange)
    {
        first = qMax(1, printer.fromPage());
        last = qMin(last, printer.toPage());
    }
    QPainter painter;
    bool ok = painter.begin(&printer);
    for (int i = first; ok && i <= last; ++i)
    {
        const auto scene = UBPersistenceManager::persistenceManager()->loadDocumentScene(doc, i - 1);
        if (!scene || (i > first && !printer.newPage()))
        {
            ok = false;
            break;
        }
        const auto context = scene->renderingContext();
        scene->setRenderingContext(UBGraphicsScene::PdfExport);
        scene->render(&painter, QRectF(), scene->normalizedSceneRect());
        scene->setRenderingContext(context);
    }
    if (painter.isActive())
        ok = painter.end() && ok;
    if (!ok)
        QMessageBox::warning(UBApplication::mainWindow, tr("Impression"), tr("Impossible de terminer l’impression du cours."));
}

void ClassBoardSession::shortcuts()
{
    auto* w = UBApplication::mainWindow;
    QDialog dialog(w);
    dialog.setWindowTitle(tr("Aide et raccourcis"));
    auto* grid = new QGridLayout(&dialog);
    grid->setContentsMargins(25, 20, 25, 20);
    grid->setSpacing(14);
    auto* title = new QLabel(tr("Raccourcis clavier"));
    title->setObjectName("cbHeading");
    grid->addWidget(title, 0, 0, 1, 4);
    int i = 0;
    for (QAction* action : {w->actionPen, w->actionMarker, w->actionEraser, w->actionSelector,
                            w->actionLine, w->actionText, w->actionPointer, w->actionSnap,
                            w->actionUndo, w->actionRedo, w->actionBack, w->actionForward,
                            w->actionBoard, w->actionDocument, w->actionWeb, w->actionDesktop})
    {
        const int row = i % 8 + 1;
        const int col = i / 8 * 2;
        grid->addWidget(new QLabel(action->iconText()), row, col);
        auto* key = new QLabel(action->shortcut().toString(QKeySequence::NativeText));
        key->setObjectName("cbCaption");
        grid->addWidget(key, row, col + 1);
        ++i;
    }
    auto* close = new QPushButton(tr("Terminé"));
    close->setObjectName("cbPrimary");
    grid->addWidget(close, 9, 3);
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}
