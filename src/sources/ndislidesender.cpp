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

#include "../headers/ndislidesender.hpp"

#include <QPainter>
#include <QTimer>
#include <cstring>

NdiSlideSender::NdiSlideSender(const QString &sourceName, QObject *parent)
    : QObject(parent),
      m_sendTimer(new QTimer(this)),
      m_sourceName(sourceName),
      m_isAvailable(true),
      m_streamingEnabled(false)
#ifdef HAS_NDI_SDK
    , m_sender(NULL)
#endif
{
    m_sendTimer->setInterval(33);
    connect(m_sendTimer, &QTimer::timeout, this, &NdiSlideSender::sendCurrentFrame);
}

NdiSlideSender::~NdiSlideSender()
{
#ifdef HAS_NDI_SDK
    destroySender();
#endif
}

void NdiSlideSender::setStreamingEnabled(bool enabled)
{
    m_streamingEnabled = enabled;

    if (!m_streamingEnabled) {
        m_currentFrame = QImage();
        destroySender();
    }
}

void NdiSlideSender::submitFrame(const QImage &frame)
{
    if (!m_streamingEnabled) {
        return;
    }

    if (frame.isNull()) {
        return;
    }

    QImage rgbFrame = frame.format() == QImage::Format_RGB32 ? frame : frame.convertToFormat(QImage::Format_RGB32);
    if (rgbFrame.width() % 2 != 0) {
        QImage paddedFrame(rgbFrame.width() + 1, rgbFrame.height(), QImage::Format_RGB32);
        paddedFrame.fill(Qt::black);

        QPainter painter(&paddedFrame);
        painter.drawImage(0, 0, rgbFrame);
        painter.end();

        rgbFrame = paddedFrame;
    }

    const bool shouldSendImmediately = !m_sendTimer->isActive();
    m_currentFrame = rgbFrame;
    ensureSender();
    if (!m_isAvailable) {
        return;
    }

    if (shouldSendImmediately) {
        sendCurrentFrame();
    }

    if (!m_sendTimer->isActive()) {
        m_sendTimer->start();
    }
}

void NdiSlideSender::clearFrame(const QSize &size, const QColor &color)
{
    if (!m_streamingEnabled) {
        return;
    }

    if (!size.isValid()) {
        return;
    }

    QImage frame(size, QImage::Format_RGB32);
    frame.fill(color);
    submitFrame(frame);
}

void NdiSlideSender::ensureSender()
{
#ifdef HAS_NDI_SDK
    if (!m_isAvailable || m_sender) {
        return;
    }

    if (!NDIlib_initialize()) {
        m_isAvailable = false;
        return;
    }

    m_sourceNameUtf8 = m_sourceName.toUtf8();

    NDIlib_send_create_t sendCreate;
    std::memset(&sendCreate, 0, sizeof(sendCreate));
    sendCreate.p_ndi_name = m_sourceNameUtf8.constData();
    sendCreate.clock_video = false;
    sendCreate.clock_audio = false;

    m_sender = NDIlib_send_create(&sendCreate);
    if (!m_sender) {
        m_isAvailable = false;
        NDIlib_destroy();
    }
#else
    m_isAvailable = false;
#endif
}

void NdiSlideSender::destroySender()
{
#ifdef HAS_NDI_SDK
    if (m_sendTimer->isActive()) {
        m_sendTimer->stop();
    }

    if (m_sender) {
        NDIlib_send_destroy(m_sender);
        m_sender = NULL;
        NDIlib_destroy();
    }
#endif
}

void NdiSlideSender::sendCurrentFrame()
{
#ifdef HAS_NDI_SDK
    if (!m_streamingEnabled) {
        return;
    }

    if (!m_sender || m_currentFrame.isNull()) {
        return;
    }

    if (NDIlib_send_get_no_connections(m_sender, 0) <= 0) {
        return;
    }

    NDIlib_video_frame_v2_t videoFrame;
    std::memset(&videoFrame, 0, sizeof(videoFrame));
    videoFrame.xres = m_currentFrame.width();
    videoFrame.yres = m_currentFrame.height();
    videoFrame.FourCC = NDIlib_FourCC_type_BGRX;
    videoFrame.frame_rate_N = 30000;
    videoFrame.frame_rate_D = 1001;
    videoFrame.picture_aspect_ratio = videoFrame.yres > 0 ? float(videoFrame.xres) / float(videoFrame.yres) : 0.0f;
    videoFrame.frame_format_type = NDIlib_frame_format_type_progressive;
    videoFrame.timecode = NDIlib_send_timecode_synthesize;
    videoFrame.p_data = const_cast<uint8_t *>(m_currentFrame.constBits());
    videoFrame.line_stride_in_bytes = m_currentFrame.bytesPerLine();

    NDIlib_send_send_video_v2(m_sender, &videoFrame);
#endif
}
