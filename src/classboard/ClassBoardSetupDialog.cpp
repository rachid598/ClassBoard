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

#include "ClassBoardSetupDialog.h"

#include "ClassBoardDisciplines.h"
#include "ClassBoardProfile.h"
#include "ClassBoardTheme.h"

#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScreen>
#include <QScrollArea>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{


    struct PalettePair { QColor fg; QColor bg; };

    PalettePair disciplinePalette(const QString& id)
    {
        if (id == "anglais")         return {QColor("#4F46E5"), QColor("#EEF2FF")};
        if (id == "francais")        return {QColor("#2563EB"), QColor("#DBEAFE")};
        if (id == "histoire-geo")    return {QColor("#EA580C"), QColor("#FFEDD5")};
        if (id == "langues")         return {QColor("#D97706"), QColor("#FEF3C7")};
        if (id == "svt")             return {QColor("#059669"), QColor("#D1FAE5")};
        if (id == "physique-chimie") return {QColor("#DB2777"), QColor("#FCE7F3")};
        if (id == "math")            return {QColor("#9333EA"), QColor("#F3E8FF")};
        if (id == "technologie")     return {QColor("#0284C7"), QColor("#E0F2FE")};
        if (id == "arts-plastiques") return {QColor("#E11D48"), QColor("#FFE4E6")};
        if (id == "musique")         return {QColor("#7C3AED"), QColor("#EDE9FE")};
        if (id == "eps")             return {QColor("#16A34A"), QColor("#DCFCE7")};
        if (id == "general")         return {QColor("#D97706"), QColor("#FEF3C7")};
        if (id == "segpa")           return {QColor("#0D9488"), QColor("#CCFBF1")};
        if (id == "ulis")            return {QColor("#7C3AED"), QColor("#F3E8FF")};
        return {QColor("#475569"), QColor("#F1F5F9")};
    }

    QString shortDisciplineName(const ClassBoardDiscipline& d)
    {
        if (d.id == "histoire-geo")    return QObject::tr("Histoire-Géo");
        if (d.id == "langues")         return QObject::tr("Autres langues");
        if (d.id == "general")         return QObject::tr("Polyvalent");
        if (d.id == "arts-plastiques") return QObject::tr("Arts plastiques");
        if (d.id == "musique")         return QObject::tr("Musique");
        if (d.id == "autre")           return QObject::tr("Autres");
        return d.displayName();
    }

    QIcon disciplineBadgeIcon(const ClassBoardDiscipline& d)
    {
        const PalettePair pal = disciplinePalette(d.id);
        const bool dark = ClassBoardTheme::isDark();
        const QColor bgOff = dark ? QColor(pal.fg.red(), pal.fg.green(), pal.fg.blue(), 48) : pal.bg;
        const QColor fgOff = dark ? pal.fg.lighter(135) : pal.fg;

        const QIcon off = ClassBoardTheme::duotoneIcon(d.icon, fgOff, bgOff, 46, 14);
        const QIcon on = ClassBoardTheme::duotoneIcon(d.icon, QColor("#FFFFFF"), pal.fg, 46, 14);

        QIcon icon;
        for (const QSize& size : off.availableSizes())
            icon.addPixmap(off.pixmap(size), QIcon::Normal, QIcon::Off);
        for (const QSize& size : on.availableSizes())
            icon.addPixmap(on.pixmap(size), QIcon::Normal, QIcon::On);
        return icon;
    }
}

ClassBoardSetupDialog::ClassBoardSetupDialog(QWidget* parent)
    : QDialog(parent)
{
    setObjectName("ClassBoardSetupDialog");
    setWindowTitle(tr("Bienvenue sur ClassBoard"));
    setWindowIcon(QIcon(":/images/ClassBoard.png"));
    setStyleSheet(ClassBoardTheme::dialogStyleSheet());
    setModal(true);
    const auto area = screen()->availableGeometry().size();
    resize(qMin(1160, area.width() - 24), qMin(790, area.height() - 56));

    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(28, 24, 28, 24);

    QWidget* card = new QWidget(this);
    card->setObjectName("cbCard");
    card->setAttribute(Qt::WA_StyledBackground, true);

    QGraphicsDropShadowEffect* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(36);
    shadow->setOffset(0, 10);
    shadow->setColor(QColor(15, 23, 42, 32));
    card->setGraphicsEffect(shadow);
    outer->addWidget(card);

    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->setContentsMargins(38, 30, 38, 26);
    layout->setSpacing(20);

    layout->addWidget(buildHeader());

    auto* scroll = new QScrollArea(card);
    scroll->setStyleSheet("QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; border: 0; }");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(buildDisciplinesPage());
    layout->addWidget(scroll, 1);

    layout->addWidget(buildFooter());

    loadFromProfile();
    updateState();
}

