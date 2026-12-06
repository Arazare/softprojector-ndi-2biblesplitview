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

#include "../headers/projectordisplayscreen.hpp"
#include "../headers/ndislidesender.hpp"
#include "../headers/startuplogger.hpp"
#include "../headers/macwindowutils.hpp"
#include "ui_projectordisplayscreen.h"
#include <QImage>
#include <QPainter>
#include <QQmlError>
#include <QTimer>

namespace {
int g_projectorDisplayCounter = 0;

QObject *displayRootObject(QQuickView *view)
{
    if (!view)
        return NULL;

    return view->rootObject();
}

void blendRgb32Frames(const QImage &startFrame, const QImage &targetFrame, qreal progress, QImage &outFrame)
{
    if (startFrame.size() != targetFrame.size() || startFrame.isNull() || targetFrame.isNull())
        return;

    if (outFrame.size() != startFrame.size() || outFrame.format() != QImage::Format_RGB32)
        outFrame = QImage(startFrame.size(), QImage::Format_RGB32);

    const int alpha = qBound(0, qRound(progress * 256.0), 256);
    const int invAlpha = 256 - alpha;
    const int width = startFrame.width();
    const int height = startFrame.height();

    for (int y = 0; y < height; ++y)
    {
        const QRgb *startLine = reinterpret_cast<const QRgb *>(startFrame.constScanLine(y));
        const QRgb *targetLine = reinterpret_cast<const QRgb *>(targetFrame.constScanLine(y));
        QRgb *outLine = reinterpret_cast<QRgb *>(outFrame.scanLine(y));

        for (int x = 0; x < width; ++x)
        {
            const QRgb startPixel = startLine[x];
            const QRgb targetPixel = targetLine[x];
            const int r = ((qRed(startPixel) * invAlpha) + (qRed(targetPixel) * alpha)) >> 8;
            const int g = ((qGreen(startPixel) * invAlpha) + (qGreen(targetPixel) * alpha)) >> 8;
            const int b = ((qBlue(startPixel) * invAlpha) + (qBlue(targetPixel) * alpha)) >> 8;
            outLine[x] = qRgb(r, g, b);
        }
    }
}
}

ProjectorDisplayScreen::ProjectorDisplayScreen(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ProjectorDisplayScreen)
{
    ui->setupUi(this);
    // Must be initialized before setSource(): the status-changed handler pushes it to QML
    transitionDurationMs = 500;
    dispView = new QQuickView;
    dispView->setResizeMode(QQuickView::SizeRootObjectToView);
    imProvider = new SpImageProvider;
    dispView->engine()->addImageProvider(QLatin1String("improvider"),imProvider);
    displayContainer = QWidget::createWindowContainer(dispView,this);
    connect(dispView, &QQuickView::statusChanged,
            this, &ProjectorDisplayScreen::handleDisplayStatusChanged);
    dispView->setSource(QUrl("qrc:/qml/qml/DisplayArea.qml"));
    ui->verticalLayout->addWidget(displayContainer);

    backImSwitch1 = backImSwitch2 = textImSwitch1 = textImSwitch2 = false;
    back1to2 = text1to2 = isNewBack = true;
    tranType = TR_NONE;
    backType = B_NONE;
    m_color.setRgb(0,0,0,0);// = QColor(QColor::black());
    ndiBackOffset = QPoint(0, 0);
    ndiOutputEnabled = false;
    previewEnabled = false;
    m_windowSuppressed = false;
    transitionDurationMs = 500;
    m_displayIndex = ++g_projectorDisplayCounter;
    m_displaySignalsConnected = false;
    m_hasCurrentVideoSource = false;
    m_currentVideoFillMode = int(Qt::KeepAspectRatio);
    m_currentVideoLoops = int(QMediaPlayer::Once);
    ndiSender = new NdiSlideSender(QString("SoftProjector Slides %1").arg(m_displayIndex), this);
    ndiTransitionTimer = new QTimer(this);
    ndiTransitionTimer->setInterval(33);
    connect(ndiTransitionTimer, &QTimer::timeout,
            this, &ProjectorDisplayScreen::sendNdiTransitionFrame);
    handleDisplayStatusChanged(dispView->status());
}

