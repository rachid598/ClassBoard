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

#include "ClassBoardCourses.h"
#include "ClassBoardBoardChrome.h"
#include "board/UBBoardController.h"
#include "board/UBBoardPaletteManager.h"
#include "ClassBoardIcons.h"
#include "ClassBoardTheme.h"
#include "adaptors/UBThumbnailAdaptor.h"
#include "core/UBApplication.h"
#include "core/UBApplicationController.h"
#include "core/UBPersistenceManager.h"
#include "document/UBDocumentController.h"
#include "document/UBDocumentProxy.h"
#include "gui/UBMainWindow.h"

#include <QAbstractProxyModel>
#include <QBoxLayout>
#include <QImageReader>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QInputDialog>
#include <QLabel>
#include <QMouseEvent>
#include <QScrollBar>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QPixmapCache>
#include <QPushButton>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QToolButton>

#include <algorithm>

namespace
{
enum Field { Thumbnail = Qt::UserRole + 1, Details, Favorite, Stamp };
UBDocumentTreeModel* model()
{
    return UBPersistenceManager::persistenceManager()->mDocumentTreeStructureModel;
}

QRect favoriteTarget(const QRect& rect)
{
    return QRect(rect.right() - 55, rect.top() + 14, 38, 38);
}

QRect menuTarget(const QRect& rect)
{
    return QRect(rect.right() - 55, rect.bottom() - 57, 38, 38);
}

// Un toucher génère un événement local sans forcément déplacer la souris.
class CourseList : public QListWidget
{
public:
    QPoint releasePosition;

protected:
    void mouseReleaseEvent(QMouseEvent* event) override
    {
        releasePosition = event->position().toPoint();
        QListWidget::mouseReleaseEvent(event);
    }
};

// Seules les miniatures visibles sont chargées. Aucun document n'est ouvert au défilement.
class CourseCard : public QStyledItemDelegate
{
public:
    explicit CourseCard(QObject* parent) : QStyledItemDelegate(parent) {}
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& idx) const override
    {
        const auto c = ClassBoardTheme::colors();
        const auto rect = option.rect.adjusted(8, 8, -8, -8);
        const bool list = rect.height() < 130;
        const bool focused = option.state & (QStyle::State_MouseOver | QStyle::State_Selected);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        painter->setPen(focused ? c.accent : c.border);
        painter->setBrush(c.surface);
        painter->drawRoundedRect(rect, 18, 18);
        const QRect preview = list ? QRect(rect.left() + 12, rect.top() + 8, 112, rect.height() - 16)
                                   : rect.adjusted(8, 8, -8, -77);
        const auto path = idx.data(Thumbnail).toString();
        const auto key = path + idx.data(Stamp).toString();
        QPixmap pix;
        if (!QPixmapCache::find(key, &pix))
        {
            QImageReader image(path);
            if (image.canRead())
            {
                const auto size = image.size();
                if (size.width() > 560)
                    image.setScaledSize(size.scaled(560, 400, Qt::KeepAspectRatio));
                pix = QPixmap::fromImage(image.read());
                QPixmapCache::insert(key, pix);
            }
        }
        if (!pix.isNull())
        {
            auto scaled = pix.size().scaled(preview.size(), Qt::KeepAspectRatio);
            QRect target(QPoint(), scaled);
            target.moveCenter(preview.center());
            painter->drawPixmap(target, pix);
        }
        else
            ClassBoardIcons::ui("board", c.textSecondary).paint(painter, QRect(preview.center() - QPoint(19, 19), QSize(38, 38)));
        if (!list)
            painter->drawLine(rect.left() + 2, rect.bottom() - 70, rect.right() - 2, rect.bottom() - 70);

        const int start = rect.left() + (list ? 148 : 18);
        const int remaining = qMax(0, rect.right() - start - (list ? 110 : 59));
        QFont font("Manrope");
        font.setPixelSize(16);
        font.setWeight(QFont::ExtraBold);
        painter->setFont(font);
        painter->setPen(c.text);
        painter->drawText(start, rect.bottom() - 40,
                          painter->fontMetrics().elidedText(idx.data().toString(), Qt::ElideRight, remaining));
        font.setPixelSize(13);
        font.setWeight(QFont::DemiBold);
        painter->setFont(font);
        painter->setPen(c.textSecondary);
        painter->drawText(start, rect.bottom() - 18,
                          painter->fontMetrics().elidedText(idx.data(Details).toString(), Qt::ElideRight, remaining));
        const auto star = favoriteTarget(option.rect).translated(list ? -44 : 0, list ? 15 : 0);
        const bool favorite = idx.data(Favorite).toBool();
        painter->setPen(c.border);
        painter->setBrush(favorite ? QColor("#FFF2CE") : c.surface);
        painter->drawRoundedRect(star, 11, 11);
        ClassBoardIcons::ui("star", favorite ? QColor("#C97304") : c.textSecondary).paint(painter, star.adjusted(9, 9, -9, -9));
        ClassBoardIcons::ui("more").paint(painter, menuTarget(option.rect).adjusted(7, 7, -7, -7));
        painter->restore();
    }
};
}

