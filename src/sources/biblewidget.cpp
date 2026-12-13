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

#include "../headers/biblewidget.hpp"
#include "ui_biblewidget.h"
#include "../headers/song.hpp"
#include <QStyleOptionComboBox>
//#include <time.h>

namespace {
bool isRussianWisdomBook(const QString &book)
{
    const QString normalized = book.trimmed();
    return normalized == QString::fromUtf8("Псалтырь")
            || normalized == QString::fromUtf8("Псалтирь")
            || normalized == QString::fromUtf8("Притчи")
            || normalized == QString::fromUtf8("Екклесиаст")
            || normalized == QString::fromUtf8("Песни Песней")
            || normalized.compare("Psalm", Qt::CaseInsensitive) == 0
            || normalized.compare("Psalms", Qt::CaseInsensitive) == 0
            || normalized.compare("Proverbs", Qt::CaseInsensitive) == 0
            || normalized.compare("Ecclesiastes", Qt::CaseInsensitive) == 0
            || normalized.compare("Song of Solomon", Qt::CaseInsensitive) == 0
            || normalized.compare("Song of Songs", Qt::CaseInsensitive) == 0;
}

bool isRussianGospelBook(const QString &book)
{
    const QString normalized = book.trimmed();
    return normalized == QString::fromUtf8("От Матфея")
            || normalized == QString::fromUtf8("От Марка")
            || normalized == QString::fromUtf8("От Луки")
            || normalized == QString::fromUtf8("От Иоанна")
            || normalized.compare("Matthew", Qt::CaseInsensitive) == 0
            || normalized.compare("Mark", Qt::CaseInsensitive) == 0
            || normalized.compare("Luke", Qt::CaseInsensitive) == 0
            || normalized.compare("John", Qt::CaseInsensitive) == 0;
}
}

//double diffclock(clock_t clock1,clock_t clock2)
//{
//        double diffticks=clock1-clock2;
//        double diffms=(diffticks*1000)/CLOCKS_PER_SEC;
//        return diffms;
//}

BibleWidget::BibleWidget(QWidget *parent) :
    QWidget(parent), ui(new Ui::BibleWidget)
{
    ui->setupUi(this);
    on_hide_result_button_clicked();

    chapter_validator = new QIntValidator(1, 1, ui->chapter_ef);
    verse_validator = new QIntValidator(1, 1, ui->verse_ef);

    ui->chapter_ef->setValidator( chapter_validator );
    ui->verse_ef->setValidator( verse_validator );

    highlight = new HighlighterDelegate(ui->search_results_list);
    ui->search_results_list->setItemDelegate(highlight);

    // Narrow fixed-width buttons: the default style padding leaves no room for the glyph,
    // so widen them (keeps the native button look, unlike a stylesheet)
    const QList<QPushButton *> narrowButtons = {
        ui->btnCols1, ui->btnCols2, ui->btnCols3, ui->btnCols4, ui->btnColsAuto,
        ui->btnChapterToggle, ui->btnSecondaryToggle, ui->btnSwapBibles};
    for (QPushButton *b : narrowButtons) {
        b->setMinimumWidth(36);
        b->setMaximumWidth(36);
    }

    // Chapter pane: multi-column list controlled from the Verse pane
    QButtonGroup *colGroup = new QButtonGroup(this);
    colGroup->setExclusive(true);
    colGroup->addButton(ui->btnCols1, 1);
    colGroup->addButton(ui->btnCols2, 2);
    colGroup->addButton(ui->btnCols3, 3);
    colGroup->addButton(ui->btnCols4, 4);
    colGroup->addButton(ui->btnColsAuto, 0);   // 0 = Auto
    connect(colGroup, &QButtonGroup::idClicked, this, [this](int id) {
        chapterColumnsMode = id;
        if (id > 0)
            chapterColumns = id;
        rebuildChapterList(true);
    });

    // IconMode (not ListMode) lays items out left-to-right using each item's own size
    // hint and wraps at the viewport width, which gives per-column widths.
    // setViewMode() resets flow/movement/wrapping, so it must come first.
    ui->listChapterNum->setViewMode(QListView::IconMode);
    ui->listChapterNum->setFlow(QListView::LeftToRight);
    ui->listChapterNum->setWrapping(true);
    ui->listChapterNum->setResizeMode(QListView::Adjust);
    ui->listChapterNum->setUniformItemSizes(false);
    ui->listChapterNum->setSpacing(0);
    ui->listChapterNum->setMovement(QListView::Static);
    ui->listChapterNum->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->listChapterNum->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    ui->listChapterNum->installEventFilter(this);
    applyChapterPaneLayout();

    // results_splitter children: 0 = search results, 1 = Bible text, 2 = verse history.
    // Only the verse history pane (bottom) can be collapsed completely.
    ui->results_splitter->setCollapsible(0, false);
    ui->results_splitter->setCollapsible(1, false);
    ui->results_splitter->setCollapsible(2, true);

    // Secondary Bible: second preview list that mirrors the main one row by row
    ui->preview_splitter->setStretchFactor(0, 1);
    ui->preview_splitter->setStretchFactor(1, 1);
    connect(ui->comboSecondaryBible, &QComboBox::currentIndexChanged,
            this, &BibleWidget::onSecondaryBibleChanged);
    // activated() fires for user picks only, not for programmatic changes
    connect(ui->comboSecondaryBible, &QComboBox::activated, this, [this](int) {
        emit bibleVersionsChanged(mySettings.operatorBible, getSecondaryBibleId());
    });
    connect(ui->chapter_preview_list, &QListWidget::itemSelectionChanged,
            this, [this]() { syncSecondarySelection(); });
    connect(ui->chapter_preview_list, &QListWidget::currentRowChanged,
            this, [this](int) { syncSecondarySelection(); });
    connect(ui->secondary_preview_list, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (!syncingPreview)
            ui->chapter_preview_list->setCurrentRow(ui->secondary_preview_list->row(item));
    });
    connect(ui->secondary_preview_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        ui->chapter_preview_list->setCurrentRow(ui->secondary_preview_list->row(item));
        sendToProjector(true);
    });
    // The version list is filled in setSettings(), once the database is available
    ui->comboSecondaryBible->addItem(tr("None"), QStringLiteral("none"));
    ui->comboSecondaryBible->installEventFilter(this);
    updateSecondaryComboWidth();
}