ProjectorDisplayScreen::~ProjectorDisplayScreen()
{
    delete dispView;
    delete ui;
}

void ProjectorDisplayScreen::resetImGenSize()
{
    setOutputSize(this->size());
}

void ProjectorDisplayScreen::setOutputSize(const QSize &size)
{
    if (!size.isValid())
        return;

    ndiTransitionTimer->stop();
    ndiCurrentFrame = QImage();
    ndiTransitionStartFrame = QImage();
    ndiTransitionTargetFrame = QImage();
    ndiTransitionFrame = QImage();
    imGen.setScreenSize(size);
    applyOutputSizeToView();
}

void ProjectorDisplayScreen::showDisplayWindow()
{
    // NDI-only mode: content is still rendered and streamed, but no window
    // is ever presented on a screen.
    if (m_windowSuppressed)
        return;

    if (displayContainer)
        displayContainer->show();
    if (dispView)
        dispView->show();

    if (windowState() & Qt::WindowFullScreen)
        setWindowState(windowState() & ~Qt::WindowFullScreen);

    showNormal();
    show();

    // Re-apply the target geometry once the native window exists; setting it
    // before the window was created can be rejected by the window manager.
    const QVariant target = property("spTargetGeometry");
    if (target.isValid())
        setGeometry(target.toRect());

#ifdef Q_OS_MACOS
    // Cover the menu bar and Dock when projecting full screen (non-compact mode)
    spSetMacWindowAboveMenuBar(this,
                               (windowFlags() & Qt::FramelessWindowHint) != 0,
                               (windowFlags() & Qt::WindowStaysOnTopHint) != 0);
#endif
}

void ProjectorDisplayScreen::hideDisplayWindow()
{
    // showNormal() below would briefly map a never-shown window
    if (m_windowSuppressed && !isVisible())
        return;

    if (dispView)
        dispView->hide();
    if (displayContainer)
        displayContainer->hide();

    if (windowState() & Qt::WindowFullScreen)
        setWindowState(windowState() & ~Qt::WindowFullScreen);
    showNormal();

    hide();
}

void ProjectorDisplayScreen::setNdiOutputEnabled(bool enabled)
{
    ndiOutputEnabled = enabled;
    ndiSender->setStreamingEnabled(enabled);

    if (!ndiOutputEnabled) {
        ndiTransitionTimer->stop();
        ndiCurrentFrame = QImage();
        ndiTransitionStartFrame = QImage();
        ndiTransitionTargetFrame = QImage();
        ndiTransitionFrame = QImage();
        return;
    }

    if (backType == B_VIDEO)
        clearNdiFrame();
    else if (!ndiBackPixmap.isNull() || !ndiTextPixmap.isNull())
        updateNdiFrame();
}

void ProjectorDisplayScreen::setWindowSuppressed(bool suppressed)
{
    m_windowSuppressed = suppressed;
    if (m_windowSuppressed && isVisible())
        hideDisplayWindow();
}

void ProjectorDisplayScreen::setPreviewEnabled(bool enabled)
{
    previewEnabled = enabled;
    if (!previewEnabled)
        return;

    // Push the current output right away so the preview is not empty
    QImage frame;
    if (backType == B_VIDEO) {
        const QSize frameSize = imGen.getScreenSize();
        if (frameSize.isValid()) {
            frame = QImage(frameSize, QImage::Format_RGB32);
            frame.fill(Qt::black);
        }
    } else {
        frame = composeNdiFrame();
    }
    if (!frame.isNull())
        emit previewFrameChanged(frame);
}

void ProjectorDisplayScreen::setTransitionDurationMs(int durationMs)
{
    transitionDurationMs = qBound(0, durationMs, 10000);
    applyTransitionDurationToView();
}