bool ClassBoardSetupDialog::runFirstLaunchIfNeeded()
{
    if (ClassBoardProfile::isFirstRunCompleted())
        return false;

    if (qEnvironmentVariableIntValue("CLASSBOARD_SKIP_FIRST_RUN") == 1)
        return false;

    ClassBoardSetupDialog dialog;
    dialog.exec();

    ClassBoardProfile::setFirstRunCompleted(true);
    return true;
}

QWidget* ClassBoardSetupDialog::buildHeader()
{
    QWidget* header = new QWidget(this);
    QHBoxLayout* row = new QHBoxLayout(header);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(12);

    QLabel* logo = new QLabel(header);
    logo->setPixmap(QIcon(":/images/ClassBoard.png").pixmap(42, 42));
    row->addWidget(logo);

    auto* name = new QLabel(tr("ClassBoard"), header);
    name->setStyleSheet("font-size: 19px; font-weight: 800;");
    row->addWidget(name);
    row->addStretch();
    auto* skipBtn = new QPushButton(tr("Passer cette étape"), header);
    skipBtn->setObjectName("cbGhost");
    connect(skipBtn, &QPushButton::clicked, this, &ClassBoardSetupDialog::skip);
    row->addWidget(skipBtn);
    return header;
}

QWidget* ClassBoardSetupDialog::buildDisciplinesPage()
{
    QWidget* page = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    QLabel* title = new QLabel(tr("Quelles matières enseignez-vous ?"), page);
    title->setObjectName("cbTitle");
    layout->addWidget(title);

    auto* subtitle = new QLabel(tr("Vos outils préférés seront à portée de main. Vous pourrez modifier ce choix dans les paramètres."), page);
    subtitle->setObjectName("cbSubtitle");
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);
    layout->addSpacing(10);

    QGridLayout* grid = new QGridLayout();
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);

    auto list = ClassBoardDisciplines::all();
    list.move(0, 11); // Polyvalent, après les matières.

    for (int i = 0; i < list.size(); ++i)
    {
        const ClassBoardDiscipline& d = list.at(i);
        QToolButton* button = new QToolButton(page);
        button->setObjectName("cbDiscipline");
        button->setCheckable(true);
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIcon(disciplineBadgeIcon(d));
        button->setIconSize(QSize(46, 46));
        button->setText(shortDisciplineName(d));
        button->setToolTip(d.displayName());
        button->setAccessibleName(d.displayName());
        button->setMinimumSize(141, 98);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QToolButton::toggled, this, &ClassBoardSetupDialog::updateState);

        grid->addWidget(button, i / 5, i % 5);
        mDisciplineButtons.insert(d.id, button);
    }

    layout->addLayout(grid, 1);

    return page;
}

QWidget* ClassBoardSetupDialog::buildFooter()
{
    auto* footer = new QWidget(this);
    auto* row = new QHBoxLayout(footer);
    row->setContentsMargins(0, 0, 0, 0);
    mSelectionSummary = new QLabel(footer);
    mSelectionSummary->setObjectName("cbHint");
    mSelectionSummary->setWordWrap(true);
    row->addWidget(mSelectionSummary, 1);
    auto* open = new QPushButton(tr("Ouvrir le tableau  →"), footer);
    open->setObjectName("cbPrimary");
    open->setDefault(true);
    connect(open, &QPushButton::clicked, this, &ClassBoardSetupDialog::saveAndClose);
    row->addWidget(open);
    return footer;
}

QStringList ClassBoardSetupDialog::selectedDisciplines() const
{
    QStringList ids;
    for (const ClassBoardDiscipline& d : ClassBoardDisciplines::all())
    {
        QToolButton* button = mDisciplineButtons.value(d.id);
        if (button && button->isChecked())
            ids << d.id;
    }
    return ids;
}

void ClassBoardSetupDialog::loadFromProfile()
{
    const QStringList disciplines = ClassBoardProfile::disciplines();
    for (auto it = mDisciplineButtons.cbegin(); it != mDisciplineButtons.cend(); ++it)
        it.value()->setChecked(disciplines.contains(it.key()));

}

void ClassBoardSetupDialog::updateState()
{
    const int count = selectedDisciplines().size();
    mSelectionSummary->setText(count == 0 ? tr("Sans sélection, vous aurez un profil polyvalent.") :
                               count == 1 ? tr("✓  1 matière sélectionnée") :
                                            tr("✓  %1 matières sélectionnées").arg(count));
}

void ClassBoardSetupDialog::skip()
{
    ClassBoardProfile::setFirstRunCompleted(true);
    reject();
}

void ClassBoardSetupDialog::saveAndClose()
{
    ClassBoardProfile::setDisciplines(selectedDisciplines());
    ClassBoardProfile::setFirstRunCompleted(true);
    accept();
}
