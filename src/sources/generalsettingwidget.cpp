/***************************************************************************
//
//    softProjector - an open source media projection software
//    Copyright (C) 2017  Vladislav Kobzar
//
//    This program is free software: you can redistribute it and/or modify
//    it under the terms of the GNU General Public License as published by
//    the Free Software Foundation version 3 of the License.
//
//    This program is distributed in the hope that it will be useful,
//    but WITHOUT ANY WARRANTY; without even the implied warranty of
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//    GNU General Public License for more details.
//
//    You should have received a copy of the GNU General Public License
//    along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
***************************************************************************/

#include "../headers/generalsettingwidget.hpp"
#include "ui_generalsettingwidget.h"
#include <QStandardPaths>
#include <QDir>
#include <QMessageBox>
#include "../headers/ndislidesender.hpp"

static QString darkThemeIniPath()
{
    QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataRoot.isEmpty())
        dataRoot = QDir::homePath() + QDir::separator() + "SoftProjector";

    return QDir(dataRoot).filePath("DarkTheme.ini");
}

GeneralSettingWidget::GeneralSettingWidget(QWidget *parent) : QWidget(parent),
                                                              ui(new Ui::GeneralSettingWidget)
{
    ui->setupUi(this);
    buildFontControls();
}

void GeneralSettingWidget::buildFontControls()
{
    QGroupBox *box = new QGroupBox(tr("Application fonts (operator screen only)"), this);
    QGridLayout *g = new QGridLayout(box);

    spinUiFontScale = new QSpinBox(box);
    spinUiFontScale->setRange(70, 180);
    spinUiFontScale->setSingleStep(10);
    spinUiFontScale->setSuffix(" %");
    spinUiFontScale->setToolTip(tr("Scales the whole operator interface and the Bible/song pane text. "
                                   "Shortcuts: Ctrl+= increase, Ctrl+- decrease, Ctrl+0 reset. "
                                   "Does not change the projected output."));
    QPushButton *resetBtn = new QPushButton(tr("Reset"), box);
    connect(resetBtn, &QPushButton::clicked, this, [this]() { spinUiFontScale->setValue(100); });

    checkUiFontDefault = new QCheckBox(tr("System default"), box);
    comboUiFont = new QFontComboBox(box);

    checkPaneFontSame = new QCheckBox(tr("Same as interface font"), box);
    comboPaneFont = new QFontComboBox(box);
    spinPaneFontSize = new QSpinBox(box);
    spinPaneFontSize->setRange(0, 72);
    spinPaneFontSize->setSpecialValueText(tr("Default"));
    spinPaneFontSize->setSuffix(" pt");
    spinPaneFontSize->setToolTip(tr("Base size at 100 %; the interface size percentage is applied on top."));

    g->addWidget(new QLabel(tr("Interface size:"), box), 0, 0);
    g->addWidget(spinUiFontScale, 0, 1);
    g->addWidget(resetBtn, 0, 2);
    g->addWidget(new QLabel(tr("Interface font:"), box), 1, 0);
    g->addWidget(comboUiFont, 1, 1);
    g->addWidget(checkUiFontDefault, 1, 2);
    g->addWidget(new QLabel(tr("Bible/song text font:"), box), 2, 0);
    g->addWidget(comboPaneFont, 2, 1);
    g->addWidget(checkPaneFontSame, 2, 2);
    g->addWidget(new QLabel(tr("Bible/song text size:"), box), 3, 0);
    g->addWidget(spinPaneFontSize, 3, 1);
    g->setColumnStretch(1, 1);

    connect(checkUiFontDefault, &QCheckBox::toggled, this, [this]() { updateFontControlsEnabled(); });
    connect(checkPaneFontSame, &QCheckBox::toggled, this, [this]() { updateFontControlsEnabled(); });
    connect(ui->checkBoxEnableNdiOutput, &QCheckBox::clicked, this, [this](bool checked) {
        if (checked && !NdiSlideSender::isRuntimeAvailable()) {
            ui->checkBoxEnableNdiOutput->setChecked(false);
            QMessageBox::warning(this, tr("NDI unavailable"), NdiSlideSender::runtimeErrorString());
        }
    });
    // "NDI only" makes sense only while NDI streaming is enabled
    connect(ui->checkBoxEnableNdiOutput, &QCheckBox::toggled,
            ui->checkBoxNdiOnlyOutput, &QCheckBox::setEnabled);

    ui->verticalLayout->insertWidget(0, box);
}

