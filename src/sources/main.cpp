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

#include <QApplication>
#include <QIcon>
#include <QMessageBox>
#include <QtSql>
#include <QStyleFactory>
#include <QProxyStyle>
#include <QStyleOptionSlider>
#include <QPainter>
#include "../headers/softprojector.hpp"
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include "../headers/startuplogger.hpp"

// Definitions for database versions 'dbVer' numbers
// x - Official release. ex: 2 - for SoftProjector 2
// xxx - Official sub realeas. ex: 201 - for SoftProjector 2.01
// 990xxx - Development release. ex: 990206 - for SoftProjector 2 Development Build 6 (2db6)
int const dbVer = 2;

// Fusion-based style for the dark theme: scroll bar groove (background track)
// is drawn darker than the handle and arrow buttons, and pure black on hover.
class DarkScrollBarStyle : public QProxyStyle
{
public:
    using QProxyStyle::QProxyStyle;

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option,
                            QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if (control == CC_ScrollBar) {
            if (const auto *sb = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
                QStyleOptionSlider opt(*sb);
                if (opt.subControls & SC_ScrollBarGroove) {
                    const QRect groove = subControlRect(CC_ScrollBar, &opt, SC_ScrollBarGroove, widget);
                    const bool hovered = opt.state & State_MouseOver;
                    painter->fillRect(groove, hovered ? QColor(Qt::black)
                                                      : opt.palette.color(QPalette::Window).darker(160));
                    opt.subControls &= ~SC_ScrollBarGroove;
                }
                QProxyStyle::drawComplexControl(control, &opt, painter, widget);
                return;
            }
        }
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }
};

static QString darkThemeIniPath()
{
    QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataRoot.isEmpty())
        dataRoot = QDir::homePath() + QDir::separator() + "SoftProjector";

    QDir dataDir(dataRoot);
    if (!dataDir.exists())
        dataDir.mkpath(".");

    return dataDir.filePath("DarkTheme.ini");
}

