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

#ifndef NDISLIDESENDER_HPP
#define NDISLIDESENDER_HPP

#include <QObject>
#include <QByteArray>
#include <QColor>
#include <QImage>
#include <QSize>
#include <QString>

#ifdef HAS_NDI_SDK
#include <Processing.NDI.Lib.h>
#include <Processing.NDI.DynamicLoad.h>
#endif

class QTimer;

class NdiSlideSender : public QObject
{
public:
    explicit NdiSlideSender(const QString &sourceName, QObject *parent = 0);
    ~NdiSlideSender();

    void setStreamingEnabled(bool enabled);
    void submitFrame(const QImage &frame);
    void clearFrame(const QSize &size, const QColor &color = Qt::black);

    // The NDI runtime is loaded lazily at run time, so the app starts and works without it.
    static bool isRuntimeAvailable();
    static QString runtimeErrorString();

private:
    void ensureSender();
    void destroySender();
    void sendCurrentFrame();

    QImage m_currentFrame;
    QTimer *m_sendTimer;
    QString m_sourceName;
    QByteArray m_sourceNameUtf8;
    bool m_isAvailable;
    bool m_streamingEnabled;

#ifdef HAS_NDI_SDK
    NDIlib_send_instance_t m_sender;
    const NDIlib_v6 *m_ndi;
#endif
};

#endif // NDISLIDESENDER_HPP