void GeneralSettingWidget::updateFontControlsEnabled()
{
    comboUiFont->setEnabled(!checkUiFontDefault->isChecked());
    comboPaneFont->setEnabled(!checkPaneFontSame->isChecked());
}

GeneralSettingWidget::~GeneralSettingWidget()
{
    delete ui;
}

void GeneralSettingWidget::changeEvent(QEvent *e)
{
    QWidget::changeEvent(e);
    switch (e->type())
    {
    case QEvent::LanguageChange:
        ui->retranslateUi(this);
        break;
    default:
        break;
    }
}

void GeneralSettingWidget::setSettings(GeneralSettings settings)
{
    mySettings = settings;
    loadSettings();
}

void GeneralSettingWidget::loadSettings()
{
    ui->checkBoxDisplayOnTop->setChecked(mySettings.displayIsOnTop);
    ui->checkBoxDisplayCompact->setChecked(mySettings.displayIsCompact);
    ui->checkBoxShowOutputPreview->setChecked(mySettings.showOutputPreview);
    ui->groupBoxCustomNdiOutputResolution->setChecked(mySettings.customNdiOutputResolutionEnabled);
    ui->spinBoxCustomNdiOutputWidth->setValue(qBound(1, mySettings.customNdiOutputWidth, ui->spinBoxCustomNdiOutputWidth->maximum()));
    ui->spinBoxCustomNdiOutputHeight->setValue(qBound(1, mySettings.customNdiOutputHeight, ui->spinBoxCustomNdiOutputHeight->maximum()));
    ui->spinBoxTransitionDurationMs->setValue(qBound(0, mySettings.transitionDurationMs, ui->spinBoxTransitionDurationMs->maximum()));
#ifdef Q_OS_WIN
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", QSettings::NativeFormat);
    if (settings.value("SoftProjectorUseLightTheme") == 0)
        ui->checkBoxUseDarkTheme->setChecked(true);
    else
        ui->checkBoxUseDarkTheme->setChecked(false);
    ui->labelDarkThemeInfo->setToolTip(QDir::toNativeSeparators(darkThemeIniPath()));
#else
    ui->checkBoxUseDarkTheme->setChecked(false);
    ui->checkBoxUseDarkTheme->setEnabled(false);
    ui->checkBoxUseDarkTheme->setToolTip(tr("On this platform the application follows the system Light/Dark appearance."));
    ui->labelDarkThemeInfo->setToolTip(tr("The custom DarkTheme.ini is only used on Windows builds."));
#endif
    ui->checkBoxEnableNdiOutput->setChecked(mySettings.ndiOutputEnabled);
#ifdef HAS_NDI_SDK
    if (!NdiSlideSender::isRuntimeAvailable())
        ui->checkBoxEnableNdiOutput->setChecked(false);
    ui->checkBoxEnableNdiOutput->setEnabled(true);
    ui->groupBoxCustomNdiOutputResolution->setEnabled(true);
    ui->checkBoxEnableNdiOutput->setToolTip(tr("When enabled, SoftProjector publishes slide output as an NDI source for receivers such as OBS."));
#else
    ui->checkBoxEnableNdiOutput->setChecked(false);
    ui->checkBoxEnableNdiOutput->setEnabled(false);
    ui->groupBoxCustomNdiOutputResolution->setChecked(false);
    ui->groupBoxCustomNdiOutputResolution->setEnabled(false);
    ui->checkBoxEnableNdiOutput->setToolTip(tr("NDI output is unavailable in this build because the NDI SDK was not detected during compilation."));
#endif
    ui->checkBoxNdiOnlyOutput->setChecked(mySettings.ndiOnlyOutput);
    ui->checkBoxNdiOnlyOutput->setEnabled(ui->checkBoxEnableNdiOutput->isEnabled()
                                          && ui->checkBoxEnableNdiOutput->isChecked());
    ui->checkBoxDisplayOnStartUp->setChecked(mySettings.displayOnStartUp);

    spinUiFontScale->setValue(qBound(70, mySettings.uiFontScalePercent, 180));
    checkUiFontDefault->setChecked(mySettings.uiFontFamily.isEmpty());
    if (!mySettings.uiFontFamily.isEmpty())
        comboUiFont->setCurrentFont(QFont(mySettings.uiFontFamily));
    checkPaneFontSame->setChecked(mySettings.paneFontFamily.isEmpty());
    if (!mySettings.paneFontFamily.isEmpty())
        comboPaneFont->setCurrentFont(QFont(mySettings.paneFontFamily));
    spinPaneFontSize->setValue(mySettings.paneFontPointSize);
    updateFontControlsEnabled();

    // Load Themes
    loadThemes();
    ui->comboBoxTheme->setCurrentIndex(themeIdList.indexOf(mySettings.currentThemeId));

    // Get display screen infomration
    monitors.clear();

    int screen_count = QApplication::screens().count();
    int i = 1;
    ui->comboBoxDisplayScreen->clear();
    for (QScreen *s : QApplication::screens())
    {
        monitors << QString("%1 - %2x%3").arg(i).arg(s->geometry().width()).arg(s->geometry().height());
        ++i;
    }

    if (screen_count > 1)
    {
        ui->groupBoxDisplayScreen->setEnabled(true);
    }
    else
    {
        ui->groupBoxDisplayScreen->setEnabled(false);
    }

    // Fill display screen comboBoxes
    ui->comboBoxDisplayScreen->clear();
    ui->comboBoxDisplayScreen->addItems(monitors);
    ui->comboBoxDisplayScreen_2->clear();
    ui->comboBoxDisplayScreen_2->addItem(tr("none"));
    ui->comboBoxDisplayScreen_2->addItems(monitors);
    ui->comboBoxDisplayScreen_3->clear();
    ui->comboBoxDisplayScreen_3->addItem(tr("none"));
    ui->comboBoxDisplayScreen_3->addItems(monitors);
    ui->comboBoxDisplayScreen_4->clear();
    ui->comboBoxDisplayScreen_4->addItem(tr("none"));
    ui->comboBoxDisplayScreen_4->addItems(monitors);

    // Set primary display screen
    if (mySettings.displayScreen < 0 || mySettings.displayScreen >= screen_count)
        ui->comboBoxDisplayScreen->setCurrentIndex(0);
    else
        ui->comboBoxDisplayScreen->setCurrentIndex(mySettings.displayScreen);

    // Set secondary display screen
    if (mySettings.displayScreen2 < -1 || mySettings.displayScreen2 >= screen_count)
        ui->comboBoxDisplayScreen_2->setCurrentIndex(0);
    else
        ui->comboBoxDisplayScreen_2->setCurrentIndex(mySettings.displayScreen2 + 1);

    // Set third display screen
    if (mySettings.displayScreen3 < -1 || mySettings.displayScreen3 >= screen_count)
        ui->comboBoxDisplayScreen_3->setCurrentIndex(0);
    else
        ui->comboBoxDisplayScreen_3->setCurrentIndex(mySettings.displayScreen3 + 1);

    // Set fourth display screen
    if (mySettings.displayScreen4 < -1 || mySettings.displayScreen4 >= screen_count)
        ui->comboBoxDisplayScreen_4->setCurrentIndex(0);
    else
        ui->comboBoxDisplayScreen_4->setCurrentIndex(mySettings.displayScreen4 + 1);

    if (screen_count - 1 < 2)
    {
        ui->comboBoxDisplayScreen_2->setCurrentIndex(0);
        ui->comboBoxDisplayScreen_2->setEnabled(false);
        ui->comboBoxDisplayScreen_2->setToolTip("Display unavailable");
    }

    if (ui->comboBoxDisplayScreen_2->currentIndex() == 0)
        ui->comboBoxDisplayScreen_3->setEnabled(false);

    if (screen_count - 1 < 3)
    {
        ui->comboBoxDisplayScreen_3->setCurrentIndex(0);
        ui->comboBoxDisplayScreen_3->setEnabled(false);
        ui->comboBoxDisplayScreen_3->setToolTip("Display unavailable");
    }

    if (screen_count - 1 < 4)
    {
        ui->comboBoxDisplayScreen_4->setCurrentIndex(0);
        ui->comboBoxDisplayScreen_4->setEnabled(false);
        ui->comboBoxDisplayScreen_4->setToolTip("Display unavailable");
    }
    updateSecondaryDisplayScreen();

    // Set Display Controls
    if (screen_count > 1)
        ui->groupBoxDisplayControls->setEnabled(false);
    else
        ui->groupBoxDisplayControls->setEnabled(true);
    ui->comboBoxIconSize->setCurrentIndex(mySettings.displayControls.buttonSize);
    ui->comboBoxControlsAlignV->setCurrentIndex(mySettings.displayControls.alignmentV);
    ui->comboBoxControlsAlignH->setCurrentIndex(mySettings.displayControls.alignmentH);
    ui->horizontalSliderOpacity->setValue(mySettings.displayControls.opacity * 100);
}