void ProjectorDisplayScreen::connectDisplaySignals()
{
    if (m_displaySignalsConnected)
        return;

    QObject *dispObj = displayRootObject(dispView);
    if (!dispObj)
        return;

    connect(dispObj, SIGNAL(exitClicked()), this, SLOT(exitSlideClicked()), Qt::UniqueConnection);
    connect(dispObj, SIGNAL(nextClicked()), this, SLOT(nextSlideClicked()), Qt::UniqueConnection);
    connect(dispObj, SIGNAL(prevClicked()), this, SLOT(prevSlideClicked()), Qt::UniqueConnection);

    connect(dispObj, SIGNAL(positionChanged(int)), this, SLOT(videoPositionChanged(int)), Qt::UniqueConnection);
    connect(dispObj, SIGNAL(durationChanged(int)), this, SLOT(videoDurationChanged(int)), Qt::UniqueConnection);
    connect(dispObj, SIGNAL(playbackStateChanged(int)), this, SLOT(videoPlaybackStateChanged(int)), Qt::UniqueConnection);
    connect(dispObj, SIGNAL(playbackStopped()), this, SLOT(playbackStopped()), Qt::UniqueConnection);

    m_displaySignalsConnected = true;
}

void ProjectorDisplayScreen::handleDisplayStatusChanged(QQuickView::Status status)
{
    if (status == QQuickView::Ready) {
        spStartupLog(QString("ProjectorDisplayScreen %1: QML ready").arg(m_displayIndex));
        connectDisplaySignals();
        applyOutputSizeToView();
        applyTransitionDurationToView();
        syncDisplayToView();
        return;
    }

    if (status == QQuickView::Error) {
        const QList<QQmlError> errors = dispView->errors();
        for (int i = 0; i < errors.size(); ++i)
            spStartupLog(QString("ProjectorDisplayScreen %1: QML error: %2")
                         .arg(m_displayIndex)
                         .arg(errors.at(i).toString()));
        return;
    }

    if (status == QQuickView::Loading)
        spStartupLog(QString("ProjectorDisplayScreen %1: QML loading").arg(m_displayIndex));
    else if (status == QQuickView::Null)
        spStartupLog(QString("ProjectorDisplayScreen %1: QML null").arg(m_displayIndex));
}

void ProjectorDisplayScreen::syncDisplayToView()
{
    QObject *root = displayRootObject(dispView);
    if (!root)
        return;

    applyOutputSizeToView();
    applyTransitionDurationToView();

    if (!ndiBackPixmap.isNull())
        applyBackPixmapToView(ndiBackPixmap);

    applyTextPixmapToView(ndiTextPixmap);

    if (backType == B_VIDEO && m_hasCurrentVideoSource) {
        QObject *item = root->findChild<QObject*>("player");
        QObject *item2 = root->findChild<QObject*>("vidOut");

        setVideoSource(item, m_currentVideoSource);
        if (item)
            item->setProperty("loops", m_currentVideoLoops);
        if (item2)
            item2->setProperty("fillMode", m_currentVideoFillMode);
    }

    updateScreen();
}

void ProjectorDisplayScreen::applyOutputSizeToView()
{
    QObject *root = displayRootObject(dispView);
    if (!root)
        return;

    const QSize outputSize = imGen.getScreenSize();
    root->setProperty("outputWidth", outputSize.width());
    root->setProperty("outputHeight", outputSize.height());
}

void ProjectorDisplayScreen::applyTransitionDurationToView()
{
    QObject *root = displayRootObject(dispView);
    if (!root)
        return;

    root->setProperty("tranTime", transitionDurationMs);
}

void ProjectorDisplayScreen::applyBackPixmapToView(const QPixmap &p)
{
    QObject *root = displayRootObject(dispView);
    if (!root)
        return;

    QPixmap pixmap = p;
    imProvider->setPixMap(pixmap);
    back1to2 = (!back1to2);

    QObject *item1 = root->findChild<QObject*>("backImage1");
    QObject *item2 = root->findChild<QObject*>("backImage2");
    if(item1 && item2)
    {
        if(back1to2)
        {
            backImSwitch2 = (!backImSwitch2);
            if(backImSwitch2)
                item2->setProperty("source","image://improvider/imB2a");
            else
                item2->setProperty("source","image://improvider/imB2b");

            item2->setProperty("y", ndiBackOffset.y());
            item2->setProperty("x", ndiBackOffset.x());
        }
        else
        {
            backImSwitch1 = (!backImSwitch1);
            if(backImSwitch1)
                item1->setProperty("source","image://improvider/imB1a");
            else
                item1->setProperty("source","image://improvider/imB1b");

            item1->setProperty("y", ndiBackOffset.y());
            item1->setProperty("x", ndiBackOffset.x());
        }
    }
}

