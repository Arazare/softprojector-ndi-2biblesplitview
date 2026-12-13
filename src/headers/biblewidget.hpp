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

#ifndef BIBLEWIDGET_HPP
#define BIBLEWIDGET_HPP

#include <QWidget>
#include <QButtonGroup>
#include <QtGui>
#include "bible.hpp"
#include "highlight.hpp"
#include "settings.hpp"

namespace Ui {
class BibleWidget;
}

class BibleWidget : public QWidget {
    Q_OBJECT
    Q_DISABLE_COPY(BibleWidget)
public:
    explicit BibleWidget(QWidget *parent = 0);
    virtual ~BibleWidget();
    Bible bible;
    QString getCurrentBook();

    // For optimization:
    QString currentBook;
    int currentChapter;
    QStringList currentChapterList;

    int getCurrentChapter();
    Bible bible2;   // secondary (side by side) Bible, operator view only

    QString getSecondaryBibleId() const;
    bool isSecondaryCollapsed() const { return secondaryCollapsed; }
    void setSecondaryCollapsed(bool collapsed);
    QString getBookNamingLang() const { return bookNamingLang; }   // "en" or "ru"
    void setBookNamingLang(const QString &lang);

public slots:
    QByteArray getHiddenSplitterState();
    QByteArray getShownSplitterState();
    void setHiddenSplitterState(QByteArray& state);
    void setShownSplitterState(QByteArray& state);
    QByteArray getBookSplitterState();
    void setBookSplitterState(const QByteArray& state);
    // 0 = Auto (by chapter count), 1..4 = fixed column count
    int getChapterColumns() const { return chapterColumnsMode; }
    bool isChapterCollapsed() const { return chapterCollapsed; }
    void setChapterPaneState(int columns, bool collapsed);
    void loadBibles(QString initialId);
    void sendToProjector(bool add_to_history);
    void setSettings(BibleVersionSettings& sets);
    BibleHistory getCurrentVerse();
    void addToHistory(BibleHistory &b);
    void clearHistory();
    void setSelectedHistory(BibleHistory &b);
    bool isVerseSelected();
    void setBibleBookActive();
    void setBibleSearchActive();
    // Open a reference in the main Bible. bibleId empty = keep the current main Bible.
    // verseStart <= 0 opens the whole chapter; show = also send the verse(s) live.
    bool openReference(const QString &bibleId, int bookNumber, int chapter, int verseStart, int verseEnd, bool show);

protected:
    void changeEvent(QEvent *e) override;
    void showEvent(QShowEvent *e) override;
    bool eventFilter(QObject *object, QEvent *event) override;

signals:
    void setWaitCursor();
    void setArrowCursor();
    void goLive(QStringList chapter_list, QString caption, QItemSelection selectItems);
    // User changed the main/secondary versions here (swap or picker): keep Settings and projection in sync
    void bibleVersionsChanged(QString mainId, QString secondaryId);
    // Book naming language ("en"/"ru") changed: the AI Detection list follows it
    void bookNamingLangChanged(const QString &lang);

private slots:
    void on_history_listWidget_doubleClicked(QModelIndex index);
    void on_history_listWidget_currentRowChanged(int currentRow);
    void on_search_results_list_doubleClicked(QModelIndex index);
    void on_search_results_list_currentRowChanged(int currentRow);
    void on_hide_result_button_clicked();
    void on_search_button_clicked();
    void on_chapter_ef_textChanged(QString new_string);
    void on_verse_ef_textChanged(QString new_string);
    void on_btnLive_clicked();
    void on_lineEditBook_textChanged(QString );
    void on_chapter_preview_list_doubleClicked(QModelIndex index);
    void on_chapter_preview_list_currentRowChanged(int currentRow);
    void on_listChapterNum_currentTextChanged(QString currentText);
    void on_listBook_currentTextChanged(QString currentText);
    void addToHistory();
    void on_btnChapterToggle_clicked();
    void on_btnSwapBibles_clicked();
    void on_btnSecondaryToggle_clicked();
    void onSecondaryBibleChanged(int index);
    void on_btnBookNaming_clicked();

private:
    QString bookNamingLang = "en";        // book list naming language: "en" or "ru"
    QString displayBookName(const QString &mainName);
    void refreshBookNaming();
    bool secondaryActive = false;      // a version is chosen and the section is not collapsed
    bool secondaryCollapsed = false;
    bool syncingPreview = false;
    void populateSecondaryCombo(const QString &select);
    void applySecondary();
    void refreshSecondaryPreview();
    void syncSecondarySelection();
    void updateMainBibleLabel();
    void updateSecondaryComboWidth();
    bool inChapterLayout = false;
    void applyChapterPaneLayout();
    void rebuildChapterList(bool keepSelection);
    int chapterRows() const;
    int chapterUsedColumns() const;
    int chapterRowIndex(int chapter) const;
    void selectChapter(int chapter);
    int chapterTotal = 0;
    int chapterColumns = 1;        // effective column count in use
    int chapterColumnsMode = 0;    // 0 = Auto, 1..4 = fixed
    void updateAutoChapterColumns();
    bool chapterCollapsed = false;
    void populateBookList(const QStringList &books);
    void switchMainBible(const QString &bibleId);
    BibleVersionSettings mySettings;
    Ui::BibleWidget *ui;
    HighlighterDelegate *highlight;
    QList<BibleSearch> search_results;
    QList<BibleHistory> history_items;
    QIntValidator *chapter_validator, *verse_validator;
    QByteArray hidden_splitter_state, shown_splitter_state;
    QButtonGroup search_type_buttongroup;
};

#endif // BIBLEWIDGET_HPP