void BibleWidget::updateSecondaryComboWidth()
{
    // Cap the combo at the width of a typical long version name (plus the arrow/frame),
    // measured with its current font so DPI and font changes are respected
    QComboBox *combo = ui->comboSecondaryBible;
    const QString reference = QStringLiteral("Українська Біблія - перекладу І. Огієнка");
    const QFontMetrics fm(combo->font());
    QStyleOptionComboBox opt;
    opt.initFrom(combo);
    opt.editable = false;
    const QSize text(fm.horizontalAdvance(reference), fm.height());
    const int w = combo->style()->sizeFromContents(QStyle::CT_ComboBox, &opt, text, combo).width();
    combo->setMaximumWidth(w);
}

QString BibleWidget::getSecondaryBibleId() const
{
    const QString id = ui->comboSecondaryBible->currentData().toString();
    return id.isEmpty() ? QStringLiteral("none") : id;
}

void BibleWidget::setSecondaryCollapsed(bool collapsed)
{
    secondaryCollapsed = collapsed;
    applySecondary();
}

void BibleWidget::on_btnSecondaryToggle_clicked()
{
    setSecondaryCollapsed(!secondaryCollapsed);
}

void BibleWidget::populateSecondaryCombo(const QString &select)
{
    const QString keep = select;
    {
        QSignalBlocker blocker(ui->comboSecondaryBible);
        ui->comboSecondaryBible->clear();
        ui->comboSecondaryBible->addItem(tr("None"), QStringLiteral("none"));
        QSqlQuery sq;
        sq.exec("SELECT bible_name, id FROM BibleVersions");
        while (sq.next())
            ui->comboSecondaryBible->addItem(sq.value(0).toString().trimmed(), sq.value(1).toString());
        const int idx = ui->comboSecondaryBible->findData(keep);
        ui->comboSecondaryBible->setCurrentIndex(idx < 0 ? 0 : idx);
    }
    applySecondary();
}

void BibleWidget::onSecondaryBibleChanged(int)
{
    applySecondary();
}

void BibleWidget::applySecondary()
{
    const QString id = getSecondaryBibleId();
    // Collapsed hides the controls and the split view; the secondary Bible is not kept in sync
    secondaryActive = (id != "none") && !secondaryCollapsed;
    ui->lblMainBible->setVisible(!secondaryCollapsed);
    ui->btnSwapBibles->setVisible(!secondaryCollapsed);
    ui->comboSecondaryBible->setVisible(!secondaryCollapsed);
    ui->btnSecondaryToggle->setText(secondaryCollapsed ? "<" : ">");
    // spacerBeforeSecondary (expanding) keeps the secondary controls and Go Live at the right edge
    ui->horizontalLayout->invalidate();
    ui->secondary_preview_list->setVisible(secondaryActive);
    ui->btnSwapBibles->setEnabled(secondaryActive);
    if (secondaryActive) {
        if (bible2.getBibleId() != id) {
            QString idCopy = id;
            bible2.setBiblesId(idCopy);
            bible2.loadOperatorBible();
        }
    } else if (id == "none") {
        bible2 = Bible();   // when merely collapsed, keep the loaded version for a quick re-expand
    }
    refreshSecondaryPreview();
}

void BibleWidget::refreshSecondaryPreview()
{
    ui->secondary_preview_list->clear();
    if (!secondaryActive)
        return;
    ui->secondary_preview_list->addItems(bible2.getVersesForIdGroups(bible.previewIdList));
    syncSecondarySelection();
}

void BibleWidget::syncSecondarySelection()
{
    if (!secondaryActive || syncingPreview)
        return;
    syncingPreview = true;
    QListWidget *m = ui->chapter_preview_list;
    QListWidget *s = ui->secondary_preview_list;
    s->clearSelection();
    for (int i = 0; i < m->count() && i < s->count(); ++i)
        if (m->item(i)->isSelected())
            s->item(i)->setSelected(true);
    const int cur = m->currentRow();
    if (cur >= 0 && cur < s->count()) {
        s->setCurrentRow(cur, QItemSelectionModel::NoUpdate);
        s->scrollToItem(s->item(cur));
    }
    syncingPreview = false;
}

void BibleWidget::updateMainBibleLabel()
{
    const QString name = bible.getBibleName();
    ui->lblMainBible->setText(tr("Main: %1").arg(name));
    ui->lblMainBible->setToolTip(name);
}