ClassBoardCourses::ClassBoardCourses(QWidget* container) : QWidget(container)
{
    auto* w = UBApplication::mainWindow;
    auto* left = container->findChild<QWidget*>("topLeftWidget");
    auto* right = container->findChild<QWidget*>("topRightFrame");
    mTree = container->findChild<UBDocumentTreeView*>("documentTreeView");
    mSortKind = left->findChild<QWidget*>("sortKind");
    mSortOrder = left->findChild<QWidget*>("sortOrder");
    mPages = right->findChild<QWidget*>("thumbnailWidget");
    mZoom = right->findChild<QWidget*>("bottomRightFrame");
    auto* side = qobject_cast<QVBoxLayout*>(left->layout());
    auto* content = qobject_cast<QVBoxLayout*>(right->layout());
    left->setMinimumWidth(255);
    left->setStyleSheet("QWidget#topLeftWidget { background: palette(base); }");
    left->setAttribute(Qt::WA_StyledBackground);
    side->setContentsMargins(17, 18, 14, 14);
    side->setSpacing(9);
    auto* create = new QPushButton(ClassBoardIcons::ui("plus", Qt::white), tr("Nouveau cours"));
    create->setObjectName("cbPrimary");
    create->setMinimumHeight(44);
    side->insertWidget(0, create);
    connect(create, &QPushButton::clicked, this, [this, w]() {
        auto* docs = UBApplication::documentController;
        if (isVisible())
            mTree->setSelectedAndExpanded(mFolder.isValid() ? mFolder : model()->myDocumentsIndex());
        if (w->actionNewDocument->isEnabled())
            docs->createNewDocument();
        else
            docs->createNewDocumentInUntitledFolder();
        docs->clearThumbnailsSelection();
        docs->openSelectedItem();
    });
    auto link = [&](const QString& name, const QString& icon) {
        auto* btn = new QToolButton;
        btn->setObjectName("cbAction");
        btn->setText(name);
        btn->setIcon(ClassBoardIcons::ui(icon));
        btn->setProperty("iconKey", icon);
        btn->setIconSize(QSize(20, 20));
        btn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        btn->setMinimumHeight(45);
        btn->setCheckable(true);
        const int index = mLinks.size();
        connect(btn, &QToolButton::clicked, this, [this, index]() { showCollection(index); });
        side->insertWidget(index + 1, btn);
        mLinks << btn;
    };
    link(tr("Mes cours"), "documents");
    link(tr("Récents"), "clock");
    link(tr("Favoris"), "star");
    mFolderPanel = new QWidget;
    auto* panel = new QVBoxLayout(mFolderPanel);
    panel->setContentsMargins(0, 0, 0, 0);
    panel->setSpacing(8);
    auto* folders = new QHBoxLayout;
    auto* foldersLabel = new QLabel(tr("DOSSIERS"));
    foldersLabel->setObjectName("cbCaption");
    folders->addWidget(foldersLabel, 1);
    auto folderAction = [this](const QString& name, const QString& icon) {
        auto* button = new QToolButton;
        button->setObjectName("cbAction");
        button->setProperty("iconKey", icon);
        button->setIcon(ClassBoardIcons::ui(icon));
        button->setText(name);
        button->setToolTip(name);
        button->setIconSize(QSize(20, 20));
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setMinimumHeight(44);
        mFolderActions << button;
        return button;
    };
    auto* add = folderAction(tr("Nouveau dossier"), "newfolder");
    add->setToolButtonStyle(Qt::ToolButtonIconOnly);
    add->setFixedWidth(44);
    connect(add, &QToolButton::clicked, this, &ClassBoardCourses::addFolder);
    folders->addWidget(add);
    panel->addLayout(folders);
    mFolders = new QListWidget;
    mFolders->setObjectName("cbFolders");
    mFolders->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mFolders->setTextElideMode(Qt::ElideMiddle);
    mFolders->setIconSize(QSize(19, 19));
    auto openFolder = [this](QListWidgetItem* item) {
        const auto idx = item->data(Qt::UserRole).value<QPersistentModelIndex>();
        // Reconstruire la liste après la livraison de l'événement de sélection.
        QTimer::singleShot(0, this, [this, idx]() {
            if (isVisible() && idx != mFolder)
                showFolder(idx);
        });
    };
    connect(mFolders, &QListWidget::itemClicked, this, openFolder);
    connect(mFolders, &QListWidget::itemActivated, this, openFolder);
    panel->addWidget(mFolders, 1);
    auto* manage = folderAction(tr("Organiser les cours"), "folders");
    connect(manage, &QToolButton::clicked, this, [this]() { setDetail(true); });
    panel->addWidget(manage);
    auto* trash = folderAction(tr("Corbeille"), "trash");
    connect(trash, &QToolButton::clicked, this, [this]() {
        setDetail(true);
        mTree->setSelectedAndExpanded(model()->trashIndex());
        mTree->expand(mTree->currentIndex());
    });
    panel->addWidget(trash);
    side->insertWidget(4, mFolderPanel, 1);

    setObjectName("cbBase");
    setAttribute(Qt::WA_StyledBackground);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 21, 24, 14);
    root->setSpacing(15);
    auto* heading = new QHBoxLayout;
    mTitle = new QLabel;
    mTitle->setObjectName("cbHeading");
    mTitle->setTextFormat(Qt::PlainText);
    mTitle->setMinimumWidth(100);
    mTitle->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    heading->addWidget(mTitle, 1);
    mSearch = new QLineEdit;
    mSearch->setClearButtonEnabled(true);
    mSearch->setPlaceholderText(tr("Rechercher un cours"));
    mSearch->setObjectName("cbSearch");
    auto* searchIcon = mSearch->addAction(ClassBoardIcons::ui("search"), QLineEdit::LeadingPosition);
    mSearch->setMaximumWidth(322);
    heading->addWidget(mSearch, 1);
    auto* importButton = new QPushButton(ClassBoardIcons::ui("import"), tr("Importer"));
    connect(importButton, &QPushButton::clicked, w->actionImport, &QAction::trigger);
    connect(w->actionImport, &QAction::changed, importButton, [importButton, w]() { importButton->setEnabled(w->actionImport->isEnabled()); });
    heading->addWidget(importButton);
    root->addLayout(heading);
    auto* controls = new QHBoxLayout;
    auto* hint = new QLabel(tr("Dernière modification"));
    hint->setObjectName("cbCaption");
    controls->addWidget(hint, 1);
    auto* keyboard = new QToolButton;
    keyboard->setObjectName("cbAction");
    keyboard->setDefaultAction(w->actionVirtualKeyboard);
    keyboard->setFixedSize(40, 40);
    controls->addWidget(keyboard);
    for (bool list : {false, true})
    {
        auto* b = new QToolButton;
        b->setProperty("iconKey", list ? "list" : "tools");
        b->setIcon(ClassBoardIcons::ui(list ? "list" : "tools"));
        b->setToolTip(list ? tr("Liste") : tr("Galerie"));
        b->setObjectName("cbAction");
        b->setCheckable(true);
        b->setAutoExclusive(true);
        b->setChecked(!list);
        b->setFixedSize(40, 40);
        controls->addWidget(b);
        connect(b, &QToolButton::clicked, this, [this, list]() { mList = list; updateSize(); });
    }
    root->addLayout(controls);
    mEmpty = new QLabel;
    mEmpty->setAlignment(Qt::AlignCenter);
    mEmpty->setObjectName("cbCaption");
    root->addWidget(mEmpty);
    auto* list = new CourseList;
    mCards = list;
    mCards->setObjectName("cbCards");
    mCards->setItemDelegate(new CourseCard(mCards));
    mCards->setViewMode(QListView::IconMode);
    mCards->setMovement(QListView::Static);
    mCards->setResizeMode(QListView::Adjust);
    mCards->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    mCards->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mCards->setMouseTracking(true);
    mCards->setUniformItemSizes(true);
    root->addWidget(mCards, 1);
    content->insertWidget(0, this, 1);
    mBack = new QPushButton(ClassBoardIcons::ui("previous"), tr("Mes cours"));
    content->insertWidget(0, mBack, 0, Qt::AlignLeft);
    connect(mBack, &QPushButton::clicked, this, [this]() { showCollection(qMax(0, mSection)); });

    connect(UBApplication::boardController->paletteManager()->chrome(), &ClassBoardBoardChrome::profileChanged,
            this, [this, searchIcon, importButton]() {
        searchIcon->setIcon(ClassBoardIcons::ui("search"));
        importButton->setIcon(ClassBoardIcons::ui("import"));
        mBack->setIcon(ClassBoardIcons::ui("previous"));
        for (auto* b : mLinks + mFolderActions + findChildren<QToolButton*>())
        {
            const QString key = b->property("iconKey").toString();
            if (!key.isEmpty())
                b->setIcon(ClassBoardIcons::ui(key));
        }
        mCards->viewport()->update();
        refreshFolders();
        refreshPages();
    });
    connect(UBApplication::documentController, &UBDocumentContainer::documentSet, this, [this]() {
        if (mPages->isVisible())
            QTimer::singleShot(0, this, &ClassBoardCourses::refreshPages);
    });
    connect(mSearch, &QLineEdit::textChanged, this, &ClassBoardCourses::refresh);
    connect(mTree, &QTreeView::clicked, this, [this]() { setDetail(true); });
    connect(mTree, &QTreeView::activated, this, [this]() {
        if (UBApplication::applicationController->displayMode() == UBApplicationController::Document)
            setDetail(true);
    });
    connect(mCards, &QListWidget::itemClicked, this, [this, list](QListWidgetItem* item) {
        const auto rect = mCards->visualItemRect(item);
        const auto pos = list->releasePosition;
        select(item, menuTarget(rect).contains(pos), favoriteTarget(rect).translated(mList ? -44 : 0, mList ? 15 : 0).contains(pos));
    });
    connect(mCards, &QListWidget::itemActivated, this, [this](QListWidgetItem* item) {
        if (isVisible())
            select(item, false, false);
    });
    mCards->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mCards, &QListWidget::customContextMenuRequested, this, [this](QPoint pos) {
        select(mCards->itemAt(pos), true, false);
    });
    auto* timer = new QTimer(this);
    timer->setSingleShot(true);
    timer->setInterval(120);
    connect(timer, &QTimer::timeout, this, &ClassBoardCourses::refresh);
    auto schedule = [this, timer]() { if (isVisible()) timer->start(); };
    connect(model(), &QAbstractItemModel::dataChanged, this, schedule);
    connect(model(), &QAbstractItemModel::rowsInserted, this, schedule);
    connect(model(), &QAbstractItemModel::rowsRemoved, this, schedule);
    connect(model(), &QAbstractItemModel::rowsMoved, this, schedule);
    connect(model(), &QAbstractItemModel::modelReset, this, schedule);
    connect(UBApplication::applicationController, &UBApplicationController::mainModeChanged,
            this, [this](UBApplicationController::MainMode mode) {
        if (mode == UBApplicationController::Document)
            showCollection(0);
    });
}

