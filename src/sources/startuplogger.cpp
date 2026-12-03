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

#include "../headers/startuplogger.hpp"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTextStream>

QString spStartupLogDirectory()
{
    QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataRoot.isEmpty())
        dataRoot = QDir::homePath() + QDir::separator() + "SoftProjector";

    QDir dataDir(dataRoot);
    if (!dataDir.exists())
        dataDir.mkpath(".");

    QString logDirPath = dataDir.filePath("Logs");
    QDir logDir(logDirPath);
    if (!logDir.exists())
        logDir.mkpath(".");

    return logDir.absolutePath();
}

QString spStartupLogPath()
{
    QString logDirPath = spStartupLogDirectory();
    QString fileName = QString("startup-%1.log").arg(QDate::currentDate().toString("yyyy-MM-dd"));
    return QDir(logDirPath).filePath(fileName);
}

void spStartupLog(const QString &message)
{
    QFile file(spStartupLogPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        return;

    QTextStream stream(&file);
    stream << QDateTime::currentDateTime().toString(Qt::ISODateWithMs)
           << " | " << message << '\n';
}