void BibleWidget::on_btnSwapBibles_clicked()
{
    if (!secondaryActive)
        return;

    // Remember the position by book id (stable across versions), chapter and selected rows
    QString bookId;
    int chapter = 0;
    QList<int> rows;
    QStringList verseIds;   // first verse id of each selected row, to relocate by id
    if (ui->listBook->currentItem() && ui->listChapterNum->currentItem()) {
        bookId = bible.books.at(bible.getCurrentBookRow(getCurrentBook())).bookId;
        chapter = getCurrentChapter();
        for (int i = 0; i < ui->chapter_preview_list->count(); ++i)
            if (ui->chapter_preview_list->item(i)->isSelected())
                rows << i;
        if (rows.isEmpty() && ui->chapter_preview_list->currentRow() >= 0)
            rows << ui->chapter_preview_list->currentRow();
        for (int r : rows)
            if (r < bible.previewIdList.count())
                verseIds << bible.previewIdList.at(r).split(",").first();
    }

    const QString oldMain = mySettings.operatorBible;
    mySettings.operatorBible = getSecondaryBibleId();
    const QStringList liveIds = bible.currentIdList;   // verse currently sent live
    std::swap(bible, bible2);   // implicitly shared data: no database reload
    bible.currentIdList = liveIds;   // ids are version independent; keep the live verse valid
    currentBook.clear();
    currentChapter = 0;
    {
        QSignalBlocker blocker(ui->comboSecondaryBible);
        const int idx = ui->comboSecondaryBible->findData(oldMain);
        ui->comboSecondaryBible->setCurrentIndex(idx < 0 ? 0 : idx);
    }

    // Search results and the book filter belong to the previous main version
    search_results.clear();
    ui->search_results_list->clear();
    {
        QSignalBlocker blocker(ui->lineEditBook);
        ui->lineEditBook->clear();
    }
    populateBookList(bible.getBooks());
    updateMainBibleLabel();
    emit bibleVersionsChanged(mySettings.operatorBible, getSecondaryBibleId());

    // Restore the position in the new main version. Locate the verse by its id, so versions
    // that number chapters differently (e.g. Psalm 59 -> 60) land on the same verse; when
    // the numbering is the same this resolves to the same chapter. Falls back to the old
    // book/chapter/rows if the id is not present in the new version.
    int locBook = 0, locChapter = 0, locVerse = 0;
    const bool located = !verseIds.isEmpty()
            && bible.locateVerse(verseIds.first(), locBook, locChapter, locVerse);
    if (located) {
        bookId = QString::number(locBook);
        chapter = locChapter;
    }

    int bookRow = -1;
    for (int i = 0; i < bible.books.count(); ++i)
        if (bible.books.at(i).bookId == bookId) { bookRow = i; break; }
    if (bookRow < 0)
        return;
    ui->listBook->setCurrentRow(bookRow);
    if (chapter >= 1 && chapter <= chapterTotal)
        selectChapter(chapter);   // also updates the chapter input box

    if (located) {
        // Rows of the new chapter that hold the same verse ids
        rows.clear();
        for (const QString &id : verseIds)
            for (int i = 0; i < bible.previewIdList.count(); ++i)
                if (bible.previewIdList.at(i).split(",").contains(id)) {
                    if (!rows.contains(i))
                        rows << i;
                    break;
                }
        std::sort(rows.begin(), rows.end());
    }
    if (!rows.isEmpty() && rows.first() < ui->chapter_preview_list->count()) {
        ui->chapter_preview_list->setCurrentRow(rows.first());
        for (int r : rows)
            if (r < ui->chapter_preview_list->count())
                ui->chapter_preview_list->item(r)->setSelected(true);
    }
}

void BibleWidget::setChapterPaneState(int columns, bool collapsed)
{
    chapterColumnsMode = qBound(0, columns, 4);
    if (chapterColumnsMode > 0)
        chapterColumns = chapterColumnsMode;
    chapterCollapsed = collapsed;
    QAbstractButton *btn =
            chapterColumnsMode == 0 ? ui->btnColsAuto :
            chapterColumnsMode == 1 ? ui->btnCols1 :
            chapterColumnsMode == 2 ? ui->btnCols2 :
            chapterColumnsMode == 3 ? ui->btnCols3 : ui->btnCols4;
    btn->setChecked(true);
    rebuildChapterList(true);
}

void BibleWidget::applyChapterPaneLayout()
{
    if (inChapterLayout)
        return;
    inChapterLayout = true;
    // Each column is as wide as its lowest (last) number, measured with the list's
    // font (logical px, so DPI scaling is included) plus style padding. Recomputed
    // on font/style/resize changes, column count changes and book changes; not saved.
    QListWidget *list = ui->listChapterNum;
    const QFontMetrics fm(list->font());
    const int pad = 2 * (list->style()->pixelMetric(QStyle::PM_FocusFrameHMargin, nullptr, list) + 1) + 6;
    const int rowH = fm.height() + 6;
    const int rows = chapterRows();
    const int cols = qMax(1, chapterUsedColumns());

    // Chapters run down each column (1..rows in column 1, then the next column).
    QVector<int> colW(cols, 0);
    for (int c = 0; c < cols && c * rows < chapterTotal; ++c) {
        const int last = qMin((c + 1) * rows, chapterTotal);
        colW[c] = fm.horizontalAdvance(QString::number(last)) + pad;
    }
    for (int k = 0; k < list->count(); ++k)
        list->item(k)->setSizeHint(QSize(colW[k % cols], rowH));

    int sum = 0;
    for (int w : colW)
        sum += w;
    if (sum == 0)   // no chapters loaded yet
        sum = fm.horizontalAdvance(QStringLiteral("00")) + pad;
    // Viewport must be at least as wide as the columns or the last column wraps away
    // (leaving an empty column). Use the real frame+scrollbar width once the list is
    // laid out; a small slack (less than any column) absorbs rounding.
    QScrollBar *vbar = list->verticalScrollBar();
    int sbW = vbar->sizeHint().width();
    if (list->isVisible() && vbar->isVisible())
        sbW = qMax(sbW, vbar->width());   // real width, independent of the list's own width
    sbW = qMax(sbW, list->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, vbar));
    const int chrome = sbW + list->frameWidth() * 2;
    const int total = sum + 3 + chrome;
    ui->listChapterNum->setFixedWidth(total);
    ui->chapter_ef->setFixedWidth(total);
    ui->lblChapter->setFixedWidth(total);

    // The toggle hides only the column-count controls; the Chapter pane stays visible
    ui->lblChapterCols->setVisible(!chapterCollapsed);
    ui->btnCols1->setVisible(!chapterCollapsed);
    ui->btnCols2->setVisible(!chapterCollapsed);
    ui->btnCols3->setVisible(!chapterCollapsed);
    ui->btnCols4->setVisible(!chapterCollapsed);
    ui->btnColsAuto->setVisible(!chapterCollapsed);
    ui->btnChapterToggle->setText(chapterCollapsed ? ">" : "<");
    inChapterLayout = false;
}