void ClassBoardCourses::setDetail(bool detail)
{
    mFolderPanel->setVisible(!detail);
    mTree->setVisible(detail);
    mSortKind->setVisible(detail);
    mSortOrder->setVisible(detail);
    mPages->setVisible(detail);
    if (detail)
        refreshPages();
    mZoom->setVisible(detail);
    mBack->setVisible(detail);
    setVisible(!detail);
    UBApplication::mainWindow->documentToolBar->setVisible(detail);
    for (int i = 0; i < mLinks.size(); ++i)
        mLinks.at(i)->setChecked(!detail && mSection == i);
}

void ClassBoardCourses::showCollection(int section)
{
    if (section >= 0)
        mFolder = QPersistentModelIndex();
    const auto selected = UBApplication::documentController->firstSelectedTreeIndex();
    if (selected.isValid() && (selected == model()->trashIndex() || model()->inTrash(selected)))
        mTree->setSelectedAndExpanded(model()->myDocumentsIndex());
    mSection = section;
    mTitle->setText(mFolder.isValid() ? mFolder.data().toString() : mLinks.at(qMax(0, section))->text());
    mSearch->clear();
    setDetail(false);
    refresh();
    mCards->scrollToTop();
}

void ClassBoardCourses::refreshPages()
{
    auto* view = qobject_cast<QGraphicsView*>(mPages);
    if (!view || !view->scene())
        return;
    const auto c = ClassBoardTheme::colors();
    view->setBackgroundBrush(c.window);
    for (auto* item : view->scene()->items())
        if (auto* caption = qgraphicsitem_cast<QGraphicsTextItem*>(item))
            caption->setDefaultTextColor(c.text);
}