bool connect(QString database_file)
{
    database_file += "spData.sqlite";
    bool database_exists = ( QFile::exists(database_file) );

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(database_file);
    if (!db.open())
    {
        QMessageBox mb;
        mb.setText("spData Error"
                   "Could not connect to the database spData.sqlite!\n\n"
                   "Following Errors:\n"
                   + db.lastError().databaseText() + "\n"
                   + db.lastError().driverText() +"\n"
                   + db.databaseName()
                   + "\n\nThis is a Fatal Error. Please make sure that all QtSql libraries are inlcuded."
                   "\nThe program will terminate");
        mb.setWindowTitle("Database Connection Error");
        mb.setIcon(QMessageBox::Critical);
        mb.exec();
        return false;
    }
    else
    {
        // If no files exited, then database has been created now we need to fill it
        if(!database_exists)
        {
            QSqlQuery sq;
            sq.exec(QString("PRAGMA user_version = %1").arg(dbVer));
            sq.exec("CREATE TABLE 'Announcements' ('id' INTEGER PRIMARY KEY  AUTOINCREMENT  NOT NULL  UNIQUE , "
                    "'title' TEXT, 'text' TEXT, 'usePrivate' BOOL, 'useAuto' BOOL, 'loop' BOOL, 'slideTime' INTEGER, "
                    "'useBackground' BOOL, 'backgoundPath' TEXT, 'font' TEXT, 'color' TEXT, 'alignment' TEXT)");
            sq.exec("CREATE TABLE 'BibleBooks' ('bible_id' INTEGER, 'id' INTEGER, 'book_name' "
                    "TEXT, 'chapter_count' INTEGER DEFAULT 0)");
            sq.exec("CREATE TABLE 'BibleVerse' ('verse_id' TEXT, 'bible_id' TEXT, 'book' TEXT, "
                    "'chapter' INTEGER, 'verse' INTEGER, 'verse_text' TEXT)");
            sq.exec("CREATE TABLE 'BibleVersions' ('id' INTEGER PRIMARY KEY  AUTOINCREMENT  NOT NULL, "
                    "'bible_name' TEXT, 'abbreviation' TEXT, 'information' TEXT, 'right_to_left' INTEGER DEFAULT 0)");
            sq.exec("CREATE TABLE 'Media' ('long_path' TEXT, 'short_path' TEXT)");
            sq.exec("CREATE TABLE 'Settings' ('type' TEXT, 'sets' TEXT)");
            sq.exec("CREATE TABLE 'SlideShows' ('id' INTEGER PRIMARY KEY  AUTOINCREMENT  NOT NULL , 'name' TEXT, 'info' TEXT)");
            sq.exec("CREATE TABLE 'Slides' ('id' INTEGER PRIMARY KEY  AUTOINCREMENT  NOT NULL , "
                    "'ss_id' INTEGER, 'p_order' INTEGER, 'name' TEXT, 'path' TEXT, "
                    "'pix' BLOB, 'pix_small' BLOB, 'pix_prev' BLOB)");
            sq.exec("CREATE TABLE 'Songbooks' ('id' INTEGER PRIMARY KEY  AUTOINCREMENT  NOT NULL , 'name' TEXT, 'info' TEXT)");
            sq.exec("CREATE TABLE 'Songs' ('id' INTEGER PRIMARY KEY  AUTOINCREMENT  NOT NULL , "
                    "'songbook_id' INTEGER, 'number' INTEGER, 'title' TEXT, 'category' INTEGER DEFAULT 0, "
                    "'tune' TEXT, 'words' TEXT, 'music' TEXT, 'song_text' TEXT, 'notes' TEXT, "
                    "'use_private' BOOL, 'alignment_v' INTEGER, 'alignment_h' INTEGER, 'color' INTEGER, 'font' TEXT, "
                    "'info_color' INTEGER, 'info_font' TEXT, 'ending_color' INTEGER, 'ending_font' TEXT, "
                    "'use_background' BOOL, 'background_name' TEXT, 'background' BLOB, 'count' INTEGER DEFAULT 0, 'date' TEXT)");
            sq.exec("CREATE TABLE 'ThemeAnnounce' ('theme_id' INTEGER, 'disp' INTEGER, 'use_shadow' BOOL, 'use_fading' BOOL, "
                    "'use_blur_shadow' BOOL, 'use_background' BOOL, 'background_name' TEXT, 'background' BLOB, 'text_font' TEXT, "
                    "'text_color' INTEGER, 'text_align_v' INTEGER, 'text_align_h' INTEGER, 'use_disp_1' BOOL)");
            sq.exec("CREATE TABLE 'ThemeBible' ('theme_id' INTEGER, 'disp' INTEGER, 'use_shadow' BOOL, 'use_fading' BOOL, "
                    "'use_blur_shadow' BOOL, 'use_background' BOOL, 'background_name' TEXT, 'background' BLOB, 'text_font' TEXT, "
                    "'text_color' INTEGER, 'text_align_v' INTEGER, 'text_align_h' INTEGER, 'caption_font' TEXT, "
                    "'caption_color' INTEGER, 'caption_align' INTEGER, 'caption_position' INTEGER, 'use_abbr' BOOL, "
                    "'screen_use' INTEGER, 'screen_position' INTEGER, 'use_disp_1' BOOL, "
                    "'add_background_color_to_text' BOOL, 'text_rec_background_color' INTEGER, 'text_gen_background_color' INTEGER)");
            sq.exec("CREATE TABLE 'ThemePassive' ('theme_id' INTEGER, 'disp' INTEGER, 'use_background' BOOL, "
                    "'background_name' TEXT, 'background' BLOB, 'use_disp_1' BOOL)");
            sq.exec("CREATE TABLE 'ThemeSong' ('theme_id' INTEGER, 'disp' INTEGER, 'use_shadow' BOOL, 'use_fading' BOOL, "
                    "'use_blur_shadow' BOOL, 'show_stanza_title' BOOL, 'show_key' BOOL, 'show_number' BOOL, "
                    "'info_color' INTEGER, 'info_font' TEXT, 'info_align' INTEGER, 'show_song_ending' BOOL, "
                    "'ending_color' INTEGER, 'ending_font' TEXT, 'ending_type' INTEGER, 'ending_position' INTEGER, "
                    "'use_background' BOOL, 'background_name' TEXT, 'background' BLOB, 'text_font' TEXT, "
                    "'text_color' INTEGER, 'text_align_v' INTEGER, 'text_align_h' INTEGER, "
                    "'screen_use' INTEGER, 'screen_position' INTEGER, 'use_disp_1' BOOL, "
                    "'add_background_color_to_text' BOOL, 'text_rec_background_color' INTEGER, 'text_gen_background_color' INTEGER)");
            //sq.exec("CREATE TABLE 'ThemeData' ('theme_id' INTEGER, 'type' TEXT, 'sets' TEXT)");
            sq.exec("CREATE TABLE 'Themes' ('id' INTEGER PRIMARY KEY  AUTOINCREMENT  NOT NULL , 'name' TEXT, 'comment' TEXT)");
        }
        return true;
    }
}