void BibleWidget::updateAutoChapterColumns()
{
    // Auto: <= 30 chapters -> 1 column, <= 60 -> 2, <= 90 -> 3, more -> 4 (max)
    if (chapterColumnsMode != 0)
        return;
    if (chapterTotal <= 30)
        chapterColumns = 1;
    else if (chapterTotal <= 60)
        chapterColumns = 2;
    else if (chapterTotal <= 90)
        chapterColumns = 3;
    else
        chapterColumns = 4;
}

int BibleWidget::chapterRows() const
{
    return chapterTotal > 0 ? (chapterTotal + chapterColumns - 1) / chapterColumns : 0;
}

int BibleWidget::chapterUsedColumns() const
{
    // Columns that actually hold chapters (e.g. 5 chapters in 4 columns -> 3 columns of 2 rows),
    // so no empty trailing column is shown
    const int rows = chapterRows();
    return rows > 0 ? (chapterTotal + rows - 1) / rows : 0;
}

int BibleWidget::chapterRowIndex(int chapter) const
{
    // The list wraps row by row, so map chapter (column-major) to its list index
    const int rows = chapterRows();
    return ((chapter - 1) % rows) * chapterUsedColumns() + (chapter - 1) / rows;
}

void BibleWidget::selectChapter(int chapter)
{
    if (chapter >= 1 && chapter <= chapterTotal)
        ui->listChapterNum->setCurrentRow(chapterRowIndex(chapter));
    else
        ui->listChapterNum->setCurrentRow(-1);
}

void BibleWidget::rebuildChapterList(bool keepSelection)
{
    QListWidget *list = ui->listChapterNum;
    int current = 0;
    if (keepSelection && list->currentItem())
        current = list->currentItem()->text().toInt();

    updateAutoChapterColumns();
    QSignalBlocker blocker(list);
    list->clear();
    const int rows = chapterRows();
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < chapterUsedColumns(); ++c) {
            const int chapter = c * rows + r + 1;
            QListWidgetItem *item = new QListWidgetItem;
            if (chapter <= chapterTotal)
                item->setText(QString::number(chapter));
            else    // empty filler cell at the bottom of the last columns
                item->setFlags(Qt::NoItemFlags);
            list->addItem(item);
        }
    }
    applyChapterPaneLayout();
    if (current >= 1 && current <= chapterTotal)
        list->setCurrentRow(chapterRowIndex(current));
}

void BibleWidget::on_btnChapterToggle_clicked()
{
    chapterCollapsed = !chapterCollapsed;
    applyChapterPaneLayout();
}


BibleWidget::~BibleWidget()
{
    delete chapter_validator;
    delete verse_validator;
    delete ui;
}

void BibleWidget::changeEvent(QEvent *e)
{
    QWidget::changeEvent(e);
    switch (e->type()) {
    case QEvent::LanguageChange:
        ui->retranslateUi(this);
        // retranslateUi resets texts set from code back to the .ui defaults
        updateMainBibleLabel();
        ui->btnSecondaryToggle->setText(secondaryCollapsed ? "<" : ">");
        ui->btnChapterToggle->setText(chapterCollapsed ? ">" : "<");
        break;
    case QEvent::FontChange:
    case QEvent::StyleChange:
        applyChapterPaneLayout();
        break;
    default:
        break;
    }
}

bool BibleWidget::eventFilter(QObject *object, QEvent *event)
{
    // The list font can be set on the list itself (pane fonts), so watch it directly
    if (object == ui->listChapterNum && !inChapterLayout
            && (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange
                || event->type() == QEvent::Resize))
        applyChapterPaneLayout();
    if (object == ui->comboSecondaryBible) {
        // Secondary version is picked by clicking only: the mouse wheel must not change it
        if (event->type() == QEvent::Wheel) {
            event->ignore();
            return true;
        }
        if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
            updateSecondaryComboWidth();
    }
    return QWidget::eventFilter(object, event);
}

void BibleWidget::setSettings(BibleVersionSettings &sets)
{
    QString initial_bible = mySettings.operatorBible;
    mySettings = sets;
    // Version list may have changed (added/deleted Bibles); the secondary version comes from Settings
    populateSecondaryCombo(sets.secondaryBible);
    loadBibles(initial_bible);
    updateMainBibleLabel();
}