void ClassBoardCourses::addFolder()
{
    const auto parent = mFolder.isValid() ? mFolder : model()->myDocumentsIndex();
    QString name = QInputDialog::getText(this, tr("Nouveau dossier"), tr("Nom du dossier")).trimmed();
    if (!parent.isValid() || !model()->newNodeAllowed(parent) || name.isEmpty() || name.contains("+!##s"))
        return;
    name.replace('/', '-');
    const auto idx = model()->addCatalog(model()->adjustNameForParentIndex(name, parent), parent);
    showFolder(idx);
}

void ClassBoardCourses::showFolder(const QModelIndex& index)
{
    if (!index.isValid() || !model()->isCatalog(index) || !model()->newNodeAllowed(index))
        return;
    mFolder = index;
    mTree->setSelectedAndExpanded(index);
    showCollection(-1);
}

void ClassBoardCourses::refreshFolders()
{
    const int top = mFolders->verticalScrollBar()->value();
    mFolders->clear();
    const auto root = model()->myDocumentsIndex();
    QList<QModelIndex> folders{root};
    const auto icon = ClassBoardIcons::ui("documents", ClassBoardTheme::colors().accent);
    while (!folders.isEmpty())
    {
        const auto parent = folders.takeLast();
        if (parent != root)
        {
            QString path = parent.data().toString();
            for (auto ancestor = parent.parent(); ancestor.isValid() && ancestor != root; ancestor = ancestor.parent())
                path.prepend(ancestor.data().toString() + " / ");
            auto* item = new QListWidgetItem(icon, path, mFolders);
            item->setToolTip(path);
            item->setData(Qt::UserRole, QVariant::fromValue(QPersistentModelIndex(parent)));
            if (parent == mFolder)
                mFolders->setCurrentItem(item);
        }
        for (int i = model()->rowCount(parent) - 1; i >= 0; --i)
        {
            const auto idx = model()->index(i, 0, parent);
            if (idx.isValid() && model()->isCatalog(idx))
                folders.append(idx);
        }
    }
    mFolders->verticalScrollBar()->setValue(top);
}

