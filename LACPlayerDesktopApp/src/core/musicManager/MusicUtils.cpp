#include "core/musicManager/MusicUtils.hpp"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <taglib/attachedpictureframe.h>
#include <taglib/audioproperties.h>
#include <taglib/fileref.h>
#include <taglib/flacfile.h>
#include <taglib/flacpicture.h>
#include <taglib/id3v2tag.h>
#include <taglib/mp4coverart.h>
#include <taglib/mp4file.h>
#include <taglib/mp4tag.h>
#include <taglib/mpegfile.h>
#include <taglib/opusfile.h>
#include <taglib/tag.h>
#include <taglib/tpropertymap.h>
#include <taglib/unsynchronizedlyricsframe.h>
#include <taglib/vorbisfile.h>
#include <taglib/xiphcomment.h>

namespace MusicUtils
{

const QStringList audioExtensions = {
    "mp3", "flac", "m4a", "mp4", "wav", "ogg", "oga", "opus", "aac", "wma", "aiff", "aif",};

const QStringList folderCoverNames = {
    "cover.jpg", "cover.png", "folder.jpg", "folder.png", "front.jpg", "front.png", "album.jpg"};

auto isAudioFile(
    const QString& path
) -> bool
{
    return audioExtensions.contains(QFileInfo(path).suffix().toLower());
}

struct TagPath
{
#ifdef Q_OS_WIN
    explicit TagPath(
        const QString& path
    )
        : path_(path)
    {
    }
    TagLib::FileName get() const
    {
        return reinterpret_cast<const wchar_t*>(path_.utf16());
    }
    QString path_;
#else
    explicit TagPath(
        const QString& path
    )
        : path_(QFile::encodeName(path))
    {
    }
    auto get() const -> TagLib::FileName
    {
        return path_.constData();
    }
    QByteArray path_;
#endif
};

auto toQString(
    const TagLib::String& value
) -> QString
{
    return QString::fromUtf8(value.toCString(true)).trimmed();
}

auto toByteArray(
    const TagLib::ByteVector& data
) -> QByteArray
{
    return QByteArray(data.data(), static_cast<qsizetype>(data.size()));
}

auto firstXiphPicture(
    TagLib::Ogg::XiphComment* comment
) -> QByteArray
{
    if (!comment || comment->pictureList().isEmpty())
        return {};
    return toByteArray(comment->pictureList().front()->data());
}

auto embeddedCover(
    TagLib::File* file
) -> QByteArray
{
    if (auto* mpeg = dynamic_cast<TagLib::MPEG::File*>(file))
    {
        if (!mpeg->ID3v2Tag())
        {
            return {};
        }
        const auto frames = mpeg->ID3v2Tag()->frameList("APIC");
        if (frames.isEmpty())
        {
            return {};
        }
        auto* picture = dynamic_cast<TagLib::ID3v2::AttachedPictureFrame*>(frames.front());
        return picture ? toByteArray(picture->picture()) : QByteArray();
    }

    if (auto* flac = dynamic_cast<TagLib::FLAC::File*>(file))
    {
        const auto pictures = flac->pictureList();
        return pictures.isEmpty() ? QByteArray() : toByteArray(pictures.front()->data());
    }

    if (auto* mp4 = dynamic_cast<TagLib::MP4::File*>(file))
    {
        if (!mp4->tag() || !mp4->tag()->contains("covr"))
        {
            return {};
        }
        const auto covers = mp4->tag()->item("covr").toCoverArtList();
        return covers.isEmpty() ? QByteArray() : toByteArray(covers.front().data());
    }

    if (auto* vorbis = dynamic_cast<TagLib::Ogg::Vorbis::File*>(file))
        return firstXiphPicture(vorbis->tag());

    if (auto* opus = dynamic_cast<TagLib::Ogg::Opus::File*>(file))
        return firstXiphPicture(opus->tag());

    return {};
}

auto extractLyrics(
    TagLib::File* file, const TagLib::PropertyMap& properties
) -> QString
{
    const auto firstProperty = [&properties](const char* key) -> QString {
        if (!properties.contains(key))
        {
            return {};
        }
        const TagLib::StringList values = properties[key];
        return values.isEmpty() ? QString() : toQString(values.front());
    };

    QString lyrics = firstProperty("LYRICS");
    if (!lyrics.isEmpty())
    {
        return lyrics;
    }

    lyrics = firstProperty("UNSYNCEDLYRICS");
    if (!lyrics.isEmpty())
    {
        return lyrics;
    }

    if (auto* mpeg = dynamic_cast<TagLib::MPEG::File*>(file))
    {
        if (auto* id3v2 = mpeg->ID3v2Tag())
        {
            const auto frames = id3v2->frameList("USLT");
            for (TagLib::ID3v2::Frame* frame : frames)
            {
                if (auto* uslt = dynamic_cast<TagLib::ID3v2::UnsynchronizedLyricsFrame*>(frame))
                {
                    const QString text = toQString(uslt->text());
                    if (!text.isEmpty())
                        return text;
                }
            }
        }
    }

    if (auto* mp4 = dynamic_cast<TagLib::MP4::File*>(file))
    {
        if (mp4->tag() && mp4->tag()->contains("\xA9lyr"))
        {
            const QString text = toQString(mp4->tag()->item("\xA9lyr").toStringList().toString());
            if (!text.isEmpty())
            {
                return text;
            }
        }
    }

    return {};
}

auto folderCover(
    const QString& folderPath
) -> QByteArray
{
    const QDir folder(folderPath);
    const QStringList candidates = folder.entryList(folderCoverNames, QDir::Files);

    if (candidates.isEmpty())
    {
        return {};
    }

    QFile file(folder.filePath(candidates.first()));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

auto readTrack(
    const QString& path, ScannedFile& out
) -> bool
{
    const TagPath tagPath(path);
    TagLib::FileRef fileRef(tagPath.get());

    if (fileRef.isNull())
    {
        return false;
    }

    MusicTrack& track = out.track;
    track.filePath = path;

    if (TagLib::Tag* tag = fileRef.tag())
    {
        track.title = toQString(tag->title());
        track.artist = toQString(tag->artist());
        track.album = toQString(tag->album());
        track.genre = toQString(tag->genre());
        track.year = static_cast<int>(tag->year());
        track.trackNumber = static_cast<int>(tag->track());
    }

    const TagLib::PropertyMap properties = fileRef.file()->properties();
    const auto firstValue = [&properties](const char* key) -> QString {
        if (!properties.contains(key))
        {
            return QString();
        }
        const TagLib::StringList values = properties[key];
        return values.isEmpty() ? QString() : toQString(values.front());
    };

    track.albumArtist = firstValue("ALBUMARTIST");
    out.lyrics = MusicUtils::extractLyrics(fileRef.file(), properties);

    if (TagLib::AudioProperties* audio = fileRef.audioProperties())
    {
        track.durationMs = audio->lengthInMilliseconds();
    }

    if (track.title.isEmpty())
    {
        track.title = QFileInfo(path).completeBaseName();
    }

    out.cover = embeddedCover(fileRef.file());
    return true;
}

auto run(
    QSqlQuery& query, QString* errorMessage
) -> bool
{
    if (query.exec())
    {
        return true;
    }
    if (errorMessage)
    {
        *errorMessage = query.lastError().text();
    }
    return false;
}

void setError(
    QString* errorMessage, const QString& text
)
{
    if (errorMessage)
    {
        *errorMessage = text;
    }
}

auto nullIfEmpty(
    const QString& value
) -> QVariant
{
    return value.isEmpty() ? QVariant() : QVariant(value);
}

auto nullIfZero(
    int value
) -> QVariant
{
    return value > 0 ? QVariant(value) : QVariant();
}

} // namespace MusicUtils