void GeneralSettingWidget::loadThemes()
{
    QSqlQuery sq;
    sq.exec("SELECT id, name FROM Themes");
    themeIdList.clear();
    themes.clear();
    while (sq.next())
    {
        themeIdList << sq.value(0).toInt();
        themes << sq.value(1).toString();
    }
    ui->comboBoxTheme->clear();
    ui->comboBoxTheme->addItems(themes);
}

GeneralSettings GeneralSettingWidget::getSettings()
{
    mySettings.displayIsOnTop = ui->checkBoxDisplayOnTop->isChecked();
    mySettings.displayIsCompact = ui->checkBoxDisplayCompact->isChecked();
    mySettings.showOutputPreview = ui->checkBoxShowOutputPreview->isChecked();
    mySettings.useDarkTheme = ui->checkBoxUseDarkTheme->isChecked();
#ifdef HAS_NDI_SDK
    mySettings.ndiOutputEnabled = ui->checkBoxEnableNdiOutput->isChecked();
    mySettings.customNdiOutputResolutionEnabled = ui->groupBoxCustomNdiOutputResolution->isChecked();
    mySettings.ndiOnlyOutput = ui->checkBoxNdiOnlyOutput->isChecked();
#else
    mySettings.ndiOutputEnabled = false;
    mySettings.customNdiOutputResolutionEnabled = false;
    mySettings.ndiOnlyOutput = false;
#endif
    mySettings.customNdiOutputWidth = ui->spinBoxCustomNdiOutputWidth->value();
    mySettings.customNdiOutputHeight = ui->spinBoxCustomNdiOutputHeight->value();
    mySettings.transitionDurationMs = ui->spinBoxTransitionDurationMs->value();
    mySettings.displayOnStartUp = ui->checkBoxDisplayOnStartUp->isChecked();

    mySettings.uiFontScalePercent = spinUiFontScale->value();
    mySettings.uiFontFamily = checkUiFontDefault->isChecked() ? QString() : comboUiFont->currentFont().family();
    mySettings.paneFontFamily = checkPaneFontSame->isChecked() ? QString() : comboPaneFont->currentFont().family();
    mySettings.paneFontPointSize = spinPaneFontSize->value();

    int tmx = ui->comboBoxTheme->currentIndex();
    if (tmx != -1)
        mySettings.currentThemeId = themeIdList.at(tmx);
    else
        mySettings.currentThemeId = 0;

    mySettings.displayScreen = ui->comboBoxDisplayScreen->currentIndex();
    mySettings.displayScreen2 = monitors.indexOf(ui->comboBoxDisplayScreen_2->currentText());
    mySettings.displayScreen3 = monitors.indexOf(ui->comboBoxDisplayScreen_3->currentText());
    mySettings.displayScreen4 = monitors.indexOf(ui->comboBoxDisplayScreen_4->currentText());

    mySettings.displayControls.buttonSize = ui->comboBoxIconSize->currentIndex();
    mySettings.displayControls.alignmentV = ui->comboBoxControlsAlignV->currentIndex();
    mySettings.displayControls.alignmentH = ui->comboBoxControlsAlignH->currentIndex();
    qreal r = ui->horizontalSliderOpacity->value();
    r = r / 100;
    mySettings.displayControls.opacity = r;

    return mySettings;
}