void ClassBoardCourses::refresh()
{
    if (mSection < 0 && (!mFolder.isValid() || !model()->newNodeAllowed(mFolder)))
    {
        showCollection(0);
        return;
    }
    refreshFolders();
    const auto query = mSearch->text().trimmed();
    mIndexes.clear();
    QHash<QPersistentModelIndex, QDateTime> modified;
    QList<QModelIndex> folders = {mFolder.isValid() ? mFolder : model()->myDocumentsIndex()};
    while (!folders.isEmpty())
    {
        auto folder = folders.takeLast();
        for (int i = 0; i < model()->rowCount(folder); ++i)
        {
            const auto idx = model()->index(i, 0, folder);
            if (!model()->isDocument(idx))
            {
                folders.append(idx);
                continue;
            }
            auto doc = model()->proxyForIndex(idx);
            if (doc && doc->name().contains(query, Qt::CaseInsensitive) && (mSection != 2 || doc->isInFavoriteList()))
            {
                mIndexes.append(idx);
                modified.insert(idx, doc->lastUpdate());
            }
        }
    }
    std::stable_sort(mIndexes.begin(), mIndexes.end(), [&modified](const auto& a, const auto& b) {
        return modified.value(a) > modified.value(b);
    });
    if (mSection == 1 && mIndexes.size() > 12)
        mIndexes = mIndexes.mid(0, 12);
    mCards->clear();
    for (const auto& idx : mIndexes)
    {
        auto doc = model()->proxyForIndex(idx);
        auto* item = new QListWidgetItem(doc->name(), mCards);
        item->setData(Thumbnail, UBThumbnailAdaptor::thumbnailUrl(doc, 0).toLocalFile());
        item->setData(Stamp, doc->lastUpdate().toMSecsSinceEpoch());
        item->setData(Favorite, doc->isInFavoriteList());
        const auto count = doc->pageCount();
        item->setData(Details, (count > 1 ? tr("%1 pages").arg(count) : tr("%1 page").arg(count)) +
                      " · " + doc->lastUpdate().toLocalTime().toString("dd/MM/yyyy HH:mm"));
        item->setToolTip(doc->name());
    }
    mEmpty->setVisible(mIndexes.isEmpty());
    mEmpty->setText(query.isEmpty() ? (mSection == 2 ? tr("Marquez un cours d’une étoile pour le retrouver ici.") :
                     tr("Créez ou importez votre premier cours.")) : tr("Aucun cours ne correspond à votre recherche."));
    updateSize();
}

