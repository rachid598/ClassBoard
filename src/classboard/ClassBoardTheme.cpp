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

#include "ClassBoardTheme.h"

#include "ClassBoardProfile.h"

#include "core/UBSettings.h"
#include "frameworks/UBFileSystemUtils.h"
#include "frameworks/UBPlatformUtils.h"

#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QStyleFactory>
#include <QStyleHints>
#include <QSvgRenderer>

bool ClassBoardTheme::isDark()
{
    switch (ClassBoardProfile::theme())
    {
    case ClassBoardProfile::Theme::Dark:
        return true;
    case ClassBoardProfile::Theme::System:
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#else
        return false;
#endif
    case ClassBoardProfile::Theme::Light:
    default:
        return false;
    }
}

ClassBoardTheme::Colors ClassBoardTheme::colors()
{
    Colors c;

    if (isDark())
    {
        c.window        = QColor("#141C30");
        c.surface       = QColor("#212B42");
        c.surfaceAlt    = QColor("#2D3853");
        c.border        = QColor("#38445B");
        c.text          = QColor("#EDF2FF");
        c.textSecondary = QColor("#A9B5CE");
        c.accent        = QColor("#ACA6FF");
        c.accentText    = QColor("#141C30");
        c.accentSoft    = QColor("#39365F");
        c.danger        = QColor("#FB7185");
    }
    else
    {
        c.window        = QColor("#F5F7FC");
        c.surface       = QColor("#FFFFFF");
        c.surfaceAlt    = QColor("#F1F3FA");
        c.border        = QColor("#E2E6F0");
        c.text          = QColor("#192542");
        c.textSecondary = QColor("#646F88");
        c.accent        = QColor("#5341DF");
        c.accentText    = QColor("#FFFFFF");
        c.accentSoft    = QColor("#EEECFF");
        c.danger        = QColor("#E11D48");
    }

    if (ClassBoardProfile::highContrast())
    {
        c.textSecondary = c.text;
        c.border = isDark() ? QColor("#8595B8") : QColor("#808CA5");
    }
    return c;
}

QString ClassBoardTheme::colorName(const QColor& color)
{
    if (color.alpha() == 255)
        return color.name();

    return QString("rgba(%1, %2, %3, %4)").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha());
}