void BibleWidget::loadBibles(QString initialId)
{
    // if operator bible = "same", then set it to primary bible
    if(mySettings.operatorBible == "same")
        mySettings.operatorBible = mySettings.primaryBible;

    // make sure that program does not drop if no bible is present
    if(mySettings.operatorBible == "none")
        ui->btnLive->setEnabled(false);
    else
        ui->btnLive->setEnabled(true);

    // Check if primary bible is different that what has been loaded already
    // If it is different, then reload the bible list
    if(initialId!=mySettings.operatorBible)
    {
        bible.setBiblesId(mySettings.operatorBible);
        bible.loadOperatorBible();
        populateBookList(bible.getBooks());
        ui->listBook->setCurrentRow(0);
    }
    updateMainBibleLabel();
}

void BibleWidget::showEvent(QShowEvent *e)
{
    QWidget::showEvent(e);
    updateMainBibleLabel();   // label may have been set before the Bible was loaded
}

void BibleWidget::populateBookList(const QStringList &books)
{
    ui->listBook->clear();

    const QColor bronzeBackground(82, 55, 24);
    const QColor bronzeForeground(255, 248, 231);
    const QColor gospelBackground(92, 19, 19);
    const QColor gospelForeground(255, 238, 238);

    for (int i = 0; i < books.count(); ++i)
    {
        QListWidgetItem *item = new QListWidgetItem(displayBookName(books.at(i)));
        item->setData(Qt::UserRole, books.at(i));   // main Bible name: used for all lookups
        if (isRussianWisdomBook(books.at(i)))
        {
            item->setBackground(QBrush(bronzeBackground));
            item->setForeground(QBrush(bronzeForeground));
        }
        else if (isRussianGospelBook(books.at(i)))
        {
            item->setBackground(QBrush(gospelBackground));
            item->setForeground(QBrush(gospelForeground));
        }
        ui->listBook->addItem(item);
    }
}

QString BibleWidget::displayBookName(const QString &mainName)
{
    // Book names always shown in the chosen language (En/Ru), whatever the main Bible is
    if (bible.books.isEmpty())
        return mainName;
    const int row = bible.getCurrentBookRow(mainName);
    if (row < 0 || row >= bible.books.count())
        return mainName;
    const QString name = Bible::standardBookName(bible.books.at(row).bookId.toInt(), bookNamingLang);
    return name.isEmpty() ? mainName : name;   // e.g. deuterocanonical books: keep the Bible's own name
}

void BibleWidget::setBookNamingLang(const QString &lang)
{
    bookNamingLang = (lang == "ru") ? QString("ru") : QString("en");
    refreshBookNaming();
    emit bookNamingLangChanged(bookNamingLang);
}

void BibleWidget::on_btnBookNaming_clicked()
{
    setBookNamingLang(bookNamingLang == "ru" ? QString("en") : QString("ru"));
}

void BibleWidget::refreshBookNaming()
{
    ui->btnBookNaming->setText(bookNamingLang == "ru" ? QString("Ru") : QString("En"));
    // Rebuild the (filtered) list with the new names, keeping the selected book
    const QString keep = ui->listBook->currentItem() ? getCurrentBook() : QString();
    {
        QSignalBlocker blocker(ui->listBook);
        ui->listBook->clear();
        on_lineEditBook_textChanged(ui->lineEditBook->text());
    }
    // The blocker suppressed selection signals; reselect so chapters/preview stay in sync
    int row = 0;
    for (int i = 0; i < ui->listBook->count(); ++i)
        if (ui->listBook->item(i)->data(Qt::UserRole).toString() == keep) { row = i; break; }
    ui->listBook->setCurrentRow(-1);
    ui->listBook->setCurrentRow(row);
}

void BibleWidget::on_listBook_currentTextChanged(QString)
{
    const QString currentText = ui->listBook->currentItem() ? getCurrentBook() : QString();
    int s = ui->listBook->currentRow();
    if( s != -1 )
    {
        int max_chapter = bible.books.at(bible.getCurrentBookRow(currentText)).chapterCount;
        chapterTotal = max_chapter;
        rebuildChapterList(false);
        chapter_validator->setTop(max_chapter);
        if( ui->listChapterNum->currentRow() != 0 )
            ui->listChapterNum->setCurrentRow(0);
    }
    else
    {
        // No bible book selected
        chapter_validator->setTop(1);
        chapterTotal = 0;
        rebuildChapterList(false);
    }
}

void BibleWidget::on_listChapterNum_currentTextChanged(QString currentText)
{
    int s = ui->listChapterNum->currentRow();
    if( s != -1 )
    {
        // This optimization is required in order for the bible filter entry field to work fast:
        if( currentBook != getCurrentBook() || currentChapter != currentText.toInt() )
        {
            currentBook = getCurrentBook();
            currentChapter = currentText.toInt();
            currentChapterList = bible.getChapter(bible.books.at(bible.getCurrentBookRow(currentBook)).bookId.toInt(), currentChapter);
        }

        ui->chapter_preview_list->clear();
        ui->chapter_preview_list->addItems(currentChapterList);
        refreshSecondaryPreview();   // before the row is selected so the selection is mirrored
        ui->chapter_ef->setText(currentText);
        verse_validator->setTop(ui->chapter_preview_list->count());
        ui->chapter_preview_list->setCurrentRow(0);
    }
    else
    {
        ui->chapter_preview_list->clear();
        ui->secondary_preview_list->clear();
    }
}

QString BibleWidget::getCurrentBook()
{
    return ui->listBook->currentItem()->data(Qt::UserRole).toString();
}