void ClassBoardCourses::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    QTimer::singleShot(0, this, &ClassBoardCourses::updateSize);
}

void ClassBoardCourses::updateSize()
{
    int width = qMax(200, mCards->viewport()->width() - 18);
    const int columns = mList ? 1 : qBound(1, width / 285, 5);
    const QSize size(width / columns, mList ? 101 : qBound(225, width / columns * 3 / 4, 310));
    mCards->setGridSize(size);
    for (int i = 0; i < mCards->count(); ++i)
        mCards->item(i)->setSizeHint(size);
}

void ClassBoardCourses::select(QListWidgetItem* item, bool menu, bool star)
{
    const int row = mCards->row(item);
    if (row < 0 || row >= mIndexes.size())
        return;
    const auto idx = mIndexes.at(row);
    if (!idx.isValid() || !model()->isDocument(idx))
        return;

    auto* docs = UBApplication::documentController;
    auto* w = UBApplication::mainWindow;
    mTree->setSelectedAndExpanded(idx);
    docs->clearThumbnailsSelection();
    if (docs->firstSelectedTreeIndex() != idx || mTree->selectionModel()->selectedRows().size() != 1)
        return;
    if (star)
    {
        w->actionAddDocumentToFavorites->trigger();
        return;
    }
    if (menu)
    {
        QMenu actions(this);
        auto* detail = actions.addAction(ClassBoardIcons::ui("pages"), tr("Gérer les pages"));
        actions.addAction(w->actionOpen);
        auto* rename = actions.addAction(ClassBoardIcons::ui("rename"), tr("Renommer…"));
        rename->setEnabled(w->actionRename->isEnabled());
        actions.addActions({w->actionAddDocumentToFavorites, w->actionDuplicate});
        auto* exportButton = qobject_cast<QToolButton*>(w->documentToolBar->widgetForAction(w->actionExport));
        if (exportButton && exportButton->menu() && w->actionExport->isEnabled())
        {
            auto* formats = actions.addMenu(ClassBoardIcons::ui("export"), tr("Exporter"));
            formats->addActions(exportButton->menu()->actions());
        }
        actions.addSeparator();
        actions.addAction(w->actionDelete);
        const auto anchor = menuTarget(mCards->visualItemRect(item)).bottomLeft();
        const auto* choice = actions.exec(mCards->viewport()->mapToGlobal(anchor));
        if (choice == detail)
            setDetail(true);
        else if (choice == rename && idx.isValid())
            UBApplication::boardController->paletteManager()->chrome()->renameDocument(idx);
        return;
    }
    docs->openSelectedItem();
}
