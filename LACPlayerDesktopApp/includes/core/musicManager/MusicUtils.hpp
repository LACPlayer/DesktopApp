#ifndef MUSICUTILS_HPP
#define MUSICUTILS_HPP

#include "MusicStruct.hpp"

#include <QByteArray>
#include <QString>
#include <QVariant>
#include <taglib/tpropertymap.h>

namespace TagLib
{

class File;

}

class QSqlQuery;

namespace MusicUtils
{

struct ScannedFile
{
    MusicTrack track;
    QByteArray cover;
    QString lyrics;
};

bool isAudioFile(const QString& path);
QString extractLyrics(TagLib::File* file, const TagLib::PropertyMap& properties);
QByteArray folderCover(const QString& folderPath);
bool readTrack(const QString& path, ScannedFile& out);
bool run(QSqlQuery& query, QString* errorMessage);
void setError(QString* errorMessage, const QString& text);
QVariant nullIfEmpty(const QString& value);
QVariant nullIfZero(int value);

} // namespace MusicUtils

#endif
