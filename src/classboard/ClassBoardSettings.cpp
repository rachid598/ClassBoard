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

#include "ClassBoardSettings.h"
#include "ClassBoardDisciplines.h"
#include "ClassBoardIcons.h"
#include "ClassBoardProfile.h"
#include "ClassBoardTheme.h"
#include "core/UBApplication.h"
#include "board/UBBoardController.h"
#include "domain/UBGraphicsScene.h"
#include "core/UBPreferencesController.h"
#include "core/UBSetting.h"
#include "core/UBSettings.h"
#include "gui/UBMainWindow.h"
#include "ui_preferences.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QToolButton>

namespace
{
using Profile = ClassBoardProfile;

QLabel* label(const QString& text, const char* name)
{
    auto* l = new QLabel(text);
    l->setObjectName(name);
    l->setWordWrap(true);
    l->setTextFormat(Qt::PlainText);
    return l;
}

QVBoxLayout* card(QVBoxLayout* parent)
{
    auto* box = new QFrame;
    box->setObjectName("cbSheet");
    auto* inner = new QVBoxLayout(box);
    inner->setContentsMargins(22, 18, 22, 18);
    inner->setSpacing(15);
    parent->addWidget(box);
    return inner;
}

QToolButton* tool(const QString& text, const QString& icon = {})
{
    auto* b = new QToolButton;
    b->setObjectName("cbAction");
    b->setText(text);
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumHeight(44);
    b->setToolButtonStyle(icon.isEmpty() ? Qt::ToolButtonTextOnly : Qt::ToolButtonTextBesideIcon);
    if (!icon.isEmpty())
    {
        b->setProperty("iconKey", icon);
        b->setIcon(ClassBoardIcons::ui(icon));
        b->setIconSize(QSize(21, 21));
    }
    return b;
}

template<class Callback>
QButtonGroup* choice(QVBoxLayout* parent, const QString& name, const QStringList& values, int current, Callback save)
{
    auto* row = new QHBoxLayout;
    row->addWidget(label(name, "cbField"), 1);
    auto* group = new QButtonGroup(parent);
    for (int i = 0; i < values.size(); ++i)
    {
        auto* b = tool(values.at(i));
        b->setMinimumWidth(94);
        group->addButton(b, i);
        b->setCheckable(true);
        b->setChecked(current == i);
        row->addWidget(b);
    }
    QObject::connect(group, &QButtonGroup::idClicked, group, save);
    parent->addLayout(row);
    return group;
}

template<class Callback>
QCheckBox* option(QVBoxLayout* parent, const QString& name, bool enabled, Callback save)
{
    auto* b = new QCheckBox(name);
    b->setChecked(enabled);
    b->setMinimumHeight(35);
    QObject::connect(b, &QCheckBox::toggled, b, save);
    parent->addWidget(b);
    return b;
}
}

QVBoxLayout* ClassBoardSettings::page(const QString& icon, const QString& title, const QString& caption)
{
    auto* b = tool(title, icon);
    b->setCheckable(true);
    b->setAutoExclusive(true);
    b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    b->setMinimumHeight(48);
    mSidebar->addWidget(b);
    const int index = mNav.size();
    mNav.append(b);
    connect(b, &QToolButton::clicked, this, [this, index]() { mStack->setCurrentIndex(index); });

    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    auto* pane = new QWidget;
    pane->setObjectName("cbBase");
    auto* root = new QVBoxLayout(pane);
    root->setContentsMargins(35, 27, 35, 28);
    root->setSpacing(12);
    root->setSizeConstraint(QLayout::SetMinimumSize);
    root->addWidget(label(title, "cbHeading"));
    root->addWidget(label(caption, "cbCaption"));
    root->addSpacing(10);
    scroll->setWidget(pane);
    mStack->addWidget(scroll);
    return root;
}

