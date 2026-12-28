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

auto isAudioFile(const QString& path) -> bool;
auto extractLyrics(TagLib::File* file, const TagLib::PropertyMap& properties) -> QString;
auto folderCover(const QString& folderPath) -> QByteArray;
auto readTrack(const QString& path, ScannedFile& out) -> bool;
auto run(QSqlQuery& query, QString* errorMessage) -> bool;
void setError(QString* errorMessage, const QString& text);
auto nullIfEmpty(const QString& value) -> QVariant;
auto nullIfZero(int value) -> QVariant;

} // namespace MusicUtils

#endif