int BibleWidget::getCurrentChapter()
{
    return ui->listChapterNum->currentItem()->text().toInt();
}

/*
bool BibleWidget::eventFilter(QObject *object, QEvent *event)
{
    if (object == ui->spinVerse && event->type() == QEvent::KeyPress)
    {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::KeyDown) {
            qDebug() << "DOWN KEY";
            // Special tab handling
            return true;
        } else
            return false;
    }
    return false;
}
*/

void BibleWidget::on_chapter_preview_list_currentRowChanged(int currentRow)
{
    ui->verse_ef->setText(QString::number(currentRow+1));
}

void BibleWidget::on_chapter_preview_list_doubleClicked(QModelIndex index)
{
    // Called when a chapter or verse is double clicked
    sendToProjector(true);
}

void BibleWidget::sendToProjector(bool add_to_history)
{
    bible.currentIdList = bible.previewIdList;
    QItemSelection selectedItems = ui->chapter_preview_list->selectionModel()->selection();
    if(selectedItems.count())
    {
        // Get the caption string to show above the show list (right-most list)
        QString cap = QString("%1 %2").arg(ui->listBook->currentItem()->text()).arg(ui->listChapterNum->currentItem()->text());
        emit goLive(bible.verseList, cap,selectedItems);
        if (add_to_history)
            addToHistory();
    }
}

void BibleWidget::on_lineEditBook_textChanged(QString text)
{
    // Called when the bible book filter field is modified.
    QStringList all_books = bible.getBooks();

    // Remove trailing spaces:
    text = text.trimmed();

    int chapter = 0;
    int verse = 0;

    // Check whether the user entered a search string that include book, chapter,
    // and verse. For example: "1King 3 13"
    QStringList search_words = text.split(" ");

    // Allows the user to use more than one space as a seperator:
    search_words.removeAll("");

    if( search_words.count() > 1 )
    {
        bool ok;
        int num1 = search_words.last().toInt(&ok);
        if( ok )
        {
            chapter = num1;
            search_words.removeLast();
            if( search_words.count() > 1 )
            {
                bool ok2;
                int num2 = search_words.last().toInt(&ok2);
                if( ok2 )
                {
                    search_words.removeLast();
                    chapter = num2;
                    verse = num1;
                }
            }
            text = search_words.join(" ");
        }
    }

    // Now search all books to find the matching book:
    if( text.isEmpty() )
    {
        // Show all bible books
        if( ui->listBook->count() != all_books.count() )
        {
            // This is an important optimization
            populateBookList(all_books);
        }
    }
    else
    {
        // Show only the bible books that match the filter
        QStringList filtered_books;
        QStringList disp_books;
        for (const QString &b : all_books)
            disp_books.append(displayBookName(b));
        if( text.at(0).isDigit() )
        {
            // First character of filter text is a number. Special search, where the
            // first character must be the first character of the first word of the book;
            // while the rest of the filter must be the beginning of the second book word.
            QString num_str(text.at(0));
            QString name_str = text.remove(0, 1);
            // Allow for space inbetween num_str and name_str e.g. "1 Peter"
            name_str = name_str.trimmed();
            for(int i=0; i<all_books.count(); i++)
            {
                QStringList book_words = disp_books.at(i).split(" ");

                if( ! book_words.at(0).startsWith(num_str) )
                    continue;
                if( book_words.count() < 2 || !book_words.at(1).startsWith(name_str, Qt::CaseInsensitive) )
                    continue;

                filtered_books.append(all_books.at(i));
            }
        }
        else
        {
            for (int i = 0; i < all_books.count(); ++i)
                if (disp_books.at(i).contains(text, Qt::CaseInsensitive)
                        || all_books.at(i).contains(text, Qt::CaseInsensitive))
                    filtered_books.append(all_books.at(i));
        }

        if( ui->listBook->count() != filtered_books.count() )
        {
            // This is an important optimization
            // FIXME don't just check the count; check values
            populateBookList(filtered_books);
        }
    }

    if( ui->listBook->count() > 0 )
        // Select the first row. This will take a longer time only if it will cause
        // a new chapter to be loaded into the preview
        ui->listBook->setCurrentRow(0);

    if( chapter != 0 && chapter <= chapterTotal )
    {
        if( ui->listChapterNum->currentRow() != chapterRowIndex(chapter) )
            selectChapter(chapter);
        if( verse != 0 && verse <= ui->chapter_preview_list->count() )
            ui->chapter_preview_list->setCurrentRow(verse-1);
    }
}

void BibleWidget::on_btnLive_clicked()
{
    sendToProjector(true);
}

void BibleWidget::on_verse_ef_textChanged(QString new_string)
{
    int value = new_string.toInt();
    ui->chapter_preview_list->setCurrentRow(value-1);
}

void BibleWidget::on_chapter_ef_textChanged(QString new_string)
{
    int value = new_string.toInt();
    selectChapter(value);
}