ClassBoardSettings::ClassBoardSettings(QDialog* dialog, Ui::preferencesDialog* ui)
    : QObject(dialog), mDialog(dialog), mUi(ui)
{
    dialog->setObjectName("cbSettings");
    dialog->setWindowTitle(tr("Paramètres de ClassBoard"));
    ui->versionLabel->hide();
    ui->frame->hide();
    ui->mainTabWidget->hide();
    delete dialog->layout();
    dialog->setMinimumSize(720, 490);
    dialog->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    auto* root = new QVBoxLayout(dialog);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    auto* header = new QFrame;
    header->setObjectName("cbHeadingBar");
    auto* top = new QHBoxLayout(header);
    top->setContentsMargins(22, 12, 24, 12);
    auto* brand = new QLabel;
    brand->setPixmap(QIcon(":/images/ClassBoard.png").pixmap(38, 38));
    top->addWidget(brand);
    top->addWidget(label(tr("Paramètres"), "cbHeading"));
    top->addStretch();
    ui->defaultSettingsButton->setText(tr("Valeurs par défaut"));
    ui->defaultSettingsButton->setMaximumWidth(QWIDGETSIZE_MAX);
    ui->defaultSettingsButton->setAutoDefault(false);
    top->addWidget(ui->defaultSettingsButton);
    ui->closeButton->setObjectName("cbPrimary");
    ui->closeButton->setText(tr("Terminé"));
    ui->closeButton->setFixedSize(126, 46);
    top->addWidget(ui->closeButton);
    root->addWidget(header);
    auto* body = new QHBoxLayout;
    body->setSpacing(0);
    auto* side = new QScrollArea;
    side->setWidgetResizable(true);
    side->setFrameShape(QFrame::NoFrame);
    side->setFixedWidth(282);
    auto* aside = new QFrame;
    aside->setObjectName("cbSidebar");
    mSidebar = new QVBoxLayout(aside);
    mSidebar->setContentsMargins(14, 16, 14, 16);
    mSidebar->setSpacing(5);
    side->setWidget(aside);
    body->addWidget(side);
    mStack = new QStackedWidget;
    body->addWidget(mStack, 1);
    root->addLayout(body, 1);

    // Les contrôles natifs conservent leurs connexions, y compris les raccourcis et les valeurs par défaut.
    for (auto* box : {ui->modeGroupBox, ui->keyboardGroupBox, ui->toolbarGroupBox,
                      ui->stylusPaletteGroupBox, ui->multiDisplayGroupBox, ui->documentsGroupBox, ui->PDFGroupBox})
    {
        box->setMaximumWidth(QWIDGETSIZE_MAX);
        box->setMinimumWidth(0);
    }
    auto* general = page("general", tr("Général"), tr("Choisissez comment ClassBoard démarre."));
    ui->modeGroupBox->setTitle(tr("Au démarrage"));
    ui->startModeComboBox->setItemText(0, tr("Tableau"));
    ui->startModeComboBox->setItemText(1, tr("Bureau"));
    ui->startModeComboBox->setItemText(2, tr("Documents"));
    general->addWidget(ui->modeGroupBox);
    general->addWidget(ui->keyboardGroupBox);
    auto* reset = new QPushButton(tr("Réinitialiser mon profil…"));
    reset->setAutoDefault(false);
    general->addWidget(reset, 0, Qt::AlignLeft);
    connect(reset, &QPushButton::clicked, this, [this]() {
        if (QMessageBox::question(mDialog, tr("Réinitialiser mon profil"),
            tr("Rétablir les matières, les favoris et l’apparence par défaut ? Les cours et leur dossier seront conservés."),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
        const QString path = Profile::documentsDirectory();
        Profile::reset();
        Profile::setDocumentsDirectory(path);
        Profile::setFirstRunCompleted(true);
        for (const auto& resetControl : mReset)
            resetControl();
        UBSettings::settings()->appToolBarDisplayText->set(Profile::showToolLabels());
        mUi->closeButton->click();
    });

    auto* subjects = page("subjects", tr("Mes matières"), tr("Les outils associés à vos matières apparaissent en premier dans le tiroir."));
    auto* grid = new QGridLayout;
    int index = 0;
    for (const auto& d : ClassBoardDisciplines::all())
    {
        auto* b = tool(d.displayName());
        b->setCheckable(true);
        b->setChecked(Profile::disciplines().contains(d.id));
        mReset.append([b]() { QSignalBlocker block(b); b->setChecked(false); });
        b->setIcon(ClassBoardTheme::tintedIcon(d.icon, QColor("#6857EB")));
        b->setIconSize(QSize(36, 36));
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setMinimumHeight(92);
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        grid->addWidget(b, index / 3, index % 3);
        ++index;
        connect(b, &QToolButton::toggled, this, [id = d.id](bool checked) {
            auto ids = Profile::disciplines();
            ids.removeAll(id);
            if (checked)
                ids << id;
            Profile::setDisciplines(ids);
        });
    }
    card(subjects)->addLayout(grid);

    auto* appearance = page("appearance", tr("Apparence"), tr("Adaptez l’interface à la lumière de votre salle."));
    auto* themes = new QHBoxLayout;
    auto* group = new QButtonGroup(this);
    auto addTheme = [&](const QString& name, const QString& icon, Profile::Theme theme) {
        auto* b = tool(name, icon);
        b->setCheckable(true);
        b->setMinimumHeight(92);
        b->setIconSize(QSize(30, 30));
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        group->addButton(b, int(theme));
        themes->addWidget(b, 1);
        mThemes.append(b);
    };
    addTheme(tr("Clair"), "sun", Profile::Theme::Light);
    addTheme(tr("Ardoise"), "moon", Profile::Theme::Dark);
    addTheme(tr("Système"), "desktop", Profile::Theme::System);
    connect(group, &QButtonGroup::idClicked, this, [this](int value) {
        Profile::setTheme(Profile::Theme(value));
        refreshTheme();
    });
    auto* look = card(appearance);
    look->addLayout(themes);
    auto* showTitle = option(look, tr("Afficher le nom du cours"), Profile::showTitle(), &Profile::setShowTitle);
    mReset.append([showTitle]() { showTitle->setChecked(Profile::showTitle()); });
    auto* coloredTools = option(look, tr("Colorer les icônes des outils"), Profile::coloredTools(), &Profile::setColoredTools);
    mReset.append([coloredTools]() { coloredTools->setChecked(Profile::coloredTools()); });

    buildToolbar(page("rail", tr("Barre d’outils"), tr("Disposez les outils à votre main.")));
    for (auto* check : dialog->findChildren<QCheckBox*>("circleCheckBox"))
    {
        check->setMaximumWidth(QWIDGETSIZE_MAX);
        check->setText(tr("Aperçu à partir de"));
    }
    auto* stylus = page("pressure", tr("Stylet et tactile"), tr("Réglez les couleurs et les épaisseurs de chaque outil."));
    mPen = new QTabWidget;
    mPen->addTab(ui->penTab, tr("Stylo"));
    mPen->addTab(ui->markerTab, tr("Surligneur"));
    mPen->setMinimumHeight(455);
    stylus->addWidget(mPen);
    auto* backgrounds = page("backgrounds", tr("Fonds et grilles"), tr("Choisissez les couleurs et l’opacité des repères."));
    auto* paper = card(backgrounds);
    auto* options = new QComboBox;
    options->addItem(tr("Uni"), int(UBPageBackground::plain));
    options->addItem(tr("Pointillé"), int(UBPageBackground::cbDots));
    options->addItem(tr("Quadrillé"), int(UBPageBackground::crossed));
    options->addItem(tr("Seyès"), int(UBPageBackground::cbSeyes));
    options->addItem(tr("Ligné"), int(UBPageBackground::cbLines));
    options->addItem(tr("Portées"), int(UBPageBackground::cbStaves));
    options->setObjectName("cbPaper");
    paper->addWidget(label(tr("Modèle de la page active et des suivantes"), "cbField"));
    paper->addWidget(options);
    connect(options, &QComboBox::activated, this, [options](int index) {
        auto* board = UBApplication::boardController;
        if (board && board->activeScene())
            board->changeBackground(board->activeScene()->isDarkBackground(),
                                    UBPageBackground(options->itemData(index).toInt()));
    });
    // QTabWidget masque explicitement ses pages inactives. Lever ce masque
    // lors du transfert vers une section qui n'est plus un onglet.
    ui->mainTabWidget->removeTab(ui->mainTabWidget->indexOf(ui->gridTab));
    paper->addWidget(ui->gridTab);
    ui->gridTab->show();
    buildStorage(page("save", tr("Cours et sauvegarde"), tr("Gérez les fichiers enregistrés sur cet appareil.")));
    auto* display = page("desktop", tr("Écrans et projection"), tr("Préparez l’affichage du tableau sur un écran externe."));
    auto* project = new QPushButton;
    project->setCheckable(true);
    project->setText(tr("Utiliser plusieurs écrans"));
    auto* multi = UBApplication::mainWindow->actionMultiScreen;
    project->setChecked(multi->isChecked());
    project->setEnabled(multi->isEnabled());
    connect(multi, &QAction::changed, project, [multi, project]() { project->setEnabled(multi->isEnabled()); });
    connect(project, &QPushButton::clicked, multi, &QAction::trigger);
    connect(multi, &QAction::toggled, project, &QPushButton::setChecked);
    display->addWidget(project, 0, Qt::AlignLeft);
    display->addWidget(ui->multiDisplayGroupBox);
    auto* network = page("web", tr("Web et réseau"), tr("Configurez le navigateur intégré et le proxy de votre établissement."));
    ui->mainTabWidget->removeTab(ui->mainTabWidget->indexOf(ui->networkTab));
    network->addWidget(ui->networkTab);
    ui->networkTab->show();

    auto* access = card(page("access", tr("Accessibilité"), tr("Améliorez la lisibilité des commandes.")));
    auto* highContrast = option(access, tr("Renforcer les contrastes"), Profile::highContrast(), [this](bool on) {
        Profile::setHighContrast(on);
        refreshTheme();
    });
    mReset.append([highContrast]() { highContrast->setChecked(Profile::highContrast()); });
    auto* largeText = option(access, tr("Agrandir le texte des menus et paramètres"), Profile::largeText(), [this](bool on) {
        Profile::setLargeText(on);
        refreshTheme();
    });
    mReset.append([largeText]() { largeText->setChecked(Profile::largeText()); });
    auto* about = page("about", tr("À propos"), tr("ClassBoard %1 · Logiciel libre pour l’enseignement").arg(UBApplication::applicationVersion()));
    mAbout = new QTabWidget;
    mAbout->addTab(ui->aboutTab, tr("ClassBoard"));
    mAbout->addTab(ui->creditsTab, tr("Crédits"));
    mAbout->addTab(ui->thirdPartyLicence, tr("Licences"));
    mAbout->setMinimumHeight(425);
    about->addWidget(mAbout);
    for (int i = 0; i < mStack->count(); ++i)
    {
        auto* area = qobject_cast<QScrollArea*>(mStack->widget(i));
        auto* contents = qobject_cast<QVBoxLayout*>(area->widget()->layout());
        contents->addStretch();
    }
    mSidebar->addStretch();
    connect(mStack, &QStackedWidget::currentChanged, this, &ClassBoardSettings::updateReset);
    connect(mAbout, &QTabWidget::currentChanged, this, &ClassBoardSettings::updateReset);
    updateReset();
}

void ClassBoardSettings::refreshTheme()
{
    ClassBoardTheme::apply();
    for (auto* b : mDialog->findChildren<QToolButton*>())
    {
        const auto key = b->property("iconKey").toString();
        if (!key.isEmpty())
            b->setIcon(ClassBoardIcons::ui(key));
    }
    refreshOrder();
}

void ClassBoardSettings::open()
{
    auto* options = mDialog->findChild<QComboBox*>("cbPaper");
    auto scene = UBApplication::boardController->activeScene();
    if (scene)
    {
        auto kind = scene->pageBackground();
        if (kind == UBPageBackground::ruled)
            kind = UBSettings::settings()->isSeyesRuledBackground() ? UBPageBackground::cbSeyes : UBPageBackground::cbLines;
        options->setCurrentIndex(options->findData(int(kind)));
    }
    mThemes.at(int(Profile::theme()))->setChecked(true);
    mStack->setCurrentIndex(0);
    mNav.first()->setChecked(true);
    const auto area = mDialog->screen()->availableGeometry().size();
    mDialog->resize(qMin(1300, area.width() - 34), qMin(850, area.height() - 56));
    refreshTheme();
}

QWidget* ClassBoardSettings::activeTab() const
{
    switch (mStack->currentIndex())
    {
    case 0: return mUi->displayTab;
    case 4: return mPen->currentWidget();
    case 5: return mUi->gridTab;
    case 8: return mUi->networkTab;
    case 10: return mAbout->currentWidget();
    default: return nullptr;
    }
}

void ClassBoardSettings::updateReset()
{
    mUi->defaultSettingsButton->setVisible(activeTab() && activeTab() != mUi->creditsTab &&
                                         activeTab() != mUi->thirdPartyLicence);
}


void ClassBoardSettings::buildToolbar(QVBoxLayout* pageLayout)
{
    auto* layout = card(pageLayout);
    auto* side = choice(layout, tr("Position de la barre"), {tr("À droite"), tr("À gauche")},
           Profile::toolbarSide() == Profile::ToolbarSide::Left, [](int id) {
        Profile::setToolbarSide(id ? Profile::ToolbarSide::Left : Profile::ToolbarSide::Right);
    });
    mUi->toolbarDisplayTextCheckBox->setText(tr("Libellés sous les icônes"));
    layout->addWidget(mUi->toolbarDisplayTextCheckBox);
    connect(mUi->toolbarDisplayTextCheckBox, &QCheckBox::toggled, this, &Profile::setShowToolLabels);
    auto* scale = choice(layout, tr("Taille des boutons"), {tr("Standard"), tr("Grande"), tr("Très grande")},
           (Profile::toolbarScale() - 88) / 25, [](int id) { Profile::setToolbarScale(100 + id * 25); });

    mReset.append([side, scale]() {
        side->button(0)->setChecked(true);
        scale->button(1)->setChecked(true);
    });
    auto* order = card(pageLayout);
    auto* title = new QHBoxLayout;
    title->addWidget(label(tr("Ordre des outils"), "cbField"), 1);
    auto* original = tool(tr("Ordre initial"));
    connect(original, &QToolButton::clicked, this, [this]() { Profile::setToolOrder({}); refreshOrder(); });
    title->addWidget(original);
    order->addLayout(title);
    auto* columns = new QHBoxLayout;
    for (int i = 0; i < Profile::toolOrder().size(); ++i)
    {
        auto* col = new QVBoxLayout;
        auto* entry = tool({});
        entry->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        entry->setIconSize(QSize(26, 26));
        entry->setAttribute(Qt::WA_TransparentForMouseEvents);
        entry->setFocusPolicy(Qt::NoFocus);
        col->addWidget(entry);
        mOrder << entry;
        auto* arrows = new QHBoxLayout;
        for (int by : {-1, 1})
        {
            auto* arrow = tool({}, by > 0 ? "next" : "previous");
            arrow->setToolButtonStyle(Qt::ToolButtonIconOnly);
            arrow->setToolTip(by > 0 ? tr("Déplacer à droite") : tr("Déplacer à gauche"));
            arrow->setEnabled(i + by >= 0 && i + by < Profile::toolOrder().size());
            connect(arrow, &QToolButton::clicked, this, [this, i, by]() {
                auto ids = Profile::toolOrder();
                ids.swapItemsAt(i, i + by);
                Profile::setToolOrder(ids);
                refreshOrder();
            });
            arrows->addWidget(arrow);
        }
        col->addLayout(arrows);
        columns->addLayout(col, 1);
    }
    order->addLayout(columns);
    refreshOrder();

    auto* favorites = card(pageLayout);
    auto* showFavoritesBar = option(favorites, tr("Afficher les favoris dans le tiroir Outils"), Profile::showFavoritesBar(), &Profile::setShowFavoritesBar);
    mReset.append([showFavoritesBar]() { showFavoritesBar->setChecked(Profile::showFavoritesBar()); });
    auto* customize = new QPushButton(tr("Personnaliser les outils favoris…"));
    customize->setAutoDefault(false);
    favorites->addWidget(customize, 0, Qt::AlignLeft);
    connect(customize, &QPushButton::clicked, this, [this]() {
        QDialog dialog(mDialog);
        dialog.setWindowTitle(tr("Outils favoris"));
        auto* root = new QVBoxLayout(&dialog);
        auto* grid = new QGridLayout;
        QStringList ids;
        for (const auto& d : ClassBoardDisciplines::all())
            ids.append(d.favorites);
        ids.removeDuplicates();
        const auto current = Profile::effectiveFavorites();
        QList<QCheckBox*> boxes;
        for (int i = 0; i < ids.size(); ++i)
        {
            auto* b = new QCheckBox(ClassBoardDisciplines::favoriteDisplayName(ids.at(i)));
            b->setChecked(current.contains(ids.at(i)));
            b->setMinimumHeight(38);
            grid->addWidget(b, i / 3, i % 3);
            boxes << b;
        }
        root->addLayout(grid);
        auto* automatic = new QPushButton(tr("Suivre mes matières"));
        auto* ok = new QPushButton(tr("Enregistrer"));
        ok->setObjectName("cbPrimary");
        root->addWidget(automatic);
        root->addWidget(ok);
        connect(automatic, &QPushButton::clicked, &dialog, [&]() {
            Profile::setCustomFavorites({});
            dialog.accept();
        });
        connect(ok, &QPushButton::clicked, &dialog, [&]() {
            QStringList result;
            for (int i = 0; i < boxes.size(); ++i)
                if (boxes.at(i)->isChecked())
                    result << ids.at(i);
            Profile::setCustomFavorites(result);
            dialog.accept();
        });
        dialog.exec();
    });
    mUi->toolbarGroupBox->setTitle(tr("Barres des documents et du navigateur"));
    pageLayout->addWidget(mUi->toolbarGroupBox);
    pageLayout->addWidget(mUi->stylusPaletteGroupBox);
}

void ClassBoardSettings::refreshOrder()
{
    const QHash<QString, QString> names = {{"selector", tr("Choisir")}, {"pen", tr("Stylo")},
        {"marker", tr("Surligner")}, {"eraser", tr("Gomme")}, {"text", tr("Texte")},
        {"shapes", tr("Formes")}, {"tools", tr("Outils")}};
    const auto ids = Profile::toolOrder();
    for (int i = 0; i < mOrder.size(); ++i)
    {
        mOrder.at(i)->setIcon(ClassBoardIcons::ui(ids.at(i), ClassBoardTheme::colors().accent));
        mOrder.at(i)->setText(names.value(ids.at(i)));
    }
}

void ClassBoardSettings::buildStorage(QVBoxLayout* pageLayout)
{
    auto* files = card(pageLayout);
    auto* row = new QHBoxLayout;
    row->addWidget(label(tr("Enregistrement automatique"), "cbField"), 1);
    auto* delay = new QSpinBox;
    delay->setRange(0, 1440);
    delay->setSuffix(tr(" min"));
    delay->setSpecialValueText(tr("Désactivé"));
    auto* interval = UBSettings::settings()->autoSaveInterval;
    delay->setValue(interval->get().toInt());
    connect(delay, &QSpinBox::valueChanged, this, [interval](int n) { interval->set(n); });
    row->addWidget(delay);
    files->addLayout(row);
    auto* path = label({}, "cbField");
    auto update = [path]() {
        auto dir = Profile::documentsDirectory();
        path->setText(dir.isEmpty() ? tr("Dossier local par défaut") : QDir::toNativeSeparators(dir));
    };
    update();
    files->addWidget(path);
    files->addWidget(label(tr("Le nouveau dossier sera utilisé au prochain démarrage. Les cours existants resteront dans leur dossier actuel."), "cbCaption"));
    auto* controls = new QHBoxLayout;
    auto* browse = tool(tr("Choisir un dossier…"), "folders");
    auto* restore = tool(tr("Dossier par défaut"));
    controls->addWidget(browse);
    controls->addWidget(restore);
    controls->addStretch();
    files->addLayout(controls);
    connect(browse, &QToolButton::clicked, this, [this, update]() {
        const auto dir = QFileDialog::getExistingDirectory(mDialog, tr("Dossier des cours"), Profile::documentsDirectory());
        if (!dir.isEmpty() && QFileInfo(dir).isWritable())
        {
            Profile::setDocumentsDirectory(dir);
            update();
        }
        else if (!dir.isEmpty())
            QMessageBox::warning(mDialog, tr("Dossier inaccessible"), tr("Vous ne pouvez pas écrire dans ce dossier."));
    });
    connect(restore, &QToolButton::clicked, this, [update]() {
        Profile::setDocumentsDirectory({});
        update();
    });
    pageLayout->addWidget(mUi->documentsGroupBox);
    pageLayout->addWidget(mUi->PDFGroupBox);
}