int main(int argc, char *argv[])
{
    spStartupLog("main: entering");
    QApplication a(argc, argv);
#ifdef Q_OS_MACOS
    // An app launched from Finder starts with "/" as its working directory, so file
    // dialogs that default to "." would open at the disk root. Use the home folder.
    QDir::setCurrent(QDir::homePath());
#endif
    a.setApplicationName("SoftProjector");
    a.setWindowIcon(QIcon(":/softprojector.ico"));
    spStartupLog("main: QApplication created");

    QPixmap pixmap(":icons/icons/splash.png");
    QSplashScreen splash(pixmap);
    splash.setMask(pixmap.mask());
    splash.show();
    a.processEvents();
    spStartupLog("main: splash shown");

//    QTextCodec::setCodecForTr(QTextCodec::codecForName("utf8"));

    // Look for the database in all the same places that the QSql module will look,
    // and display a friendly error if it was not found:
    QString database_dir;

    // Make sure these are set once before using QStandardPaths paths.
    // Put them near startup if they are not already set elsewhere.
    QCoreApplication::setOrganizationName("SoftProjector");
    QCoreApplication::setApplicationName("SoftProjector");
    spStartupLog("main: application metadata set");

    QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    if (dataRoot.isEmpty())
        dataRoot = QDir::homePath() + QDir::separator() + "SoftProjector";

    QDir dataDir(dataRoot);

    // Create the directory if it does not exist
    if (!dataDir.exists() && !dataDir.mkpath("."))
    {
        // Last-resort fallback
        dataRoot = a.applicationDirPath();
        dataDir.setPath(dataRoot);
    }

    database_dir = QDir(dataDir.absolutePath()).absolutePath() + QDir::separator();
    spStartupLog(QString("main: database dir %1").arg(database_dir));
#ifdef Q_OS_WIN
    // Use Dark Theme
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",QSettings::NativeFormat);
    if(settings.value("SoftProjectorUseLightTheme")==0)
    {
        // Check if ini exists
        QString iniFilePath = darkThemeIniPath();
        bool darkTheme_Exists = ( QFile::exists(iniFilePath) );
        QString darkColor,disabledColor,custom,WindowText,Base,ToolTipBase,ToolTipText,Text,ButtonText,BrightText,Link,Highlight,HighlightedText;

        if(darkTheme_Exists)
        {
            // Load settings
            QSettings settings(iniFilePath, QSettings::IniFormat);
            darkColor = settings.value("Settings/darkColor","#2D2D2D").value<QString>();
            disabledColor = settings.value("Settings/disabledColor","#7F7F7F").value<QString>();
            custom = settings.value("Settings/custom").value<QString>();
            WindowText = settings.value("Settings/WindowText","#FFFFFF").value<QString>();
            Base = settings.value("Settings/Base","#121212").value<QString>();
            ToolTipBase = settings.value("Settings/ToolTipBase","#FFFFFF").value<QString>();
            ToolTipText = settings.value("Settings/ToolTipText","#FFFFFF").value<QString>();
            Text = settings.value("Settings/Text","#cccccc").value<QString>();
            ButtonText = settings.value("Settings/ButtonText","#FFFFFF").value<QString>();
            BrightText = settings.value("Settings/BrightText","#FF0000").value<QString>();
            Link = settings.value("Settings/Link","#2A82DA").value<QString>();
            Highlight = settings.value("Settings/Highlight","#15416D").value<QString>();
            HighlightedText = settings.value("Settings/HighlightedText","#FFFFFF").value<QString>();
        } else {
            // Create settings
            QSettings* settings = new QSettings(iniFilePath, QSettings::IniFormat);
            settings->setValue("Settings/darkColor","#2D2D2D");
            darkColor = "#2D2D2D";
            settings->setValue("Settings/disabledColor","#7F7F7F");
            disabledColor = "#7F7F7F";
            settings->setValue("Settings/custom","QToolTip { color: #ffffff; background-color: #15416d; border: 1px solid white; } QGroupBox { color: #e7d1ad; }");
            custom = "QToolTip { color: #ffffff; background-color: #15416d; border: 1px solid white; } QGroupBox { color: #e7d1ad; }";
            settings->setValue("Settings/WindowText","#FFFFFF");
            WindowText = "#FFFFFF";
            settings->setValue("Settings/Base","#121212");
            Base = "#121212";
            settings->setValue("Settings/ToolTipBase","#FFFFFF");
            ToolTipBase = "#FFFFFF";
            settings->setValue("Settings/ToolTipText","#FFFFFF");
            ToolTipText = "#FFFFFF";
            settings->setValue("Settings/Text","#cccccc");
            Text = "#cccccc";
            settings->setValue("Settings/ButtonText","#FFFFFF");
            ButtonText = "#FFFFFF";
            settings->setValue("Settings/BrightText","#FF0000");
            BrightText = "#FF0000";
            settings->setValue("Settings/Link","#2A82DA");
            Link = "#2A82DA";
            settings->setValue("Settings/Highlight","#15416D");
            Highlight = "#15416D";
            settings->setValue("Settings/HighlightedText","#FFFFFF");
            HighlightedText = "#FFFFFF";
            settings->setValue("Example/Use_this_to_generate_Hex_codes","https://www.color-hex.com/color/ffffff");
            settings->sync();
        }

        // Apply settings to palette
        QPalette darkPalette;
        qApp->setStyle(new DarkScrollBarStyle(QStyleFactory::create("Fusion")));
        darkPalette.setColor(QPalette::Window, darkColor);
        darkPalette.setColor(QPalette::WindowText, WindowText);
        darkPalette.setColor(QPalette::Base, Base);
        darkPalette.setColor(QPalette::AlternateBase, darkColor);
        darkPalette.setColor(QPalette::ToolTipBase, ToolTipBase);
        darkPalette.setColor(QPalette::ToolTipText, ToolTipText);
        darkPalette.setColor(QPalette::Text, Text);
        darkPalette.setColor(QPalette::Disabled, QPalette::Text, disabledColor);
        darkPalette.setColor(QPalette::Button, darkColor);
        darkPalette.setColor(QPalette::ButtonText, ButtonText);
        darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, disabledColor);
        darkPalette.setColor(QPalette::BrightText, BrightText);
        darkPalette.setColor(QPalette::Link, Link);
        darkPalette.setColor(QPalette::Highlight, Highlight);
        darkPalette.setColor(QPalette::HighlightedText, HighlightedText);
        darkPalette.setColor(QPalette::Disabled, QPalette::HighlightedText, disabledColor);

        qApp->setPalette(darkPalette);
        qApp->setStyleSheet(custom);
    }