void BibleWidget::on_search_button_clicked()
{
    QString search_text = ui->search_ef->text();
    search_text = clean(search_text); // remove all none alphanumeric charecters

    // Make sure that there is some text to do a search for, if none, then return
    if(search_text.size()<1)
    {
        ui->search_ef->clear();
        ui->search_ef->setPlaceholderText(tr("Please enter search text"));
        return;
    }

    emit setWaitCursor();
    int type = ui->comboBoxSearchType->currentIndex();
    int range = ui->comboBoxSearchRange->currentIndex();

    QRegularExpression rx, rxh;
    const QRegularExpression::PatternOptions rxOpts =
            QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption;
    rx.setPatternOptions(rxOpts);
    rxh.setPatternOptions(rxOpts);
    search_text.replace(" ","\\W*");
    if(type == 0)
    {
        // Search text phrase
        rx.setPattern(search_text);
        rxh.setPattern(search_text);
    }
    else if(type == 1)
    {
        // Search whole word exsact phrase only
        rx.setPattern("\\b"+search_text+"\\b");
        rxh.setPattern("\\b"+search_text+"\\b");
    }
    else if(type == 2)
    {
        // Search begining of every line
        rx.setPattern("^"+search_text);
        rxh.setPattern(search_text);
    }
    else if(type == 3 || type == 4)
    {
        // Search for any of the search words
        search_text.replace("\\W*","|");
        rx.setPattern("\\b("+search_text+")\\b");
        rxh.setPattern("\\b("+search_text+")\\b");
    }

    highlight->highlighter->setHighlightText(rxh.pattern()); // set highlighting rule

    if(range == 0) // Search entire Bible
        search_results = bible.searchBible((type == 4),rx);
    else if(range == 1) // Search current book only
        search_results = bible.searchBible((type == 4),rx,
                                           bible.books.at(bible.getCurrentBookRow(getCurrentBook())).bookId.toInt());
    else if (range == 2) // Search current chapter only
        search_results = bible.searchBible((type == 4),rx,
                                           bible.books.at(bible.getCurrentBookRow(getCurrentBook())).bookId.toInt(),
                                           ui->listChapterNum->currentItem()->text().toInt());

    ui->search_results_list->clear();

    if (!search_results.isEmpty()) // If have results, then show them
    {
        if( not ui->result_label->isVisible() )
        {
            ui->lineEditBook->clear();
            hidden_splitter_state = ui->results_splitter->saveState();
            ui->result_label->show();
            ui->result_count_label->show();
            ui->search_results_list->show();
            ui->hide_result_button->show();
            ui->search_layout->addItem(ui->results_layout);
            ui->results_splitter->restoreState(shown_splitter_state);
            ui->results_splitter->setHandleWidth(15); // restoreState() also restores the old handle width
        }
        QStringList verse_list;
        int count = search_results.count();

        ui->result_count_label->setText(tr("Total\nresults:\n%1").arg(count));

        for(int i(0);i<count;i++)
            verse_list.append(search_results.at(i).verse_text);
        ui->search_results_list->addItems(verse_list);
    }
    else // If no relust, notify the user and hide result list
        ui->result_count_label->setText(tr("No search\nresults."));

    emit setArrowCursor();
}

void BibleWidget::on_hide_result_button_clicked()
{
    shown_splitter_state = ui->results_splitter->saveState();
    ui->result_label->hide();
    ui->result_count_label->hide();
    ui->search_results_list->hide();
    ui->hide_result_button->hide();
    ui->search_layout->removeItem(ui->results_layout);
    ui->results_splitter->restoreState(hidden_splitter_state);
    ui->results_splitter->setHandleWidth(15); // restoreState() also restores the old handle width
}

void BibleWidget::on_search_results_list_currentRowChanged(int currentRow)
{
    if (currentRow >=0)
    {
        QStringList all_books = bible.getBooks();

        if(ui->listBook->count() != all_books.count())
        {
            populateBookList(all_books);
        }

        int row = all_books.indexOf(search_results.at(currentRow).book);
        ui->listBook->setCurrentRow(row);

        ui->chapter_ef->setText(search_results.at(currentRow).chapter);
        ui->verse_ef->setText(search_results.at(currentRow).verse);
    }
}

void BibleWidget::on_search_results_list_doubleClicked(QModelIndex index)
{
    on_search_results_list_currentRowChanged(index.row());
    on_btnLive_clicked();
}

void BibleWidget::addToHistory()
{
    BibleHistory b = getCurrentVerse();
    history_items.append(b);
    ui->history_listWidget->addItem(b.captionLong);
    // Scroll to latest history item
    ui->history_listWidget->scrollToBottom();
}

void BibleWidget::addToHistory(BibleHistory &b)
{
    history_items.append(b);
    ui->history_listWidget->addItem(b.captionLong);
}

void BibleWidget::clearHistory()
{
    ui->history_listWidget->clear();
    history_items.clear();
}

void BibleWidget::on_history_listWidget_currentRowChanged(int currentRow)
{
    if (currentRow >= 0)
    {
        BibleHistory bh = history_items.at(currentRow);
        setSelectedHistory(bh);
    }
}

void BibleWidget::setSelectedHistory(BibleHistory &b)
{
    QStringList all_books = bible.getBooks();
    if(ui->listBook->count()!=all_books.count())
    {
        populateBookList(all_books);
    }
    QString bk;
    int ch,vr,vrl;
    bible.getVerseRef(b.verseIds,bk,ch,vr);
    vrl = bible.getVerseNumberLast(b.verseIds);

    ui->listBook->setCurrentRow(all_books.indexOf(bk));
    ui->chapter_ef->setText(QString::number(ch));
    QItemSelection sel;
    sel.select(ui->chapter_preview_list->model()->index(vr-1,0,QModelIndex()),
               ui->chapter_preview_list->model()->index(vrl-1,0,QModelIndex()));
    ui->chapter_preview_list->clearSelection();
    ui->verse_ef->setText(QString::number(vr));
    ui->chapter_preview_list->selectionModel()->select(sel,QItemSelectionModel::Select);
}

void BibleWidget::on_history_listWidget_doubleClicked(QModelIndex index)
{
    sendToProjector( false);
}