void GeneralSettingWidget::on_pushButtonDefault_clicked()
{
    GeneralSettings g;
    mySettings = g;
    loadSettings();
}

void GeneralSettingWidget::updateSecondaryDisplayScreen()
{
    QString ds1 = ui->comboBoxDisplayScreen->currentText();
    QString ds2 = ui->comboBoxDisplayScreen_2->currentText();
    QString ds3 = ui->comboBoxDisplayScreen_3->currentText();
    QString ds4 = ui->comboBoxDisplayScreen_4->currentText();
    QStringList monitors2 = monitors;
    // Display 2 (ds2)
    monitors2.removeOne(ds1);

    ui->comboBoxDisplayScreen_2->clear();
    ui->comboBoxDisplayScreen_2->addItem(tr("None"));
    ui->comboBoxDisplayScreen_2->addItems(monitors2);

    int i = ui->comboBoxDisplayScreen_2->findText(ds2);
    if (i != -1)
        ui->comboBoxDisplayScreen_2->setCurrentIndex(i);
    else
    {
        ui->comboBoxDisplayScreen_2->setCurrentIndex(0);
        emit setDisp2Use(false);
    }

    // Display 3 (ds3)
    monitors2.removeOne(ds1);
    monitors2.removeOne(ds2);

    ui->comboBoxDisplayScreen_3->clear();
    ui->comboBoxDisplayScreen_3->addItem(tr("None"));
    ui->comboBoxDisplayScreen_3->addItems(monitors2);

    i = ui->comboBoxDisplayScreen_3->findText(ds3);
    if (i != -1)
        ui->comboBoxDisplayScreen_3->setCurrentIndex(i);
    else
    {
        ui->comboBoxDisplayScreen_3->setCurrentIndex(0);
        emit setDisp3Use(false);
    }

    // Display 4 (ds4)
    monitors2.removeOne(ds1);
    monitors2.removeOne(ds2);
    monitors2.removeOne(ds3);

    ui->comboBoxDisplayScreen_4->clear();
    ui->comboBoxDisplayScreen_4->addItem(tr("None"));
    ui->comboBoxDisplayScreen_4->addItems(monitors2);

    i = ui->comboBoxDisplayScreen_4->findText(ds4);
    if (i != -1)
        ui->comboBoxDisplayScreen_4->setCurrentIndex(i);
    else
    {
        ui->comboBoxDisplayScreen_4->setCurrentIndex(0);
        emit setDisp4Use(false);
    }
}