#endif

    // Try to connect to database
    if( !connect(database_dir) )
    {
        QMessageBox mb;
        mb.setText("Failed to connect to database 'spData.sqlite'");
        mb.setWindowTitle("Database File Error");
        mb.setIcon(QMessageBox::Critical);
        mb.exec();
        return 1;
    }
    // Connected to the database OK:
    spStartupLog("main: database connected");

    // Make sure that database is of correct version
    QSqlQuery sq;
    sq.exec("PRAGMA user_version");
    sq.first();
    int dbVersion = sq.value(0).toInt();
    if(dbVer != dbVersion)
    {
        QString errortxt = QString("SoftProjector requires database vesion # %1\n"
                                   "The database you are trying to open has vesion # %2\n"
                                   "Please use database with current version\n"
                                   "OR rename/remove all the database files\n"
                                   "and let softProjector to create needed database file.\n"
                                   "The program will terminate!"
                                   ).arg(dbVer).arg(dbVersion);
        QMessageBox mb;
        mb.setText(errortxt);
        mb.setWindowTitle("Incorrect Database Version");
        mb.setIcon(QMessageBox::Critical);
        mb.exec();
        return 1;
    }
    // Database is of correct version
    spStartupLog(QString("main: database version %1").arg(dbVersion));

    spStartupLog("main: constructing SoftProjector");
    SoftProjector w;
    spStartupLog("main: SoftProjector constructed");
    w.setAppDataDir(QDir(database_dir));
    w.show();
    spStartupLog("main: main window shown");
    splash.finish(&w);
    spStartupLog("main: splash finished, entering event loop");
    return a.exec();
}