QByteArray BibleWidget::getHiddenSplitterState()
{
    if(ui->hide_result_button->isHidden())
        hidden_splitter_state = ui->results_splitter->saveState();
    return hidden_splitter_state;
}

QByteArray BibleWidget::getShownSplitterState()
{
    if(!ui->hide_result_button->isHidden())
        shown_splitter_state = ui->results_splitter->saveState();
    return shown_splitter_state;
}

void BibleWidget::setHiddenSplitterState(QByteArray& state)
{
    hidden_splitter_state = state;
    ui->results_splitter->restoreState(hidden_splitter_state);
    ui->results_splitter->setHandleWidth(15); // restoreState() also restores the old handle width
}

void BibleWidget::setShownSplitterState(QByteArray& state)
{
    shown_splitter_state = state;
}

QByteArray BibleWidget::getBookSplitterState()
{
    return ui->main_splitter->saveState();
}

void BibleWidget::setBookSplitterState(const QByteArray& state)
{
    if(!state.isEmpty())
        ui->main_splitter->restoreState(state);
}

BibleHistory BibleWidget::getCurrentVerse()
{
    BibleHistory b;
    QString selected_ids;

    QString book = ui->listBook->currentItem()->text();
    QString chapter = ui->chapter_ef->text();

    int first_selected(-1),last_selected(-1);
    for(int i(0);i<ui->chapter_preview_list->count();++i)
    {
        if(ui->chapter_preview_list->item(i)->isSelected())
        {
            if(first_selected == -1)
                first_selected = i;
            last_selected = i;
            selected_ids += bible.previewIdList.at(i) + ",";
        }
    }
    selected_ids.chop(1);

    QString verse_text = ui->chapter_preview_list->item(first_selected)->text().trimmed();
    b.verseIds = selected_ids;

    if(first_selected==last_selected)
    {
        b.caption = book + " " + chapter + ":" + QString::number(first_selected+1);
        b.captionLong = book + " " + chapter + ":" + verse_text;
    }
    else
    {   // Create multi verse caption for display
        int f(first_selected+1), l(last_selected+1),j(0);
        QString v=verse_text,p=".";
        while(v.at(j)!=p.at(0))
            ++j;
        v = v.remove(0,j);

        b.caption = book + " " + chapter + ":" + QString::number(f) + "-" + QString::number(l);
        b.captionLong = book + " " + chapter + ":" + QString::number(f) + "-" + QString::number(l) + v + "...";
    }

    return b;
}

bool BibleWidget::isVerseSelected()
{
    if(ui->chapter_preview_list->selectedItems().count() >= 1)
        return true;
    else
        return false;
}

void BibleWidget::switchMainBible(const QString &bibleId)
{
    const QString oldMain = mySettings.operatorBible;
    if (bibleId.isEmpty() || bibleId == oldMain)
        return;

    mySettings.operatorBible = bibleId;
    QString idCopy = bibleId;
    bible.setBiblesId(idCopy);
    bible.loadOperatorBible();
    currentBook.clear();
    currentChapter = 0;

    // A Bible cannot be both main and secondary: hand the old main over as secondary
    if (getSecondaryBibleId() == bibleId) {
        {
            QSignalBlocker blocker(ui->comboSecondaryBible);
            const int idx = ui->comboSecondaryBible->findData(oldMain);
            ui->comboSecondaryBible->setCurrentIndex(idx < 0 ? 0 : idx);
        }
        applySecondary();
    }

    search_results.clear();
    ui->search_results_list->clear();
    {
        QSignalBlocker blocker(ui->lineEditBook);
        ui->lineEditBook->clear();
    }
    populateBookList(bible.getBooks());
    updateMainBibleLabel();
    emit bibleVersionsChanged(mySettings.operatorBible, getSecondaryBibleId());
}

bool BibleWidget::openReference(const QString &bibleId, int bookNumber, int chapter,
                                int verseStart, int verseEnd, bool show)
{
    switchMainBible(bibleId);

    int bookRow = -1;
    for (int i = 0; i < bible.books.count(); ++i)
        if (bible.books.at(i).bookId.toInt() == bookNumber) { bookRow = i; break; }
    if (bookRow < 0 || bookRow >= ui->listBook->count())
        return false;

    ui->listBook->setCurrentRow(bookRow);
    if (chapter < 1 || chapter > chapterTotal)
        return false;
    selectChapter(chapter);   // fills the verse preview list

    if (verseStart <= 0)
        return true;   // chapter only: just open it

    if (verseEnd < verseStart)
        verseEnd = verseStart;
    int first = -1, last = -1;
    for (int i = 0; i < bible.verseList.count(); ++i) {
        const int v = bible.verseList.at(i).section('.', 0, 0).toInt();
        if (v >= verseStart && v <= verseEnd) {
            if (first < 0) first = i;
            last = i;
        }
    }
    if (first < 0 || first >= ui->chapter_preview_list->count())
        return false;

    QListWidget *list = ui->chapter_preview_list;
    list->clearSelection();
    list->setCurrentRow(first);
    for (int i = first; i <= last && i < list->count(); ++i)
        list->item(i)->setSelected(true);
    list->scrollToItem(list->item(first), QAbstractItemView::PositionAtTop);

    if (show)
        sendToProjector(true);
    return true;
}

void BibleWidget::setBibleBookActive()
{
    ui->lineEditBook->setFocus();
    ui->lineEditBook->selectAll();
}

void BibleWidget::setBibleSearchActive()
{
    ui->search_ef->setFocus();
    ui->search_ef->selectAll();
}