void ClassBoardTheme::apply()
{
    const bool dark = isDark();
    const Colors c = colors();

    static const int normal = QFontDatabase::addApplicationFont(":/classboard/ui/Manrope-SemiBold.ttf");
    static const int heavy = QFontDatabase::addApplicationFont(":/classboard/ui/Manrope-ExtraBold.ttf");
    Q_UNUSED(normal);
    Q_UNUSED(heavy);
    if (QApplication::style()->objectName().compare("fusion", Qt::CaseInsensitive) != 0)
    {
        QApplication::setStyle(QStyleFactory::create("fusion"));
    }

    QPalette palette = QApplication::style()->standardPalette();

    if (dark)
    {
        palette.setColor(QPalette::Window, c.surface);
        palette.setColor(QPalette::WindowText, c.text);
        palette.setColor(QPalette::Base, c.window);
        palette.setColor(QPalette::AlternateBase, c.surfaceAlt);
        palette.setColor(QPalette::ToolTipBase, c.surfaceAlt);
        palette.setColor(QPalette::ToolTipText, c.text);
        palette.setColor(QPalette::Text, c.text);
        palette.setColor(QPalette::Button, c.surfaceAlt);
        palette.setColor(QPalette::ButtonText, c.text);
        palette.setColor(QPalette::BrightText, Qt::white);
        palette.setColor(QPalette::PlaceholderText, c.textSecondary);
        palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#7A8896"));
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#7A8896"));
        palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#7A8896"));
    }

    palette.setColor(QPalette::Highlight, c.accent);
    palette.setColor(QPalette::HighlightedText, c.accentText);
    palette.setColor(QPalette::Link, c.accent);
    QApplication::setPalette(palette);

    // Palettes flottantes du moteur OpenBoard (barre d'outils, couleurs...)
    UBSettings::paletteColor = dark ? QColor(35, 43, 50, 244) : QColor(255, 255, 255, 246);
    UBSettings::opaquePaletteColor = dark ? QColor(35, 43, 50, 252) : QColor(255, 255, 255, 252);

    // Feuille de style globale
    const QString etc = UBPlatformUtils::applicationEtcDirectory();
    QString css = UBFileSystemUtils::readTextFile(etc + "/ClassBoard.css");

    if (dark)
        css += "\n" + UBFileSystemUtils::readTextFile(etc + "/ClassBoard-dark.css");

    css += QStringLiteral(R"(
        QDialog, QMenu, QToolBar, QToolButton, QPushButton, QComboBox,
        QDialog QLabel, QTreeView, QTabBar, QGroupBox, QCheckBox, QRadioButton {
            font-family: "Manrope"; font-size: %9px; font-weight: 600;
        }
        QMenu, QDialog, QMessageBox { background: %1; color: %2; }
        QMenu { padding: 10px; border: 1px solid %3; border-radius: 16px; }
        QMenu::item { color: %2; border-radius: 10px; padding: 12px 30px 12px 16px; }
        QMenu::item:selected, QToolButton:checked, QTabBar::tab:selected {
            background: %4; color: %5;
        }
        QMenu::item:disabled { color: %6; }
        QMenu::separator { height: 1px; margin: 6px; background: %3; }
        QToolBar, QToolBar QToolBar { background: %1; border: none; spacing: 4px; padding: 4px; }
        QToolBar QToolButton { font-weight: 600; color: %2; height: 44px; margin: 2px; padding: 3px 8px; border-radius: 12px; }
        QToolBar QToolButton:hover, QToolButton#cbAction:hover, QPushButton:hover { background: %7; }
        QToolBar QToolButton:checked, QPushButton:checked { background: %4; color: %5; }
        QPushButton, QComboBox, QDialog QLineEdit, QLineEdit#cbSearch, QLineEdit#ubWebBrowserLineEdit, QSpinBox {
            background: %1; color: %2; border: 1px solid %3; padding: 6px 12px; min-height: 28px; border-radius: 11px;
        }
        QPushButton:default, QPushButton#cbPrimary, QToolButton#cbPrimary {
            color: white; background: #5644DF; border: none; border-radius: 12px; min-height: 32px;
            padding: 6px 16px; font-weight: 800;
        }
        QPushButton#cbPrimary:hover, QToolButton#cbPrimary:hover { background: #4636CB; }
        QPushButton:disabled, QToolButton:disabled, QToolBar QToolButton:disabled { color: %6; }
        QToolButton#cbAction { border: none; border-radius: 12px; padding: 6px; color: %2; }
        QToolButton#cbAction:checked { color: %5; background: %4; }
        QTreeView, QListWidget { background: %1; color: %2; border: none; }
        QTreeView::item { padding: 7px 3px; border-radius: 8px; }
        QTreeView::item:selected, QTreeView::branch:selected, QListWidget::item:selected {
            background: %4; color: %5;
        }
        QTabWidget::pane { border: 1px solid %3; background: %1; border-radius: 14px; }
        QTabBar::tab { color: %6; min-height: 30px; border-radius: 10px; }
        QSlider::sub-page:horizontal { background: %5; }
        QSlider::handle:horizontal { border-color: %5; }
        QFrame#cbSheet, QWidget#cbPanel { background: %1; border-radius: 20px; border: 1px solid %3; }
        QLabel#cbHeading { font-family: "Manrope"; font-size: 26px; font-weight: 800; color: %2; }
        QLabel#cbCaption { font-family: "Manrope"; color: %6; font-size: %9px; }
        QWidget#cbBase, QDialog#cbSettings { background: %8; }
        QWidget#cbSidebar, QFrame#cbHeadingBar, QWidget#topLeftWidget { background: %1; border: 1px solid %3; }
        QWidget#cbSidebar QToolButton#cbAction { text-align: left; padding-left: 12px; }
        QDialog#cbSettings QGroupBox {
            background: %1; color: %2; border: 1px solid %3; padding: 22px 14px 12px 14px;
            margin-top: 16px; border-radius: 16px; font-weight: 800;
        }
        QDialog#cbSettings QGroupBox::title { subcontrol-origin: margin; left: 18px; padding: 1px 5px; }
        QDialog#cbSettings QCheckBox, QDialog#cbSettings QRadioButton { min-height: 28px; spacing: 10px; }
        QDialog#cbSettings QLabel#cbField { color: %2; }
        QDialog#cbSettings QLabel, QDialog#cbSettings QCheckBox, QDialog#cbSettings QRadioButton { background: transparent; color: %2; }
        QDialog#cbSettings QLabel#darkBackgroundLabel, QDialog#cbSettings QLabel#crossColorDarkBackgroundLabel { color: white; }
        QDialog#cbSettings QLabel#lightBackgroundLabel, QDialog#cbSettings QLabel#crossColorLightBackgroundLabel { color: #192542; }
        QDialog#cbSettings QCheckBox::indicator, QDialog#cbSettings QRadioButton::indicator {
            width: 18px; height: 18px; background: %1; border: 2px solid %6; border-radius: 6px;
        }
        QDialog#cbSettings QRadioButton::indicator { border-radius: 11px; }
        QDialog#cbSettings QCheckBox::indicator:checked, QDialog#cbSettings QRadioButton::indicator:checked {
            background: #5644DF; border-color: #5644DF; image: url(:/classboard/ui/check-white.svg);
        }
        QListWidget#cbFolders { font-family: "Manrope"; font-size: %9px; font-weight: 600; }
        QListWidget#cbFolders::item { height: 44px; border-radius: 12px; padding-left: 8px; }
        QListWidget#cbFolders::item:hover { background: %7; }
        QListWidget#cbFolders::item:selected { background: %4; color: %5; }
        QLabel#cbPanelTitle { color: %2; font-family: "Manrope"; font-size: 19px; font-weight: 800; padding-left: 9px; }
        QListView#FeatureList, QListView#PathList { background: %1; color: %2; border: 0; font-family: "Manrope"; font-size: 14px; }
        QListView#FeatureList::item, QToolButton#cbCaptureChoice {
            background: %1; color: %2; border-radius: 14px; margin: 3px; border: 1px solid %3;
        }
        QListView#FeatureList::item:hover, QListView#FeatureList::item:selected, QToolButton#cbCaptureChoice:hover {
            background: %4; border: 1px solid %5; color: %5;
        }
        QListWidget#cbCards { background: %8; border: 0; }
        QToolTip { color: %2; background: %1; border: 1px solid %3; padding: 8px; }
    )").arg(c.surface.name(), c.text.name(), c.border.name(), c.accentSoft.name(), c.accent.name(),
            c.textSecondary.name(), c.surfaceAlt.name(), c.window.name(),
            ClassBoardProfile::largeText() ? "17" : "15");
    qApp->setStyleSheet(css);
}