void GeneralSettingWidget::on_comboBoxDisplayScreen_textActivated(const QString &arg1)
{
    updateSecondaryDisplayScreen();
}

void GeneralSettingWidget::on_comboBoxDisplayScreen_2_activated(int index)
{
    updateSecondaryDisplayScreen();
    int screen_count = QGuiApplication::screens().count();
    if (index <= 0)
    {
        emit setDisp2Use(false);
        ui->comboBoxDisplayScreen_3->setEnabled(false);
    }
    else
    {
        emit setDisp2Use(true);
        if (screen_count - 1 >= 3)
            ui->comboBoxDisplayScreen_3->setEnabled(true);
    }
}

void GeneralSettingWidget::on_comboBoxDisplayScreen_3_activated(int index)
{
    updateSecondaryDisplayScreen();
    int screen_count = QGuiApplication::screens().count();
    if (index <= 0)
    {
        emit setDisp3Use(false);
        ui->comboBoxDisplayScreen_4->setEnabled(false);
    }

    else
    {
        emit setDisp3Use(true);
        if (screen_count - 1 >= 4)
            ui->comboBoxDisplayScreen_4->setEnabled(true);
    }
}

void GeneralSettingWidget::on_comboBoxDisplayScreen_4_activated(int index)
{
    if (index <= 0)
        emit setDisp4Use(false);
    else
        emit setDisp4Use(true);
}

void GeneralSettingWidget::on_pushButtonAddTheme_clicked()
{
    Theme tm;
    ThemeInfo tmi;
    int nId;

    AddSongbookDialog theme_dia;
    theme_dia.setWindowTitle(tr("Edit Theme"));
    theme_dia.setWindowText(tr("Theme Name:"), tr("Comments:"));
    theme_dia.setSongbook(tr("Default"), tr("This theme will contain program default settings."));
    int ret = theme_dia.exec();
    switch (ret)
    {
    case AddSongbookDialog::Accepted:
        tmi.name = theme_dia.title;
        tmi.comments = theme_dia.info;
        tm.setThemeInfo(tmi);
        tm.saveThemeNew();
        nId = tm.getThemeId();

        loadThemes();

        ui->comboBoxTheme->setCurrentIndex(themeIdList.indexOf(nId));
        emit themeChanged(nId);

        break;
    case AddSongbookDialog::Rejected:
        break;
    }
}

void GeneralSettingWidget::on_comboBoxTheme_activated(int index)
{
    emit themeChanged(themeIdList.at(index));
}

void GeneralSettingWidget::on_checkBoxUseDarkTheme_clicked()
{
#ifdef Q_OS_WIN
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", QSettings::NativeFormat);
    if (ui->checkBoxUseDarkTheme->isChecked())
        settings.setValue("SoftProjectorUseLightTheme", 0);
    else
        settings.setValue("SoftProjectorUseLightTheme", 1);
#else
    ui->checkBoxUseDarkTheme->setChecked(false);
#endif
    QMessageBox msgBox;
#ifdef Q_OS_WIN
    msgBox.setText("Re-launch the application for the changes to take place.");
#else
    msgBox.setText(tr("The custom dark theme is only used on Windows builds. On this platform the application follows the system Light/Dark appearance."));
#endif
    msgBox.exec();
}
