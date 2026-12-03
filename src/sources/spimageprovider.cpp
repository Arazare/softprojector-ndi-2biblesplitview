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

#include "../headers/spimageprovider.hpp"

SpImageProvider::SpImageProvider() :
    QQuickImageProvider(QQuickImageProvider::Pixmap)
{
}

QPixmap SpImageProvider::requestPixmap(const QString &id, QSize *size, const QSize &requestedSize)
{
    Q_UNUSED(id);
    Q_UNUSED(requestedSize);

    if (m_pixmap.isNull())
    {
        // Return a transparent placeholder so QML doesn't warn before the first image is set
        QPixmap empty(1, 1);
        empty.fill(Qt::transparent);
        if (size)
            *size = empty.size();
        return empty;
    }

    if (size)
        *size = m_pixmap.size();
    return m_pixmap;
}

void SpImageProvider::setPixMap(QPixmap &p)
{
    m_pixmap = p;
}