QSize ClassBoardTheme::scaledIconSize(int baseSize)
{
    const int size = qRound(baseSize * ClassBoardProfile::toolbarScale() / 100.0);
    return QSize(size, size);
}

QIcon ClassBoardTheme::tintedIcon(const QString& svgResource, const QColor& color, int size)
{
    QFile file(svgResource);

    if (!file.open(QIODevice::ReadOnly))
        return QIcon();

    QByteArray svg = file.readAll();
    svg.replace("currentColor", color.name().toLatin1());

    QSvgRenderer renderer(svg);
    QIcon icon;

    for (int scale : {1, 2})
    {
        QPixmap pixmap(size * scale, size * scale);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        renderer.render(&painter);
        painter.end();
        pixmap.setDevicePixelRatio(scale);
        icon.addPixmap(pixmap);
    }

    return icon;
}

QIcon ClassBoardTheme::duotoneIcon(const QString& svgResource, const QColor& fgColor, const QColor& bgColor,
                                   int size, int cornerRadius)
{
    QFile file(svgResource);

    if (!file.open(QIODevice::ReadOnly))
        return QIcon();

    QByteArray svg = file.readAll();
    svg.replace("currentColor", fgColor.name().toLatin1());
    QSvgRenderer renderer(svg);

    QIcon icon;
    for (int scale : {1, 2})
    {
        const int px = size * scale;
        QPixmap pixmap(px, px);
        pixmap.fill(Qt::transparent);

        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);

        painter.setPen(Qt::NoPen);
        painter.setBrush(bgColor);
        const qreal r = cornerRadius * scale;
        painter.drawRoundedRect(QRectF(0, 0, px, px), r, r);

        const qreal glyphSize = px * 0.54;
        const qreal offset = (px - glyphSize) / 2.0;
        renderer.render(&painter, QRectF(offset, offset, glyphSize, glyphSize));
        painter.end();

        pixmap.setDevicePixelRatio(scale);
        icon.addPixmap(pixmap);
    }

    return icon;
}