void ProjectorDisplayScreen::applyTextPixmapToView(const QPixmap &p)
{
    QObject *root = displayRootObject(dispView);
    if (!root)
        return;

    QPixmap pixmap = p;
    imProvider->setPixMap(pixmap);
    text1to2 = (!text1to2);

    QObject *item1 = root->findChild<QObject*>("textImage1");
    QObject *item2 = root->findChild<QObject*>("textImage2");
    if(item1 && item2)
    {
        if(text1to2)
        {
            textImSwitch2 = (!textImSwitch2);
            if(textImSwitch2)
                item2->setProperty("source","image://improvider/imT2a");
            else
                item2->setProperty("source","image://improvider/imT2b");
        }
        else
        {
            textImSwitch1 = (!textImSwitch1);
            if(textImSwitch1)
                item1->setProperty("source","image://improvider/imT1a");
            else
                item1->setProperty("source","image://improvider/imT1b");
        }
    }
}

void ProjectorDisplayScreen::setBackPixmap(QPixmap p, int fillMode)
{
    // fill mode -->>  0 = Strech, 1 = keep aspect, 2 = keep aspect by expanding

    if(back.cacheKey() == p.cacheKey())
    {
        isNewBack = false;
        return;
    }
    back = p;
    isNewBack = true;

    switch(fillMode)
    {
    case 0:
        p = p.scaled(imGen.getScreenSize(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        break;
    case 1:
        p = p.scaled(imGen.getScreenSize(),Qt::KeepAspectRatio,Qt::SmoothTransformation);
        break;
    case 2:
        p = p.scaled(imGen.getScreenSize(),Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation);
        break;
    default:
        // Do No Scaling/resizing
        break;
    }

    ndiBackPixmap = p;
    ndiBackOffset = QPoint(0, 0);
    if(p.height()<imGen.height())
        ndiBackOffset.setY((imGen.height()-p.height())/2);
    if(p.width()<imGen.width())
        ndiBackOffset.setX((imGen.width()-p.width())/2);

    QObject *root = displayRootObject(dispView);
    if(!root)
    {
        spStartupLog("ProjectorDisplayScreen: rootObject not ready in setBackPixmap");
        return;
    }

    applyBackPixmapToView(p);
}

void ProjectorDisplayScreen::setBackPixmap(QPixmap p, QColor c)
{
    if(backType == 0)
        setBackPixmap(imGen.generateColorImage(c),0);
    else if(backType == 1)
        setBackPixmap(p,0);
    else if(backType ==2)
        setBackPixmap(imGen.generateEmptyImage(),0);
}

void ProjectorDisplayScreen::setTextPixmap(QPixmap p)
{
    ndiTextPixmap = p;

    QObject *root = displayRootObject(dispView);
    if(!root)
    {
        spStartupLog("ProjectorDisplayScreen: rootObject not ready in setTextPixmap");
        return;
    }

    applyTextPixmapToView(p);
}

void ProjectorDisplayScreen::setBackVideo(QString path)
{
    m_currentVideoSource = QUrl::fromUserInput(path);
    m_hasCurrentVideoSource = true;
    m_currentVideoLoops = int(QMediaPlayer::Infinite);
    m_currentVideoFillMode = int(Qt::IgnoreAspectRatio);

    QObject *root = displayRootObject(dispView);
    if(!root)
        return;

    QObject *item = root->findChild<QObject*>("player");
    QObject *item2 = root->findChild<QObject*>("vidOut");

    setVideoSource(item, m_currentVideoSource);
    if(item)
        item->setProperty("loops", m_currentVideoLoops);
    if(item2)
        item2->setProperty("fillMode", m_currentVideoFillMode);
}

void ProjectorDisplayScreen::setVideoSource(QObject* playerObject, QUrl path)
{
//#if  (defined(Q_OS_UNIX))
//    // Prefix "file://" to the file name only for Unix like systems.
//    path = "file://" + path;
//#endif
//    playerObject->setProperty("source",path);
    if(playerObject)
        playerObject->setProperty("source", path);
}

void ProjectorDisplayScreen::updateScreen()
{
    QObject *root = displayRootObject(dispView);
    if(!root)
    {
        spStartupLog("ProjectorDisplayScreen: rootObject not ready in updateScreen");
        return;
    }

    QMetaObject::invokeMethod(root,"stopTransitions");
    //    QString tranType = "seq";

    // if background is a video, play video, else stop it.
    if(backType == B_VIDEO)
    {
        QMetaObject::invokeMethod(root,"playVideo");
    }
    else
    {
        QMetaObject::invokeMethod(root,"stopVideo");
    }

    if(text1to2 && back1to2)
    {
        if(isNewBack)
            QMetaObject::invokeMethod(root,"transitionBack1to2",Q_ARG(QVariant,tranType));
        QMetaObject::invokeMethod(root,"transitionText1to2",Q_ARG(QVariant,tranType));
    }
    else if(text1to2 && (!back1to2))
    {
        if(isNewBack)
            QMetaObject::invokeMethod(root,"transitionBack2to1",Q_ARG(QVariant,tranType));
        QMetaObject::invokeMethod(root,"transitionText1to2",Q_ARG(QVariant,tranType));
    }
    else if((!text1to2) && back1to2)
    {
        if(isNewBack)
            QMetaObject::invokeMethod(root,"transitionBack1to2",Q_ARG(QVariant,tranType));
        QMetaObject::invokeMethod(root,"transitionText2to1",Q_ARG(QVariant,tranType));
    }
    else
    {
        if(isNewBack)
            QMetaObject::invokeMethod(root,"transitionBack2to1",Q_ARG(QVariant,tranType));
        QMetaObject::invokeMethod(root,"transitionText2to1",Q_ARG(QVariant,tranType));
    }
}

void ProjectorDisplayScreen::exitSlideClicked()
{
    emit exitSlide();
}

void ProjectorDisplayScreen::nextSlideClicked()
{
    emit nextSlide();
}

void ProjectorDisplayScreen::prevSlideClicked()
{
    emit prevSlide();
}

void ProjectorDisplayScreen::videoPositionChanged(int position)
{
    emit videoPositionChanged((qint64)position);
}

void ProjectorDisplayScreen::videoDurationChanged(int duration)
{
    emit videoDurationChanged((qint64)duration);
}

void ProjectorDisplayScreen::videoPlaybackStateChanged(int state)
{
    emit videoPlaybackStateChanged((QMediaPlayer::PlaybackState)state);
}

void ProjectorDisplayScreen::keyReleaseEvent(QKeyEvent *event)
{
    // Will get called when a key is released
    int key = event->key();
    if(key == Qt::Key_Left)
        emit prevSlide();
    else if(key == Qt::Key_Up)
        emit prevSlide();
    else if(key == Qt::Key_PageUp)
        emit prevSlide();
    else if(key == Qt::Key_Back)
        emit prevSlide();
    else if(key == Qt::Key_Right)
        emit nextSlide();
    else if(key == Qt::Key_Down)
        emit nextSlide();
    else if(key == Qt::Key_PageDown)
        emit nextSlide();
    else if(key == Qt::Key_Forward)
        emit nextSlide();
    else if(key == Qt::Key_Enter)
        emit nextSlide();
    else if(key == Qt::Key_Return)
        emit nextSlide();
    else if(key == Qt::Key_Escape)
        emit exitSlide();
    else
        QWidget::keyReleaseEvent(event);
}

void ProjectorDisplayScreen::renderNotText()
{
    m_hasCurrentVideoSource = false;
    // Always fade out when clearing text, regardless of the previous content's transition type
    tranType = TR_FADE;
    setTextPixmap(imGen.generateEmptyImage());
    updateScreen();
    // Fade the NDI output too (the window's QML transition doesn't render while minimized)
    updateNdiFrame();
}

void ProjectorDisplayScreen::renderPassiveText(QPixmap &back, bool useBack)
{
    m_hasCurrentVideoSource = false;
    tranType = TR_FADE;
    setTextPixmap(imGen.generateEmptyImage());
    if(useBack)
    {
        backType = B_PICTURE;
        setBackPixmap(back,0);
    }
    else
    {
        backType = B_NONE;
        setBackPixmap(imGen.generateColorImage(m_color),0);
    }

    updateScreen();
    updateNdiFrame();
}

void ProjectorDisplayScreen::renderBibleText(Verse bVerse, BibleSettings &bSets)
{
    m_hasCurrentVideoSource = false;
    // TODO: This is temporary until database is fixed
    if(bSets.useFading)
    {
        tranType = TR_FADE;
    }
    else
    {
        tranType = TR_NONE;
    }

    if(bSets.useBackground)
    {
        setBackPixmap(bSets.backgroundPix,0);
        backType = B_PICTURE;
    }
    else
    {
        setBackPixmap(imGen.generateColorImage(m_color),0);
        backType = B_NONE;
    }

    //tranType = bSets.transitionType;
    //backType = bSets.backgroundType;
    setTextPixmap(imGen.generateBibleImage(bVerse,bSets));
    //setBackPixmap(bSets.backgroundPix,bSets.backgroundColor);
    //if(backType ==2)
    //{
    //    setVideoSource(bSets.backgroundVideoPath);
    //}

    updateScreen();
    updateNdiFrame();
}

void ProjectorDisplayScreen::renderSongText(Stanza stanza, SongSettings &sSets)
{
    m_hasCurrentVideoSource = false;
    // TODO: This is temporary until database is fixed
    if(sSets.useFading)
    {
        tranType = TR_FADE;
    }
    else
    {
        tranType = TR_NONE;
    }

    if(sSets.useBackground)
    {
        setBackPixmap(sSets.backgroundPix,0);
        backType = B_PICTURE;
    }
    else
    {
        setBackPixmap(imGen.generateColorImage(m_color),0);
        backType = B_NONE;
    }

    setTextPixmap(imGen.generateSongImage(stanza,sSets));
    //if(sSets.backgroundType == 1)
    //    setBackPixmap(sSets.backgroundPix,0);
    //else
    //    setBackPixmap(imGen.generateColorImage(m_color),0);
    //tranType = sSets.transitionType;
    updateScreen();
    updateNdiFrame();
}

void ProjectorDisplayScreen::renderAnnounceText(AnnounceSlide announce, TextSettings &aSets)
{
    m_hasCurrentVideoSource = false;
    // TODO: This is temporary until database is fixed
    if(aSets.useFading)
    {
        tranType = TR_FADE;
    }
    else
    {
        tranType = TR_NONE;
    }

    if(aSets.useBackground)
    {
        setBackPixmap(aSets.backgroundPix,0);
        backType = B_PICTURE;
    }
    else
    {
        setBackPixmap(imGen.generateColorImage(m_color),0);
        backType = B_NONE;
    }

    setTextPixmap(imGen.generateAnnounceImage(announce,aSets));
    //if(aSets.transitionType == 1)
    //    setBackPixmap(aSets.backgroundPix,0);
    //else
    //    setBackPixmap(imGen.generateColorImage(m_color),0);
    //tranType = aSets.transitionType;
    updateScreen();
    updateNdiFrame();
}

void ProjectorDisplayScreen::renderSlideShow(QPixmap slide, SlideShowSettings &ssSets)
{
    m_hasCurrentVideoSource = false;
    tranType = TR_FADE;

    bool expand;
    if(slide.width()<imGen.width() && slide.height()<imGen.height())
        expand = ssSets.expandSmall;
    else
        expand = true;

    setTextPixmap(imGen.generateEmptyImage());
    if(expand)
        setBackPixmap(slide,ssSets.fitType +1);
    else
        setBackPixmap(slide,3);
    updateScreen();
    updateNdiFrame();

}

void ProjectorDisplayScreen::renderVideo(VideoInfo videoDetails)
{
    backType = B_VIDEO;
    m_currentVideoSource = videoDetails.filePath;
    m_hasCurrentVideoSource = true;
    m_currentVideoLoops = int(QMediaPlayer::Once);
    m_currentVideoFillMode = int(Qt::KeepAspectRatio);
    setTextPixmap(imGen.generateEmptyImage());
    setBackPixmap(imGen.generateColorImage(m_color),0);
    QObject *root = displayRootObject(dispView);
    if(!root)
        return;

    QObject *item = root->findChild<QObject*>("player");
    QObject *item2 = root->findChild<QObject*>("vidOut");

    setVideoSource(item, m_currentVideoSource);

    if(item)
        item->setProperty("loops", m_currentVideoLoops);
    if(item2)
        item2->setProperty("fillMode", m_currentVideoFillMode);

    updateScreen();
    clearNdiFrame();
}

void ProjectorDisplayScreen::playVideo()
{
    QObject *root = displayRootObject(dispView);
    if(root)
        QMetaObject::invokeMethod(root,"playVideo");
}

void ProjectorDisplayScreen::pauseVideo()
{
    QObject *root = displayRootObject(dispView);
    if(root)
        QMetaObject::invokeMethod(root,"pauseVideo");
}

void ProjectorDisplayScreen::stopVideo()
{
    QObject *root = displayRootObject(dispView);
    if(root)
        QMetaObject::invokeMethod(root,"stopVideo");
}

void ProjectorDisplayScreen::playbackStopped()
{
    emit videoStopped();
}

void ProjectorDisplayScreen::setVideoVolume(int level)
{
    float vol = 1.0*level/100;
    QObject *root = displayRootObject(dispView);
    if(root)
        QMetaObject::invokeMethod(root,"setVideoVolume",Q_ARG(QVariant,vol));
}

void ProjectorDisplayScreen::setVideoMuted(bool muted)
{
    QObject *root = displayRootObject(dispView);
    if(root)
        QMetaObject::invokeMethod(root,"setVideoMuted",Q_ARG(QVariant,muted));
}

void ProjectorDisplayScreen::setVideoPosition(qint64 position)
{
    QObject *root = displayRootObject(dispView);
    if(root)
        QMetaObject::invokeMethod(root,"setVideoPosition",Q_ARG(QVariant,position));
}

void ProjectorDisplayScreen::updateNdiFrame()
{
    if(!ndiOutputEnabled && !previewEnabled)
        return;

    const QImage frame = composeNdiFrame();
    if(previewEnabled && !frame.isNull())
        emit previewFrameChanged(frame);
    if(ndiOutputEnabled)
        submitNdiFrame(frame, true);
}

QImage ProjectorDisplayScreen::composeNdiFrame()
{
    QSize frameSize = imGen.getScreenSize();
    if(!frameSize.isValid())
        return QImage();

    QImage frame(frameSize, QImage::Format_RGB32);
    frame.fill(Qt::black);

    QPainter painter(&frame);
    if(!ndiBackPixmap.isNull())
        painter.drawPixmap(ndiBackOffset, ndiBackPixmap);
    if(!ndiTextPixmap.isNull())
        painter.drawPixmap(0, 0, ndiTextPixmap);
    painter.end();

    return frame;
}

void ProjectorDisplayScreen::submitNdiFrame(const QImage &frame, bool allowTransition)
{
    if(!ndiOutputEnabled || frame.isNull())
        return;

    if(ndiTransitionTimer->isActive()
            && !ndiTransitionStartFrame.isNull()
            && !ndiTransitionTargetFrame.isNull())
    {
        const qreal progress = qBound<qreal>(0.0,
                                             qreal(ndiTransitionElapsed.elapsed()) / qMax(1, transitionDurationMs),
                                             1.0);
        blendRgb32Frames(ndiTransitionStartFrame, ndiTransitionTargetFrame, progress, ndiTransitionFrame);
        ndiCurrentFrame = ndiTransitionFrame;
        ndiTransitionTimer->stop();
    }
    else if(ndiTransitionTimer->isActive())
    {
        ndiTransitionTimer->stop();
    }

    const bool canTransition = allowTransition
            && tranType == TR_FADE
            && transitionDurationMs > 0
            && !ndiCurrentFrame.isNull()
            && ndiCurrentFrame.size() == frame.size();

    if(!canTransition)
    {
        ndiCurrentFrame = frame;
        ndiTransitionStartFrame = QImage();
        ndiTransitionTargetFrame = QImage();
        ndiTransitionFrame = QImage();
        ndiSender->submitFrame(frame);
        return;
    }

    ndiTransitionStartFrame = ndiCurrentFrame;
    ndiTransitionTargetFrame = frame;
    ndiTransitionElapsed.restart();
    sendNdiTransitionFrame();
    ndiTransitionTimer->start();
}

void ProjectorDisplayScreen::sendNdiTransitionFrame()
{
    if(!ndiOutputEnabled || ndiTransitionStartFrame.isNull() || ndiTransitionTargetFrame.isNull())
    {
        ndiTransitionTimer->stop();
        return;
    }

    const qreal progress = qBound<qreal>(0.0,
                                         qreal(ndiTransitionElapsed.elapsed()) / qMax(1, transitionDurationMs),
                                         1.0);

    blendRgb32Frames(ndiTransitionStartFrame, ndiTransitionTargetFrame, progress, ndiTransitionFrame);
    ndiSender->submitFrame(ndiTransitionFrame);

    if(progress >= 1.0)
    {
        ndiTransitionTimer->stop();
        ndiCurrentFrame = ndiTransitionTargetFrame;
        ndiTransitionStartFrame = QImage();
        ndiTransitionTargetFrame = QImage();
        ndiTransitionFrame = QImage();
    }
}

void ProjectorDisplayScreen::clearNdiFrame()
{
    if(!ndiOutputEnabled && !previewEnabled)
        return;

    if(ndiOutputEnabled)
        ndiTransitionTimer->stop();
    QSize frameSize = imGen.getScreenSize();
    if(!frameSize.isValid())
        return;

    QImage frame(frameSize, QImage::Format_RGB32);
    frame.fill(Qt::black);
    if(previewEnabled)
        emit previewFrameChanged(frame);
    if(ndiOutputEnabled)
        submitNdiFrame(frame, false);
}

void ProjectorDisplayScreen::positionControls(DisplayControlsSettings &dSettings)
{
    //mySettings = dSettings;

    // set icon size
    int buttonSize(dSettings.buttonSize);
    if(buttonSize == 0)
        buttonSize = 16;
    else if(buttonSize == 1)
        buttonSize = 24;
    else if(buttonSize == 2)
        buttonSize = 32;
    else if(buttonSize == 3)
        buttonSize = 48;
    else if(buttonSize == 4)
        buttonSize = 64;
    else if(buttonSize == 5)
        buttonSize = 96;
    else
        buttonSize = 48;


    // calculate button position
    int y(this->height()), x(this->width()), margin(20);

    // calculate y position
    if(dSettings.alignmentV==0)//top
        y = margin;
    else if(dSettings.alignmentV==1)//middle
        y = (y-buttonSize)/2;
    else if(dSettings.alignmentV==2)//buttom
        y = y-buttonSize-margin;
    else
        y = y-buttonSize-margin;

    // calculate x position
    int xt((buttonSize*3)+20); //total width of the button group
    if(dSettings.alignmentH==0)
        x = margin;
    else if(dSettings.alignmentH==1)
        x = (x-xt)/2;
    else if (dSettings.alignmentH==2)
        x = x-xt-margin;
    else
        x = (x-xt)/2;

    QObject *root = displayRootObject(dispView);
    if(root)
        QMetaObject::invokeMethod(root,"positionControls",Q_ARG(QVariant,x),Q_ARG(QVariant,y),Q_ARG(QVariant,buttonSize),Q_ARG(QVariant,dSettings.opacity));

}

void ProjectorDisplayScreen::setControlsVisible(bool visible)
{
    QObject *root = displayRootObject(dispView);
    if(root)
        QMetaObject::invokeMethod(root,"setControlsVisible",Q_ARG(QVariant,visible));
}