QString ClassBoardTheme::dialogStyleSheet()
{
    const Colors c = colors();

    QString css = QStringLiteral(R"(
        QDialog#ClassBoardSetupDialog { background: %1; }
        QWidget#cbCard { background: %2; border: 1px solid %4; border-radius: 26px; }
        QLabel { color: %5; background: transparent; }
        QLabel#cbTitle { font-size: 28px; font-weight: 800; letter-spacing: -0.3px; }
        QLabel#cbSubtitle { font-size: 15px; color: %6; }
        QLabel#cbSection { font-size: 16px; font-weight: 700; }
        QLabel#cbHint { font-size: 13px; color: %6; }
        QLabel#cbStep { font-size: 13px; color: %6; font-weight: 600; }
        QToolButton#cbDiscipline {
            background: %2; color: %5; border: 1.5px solid %4; border-radius: 18px;
            font-size: 14px; font-weight: 600; padding: 12px 8px 10px 8px;
        }
        QToolButton#cbDiscipline:hover { background: %3; border-color: %7; }
        QToolButton#cbDiscipline:checked { background: %8; border: 2px solid %7; color: %5; }
        QPushButton {
            min-height: 44px; padding: 0 22px; border-radius: 22px; font-size: 15px; font-weight: 600;
            background: %2; color: %5; border: 1px solid %4;
        }
        QPushButton:hover { background: %3; }
        QPushButton#cbPrimary { background: %7; color: %9; border: none; padding: 0 28px; }
        QPushButton#cbPrimary:hover { background: #4338CA; }
        QPushButton#cbPrimary:disabled { background: %4; color: %6; }
        QPushButton#cbGhost { background: transparent; border: none; color: %6; padding: 0 14px; }
        QPushButton#cbGhost:hover { color: %5; background: %3; }
        QPushButton#cbDanger { color: %10; border-color: %4; }
        QPushButton#cbNav { min-height: 40px; padding: 0 20px; border-radius: 20px; }
        QPushButton#cbNav:checked { background: %8; color: %7; border: 1.5px solid %7; }
        QRadioButton, QCheckBox { color: %5; font-size: 15px; spacing: 10px; min-height: 34px; }
        QRadioButton::indicator, QCheckBox::indicator { width: 22px; height: 22px; }
        QListWidget { background: %2; color: %5; border: 1px solid %4; border-radius: 14px; font-size: 14px; }
        QListWidget::item { min-height: 42px; padding-left: 8px; }
        QListWidget::item:selected { background: %8; color: %5; }
    )");

    return css.arg(colorName(c.window), colorName(c.surface), colorName(c.surfaceAlt), colorName(c.border),
                   colorName(c.text), colorName(c.textSecondary), colorName(c.accent), colorName(c.accentSoft),
                   colorName(c.accentText))
              .arg(colorName(c.danger));
}
