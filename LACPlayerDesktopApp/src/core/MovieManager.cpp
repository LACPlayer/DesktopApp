#include "../../includes/core/MovieManager.hpp"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

MovieManager::MovieManager(
    QSqlDatabase& database
)
    : database_(database)
{
}

auto MovieManager::isVideoFile(
    const QString& filePath
) const -> bool
{
    static const QStringList extensions = {
        "mp4", "mkv", "avi", "mov", "wmv", "webm", "m4v", "mpeg", "mpg"};

    QFileInfo info(filePath);

    return extensions.contains(info.suffix().toLower());
}

auto MovieManager::addMovieSource(
    const QString& folderPath, QString* errorMessage
) -> bool
{
    QFileInfo folderInfo(folderPath);

    if (!folderInfo.exists() || !folderInfo.isDir() || !folderInfo.isReadable())
    {

        if (errorMessage != nullptr)
        {
            *errorMessage = "The selected folder does not exist or is not accessible.";
        }
        return false;
    }

    const QString absolutePath = folderInfo.absoluteFilePath();

    QSqlQuery query(database_);

    query.prepare(R"(
        INSERT OR IGNORE INTO movie_sources (folder_path)
        VALUES (:folderPath)
    )");

    query.bindValue(":folderPath", absolutePath);

    if (!query.exec())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    return scanSource(absolutePath, errorMessage);
}

auto MovieManager::scanAllSources(
    QString* errorMessage
) -> bool
{
    QStringList sourcePaths;
    QSqlQuery query(database_);

    if (!query.exec(R"(
        SELECT folder_path
        FROM movie_sources
        ORDER BY id
    )"))
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    while (query.next())
    {
        sourcePaths.append(query.value(0).toString());
    }

    query.finish();

    if (sourcePaths.isEmpty())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "No movie sources have been registered yet.";
        }
        return false;
    }

    for (const QString& folderPath : sourcePaths)
    {

        QString scanError;

        if (!scanSource(folderPath, &scanError))
        {
            if (errorMessage != nullptr)
            {
                *errorMessage =
                    QString("Failed to scan source:\n%1\n\n%2").arg(folderPath, scanError);
            }
            return false;
        }
    }

    return true;
}

auto MovieManager::scanSource(
    const QString& folderPath, QString* errorMessage
) -> bool
{
    QFileInfo folderInfo(folderPath);

    if (!folderInfo.exists() || !folderInfo.isDir() || !folderInfo.isReadable())
    {

        if (errorMessage != nullptr)
        {
            *errorMessage = "The movie source is unavailable or not readable.";
        }

        return false;
    }

    QSqlQuery sourceQuery(database_);

    sourceQuery.prepare(R"(
        SELECT id FROM movie_sources
        WHERE folder_path = :folderPath
    )");

    sourceQuery.bindValue(":folderPath", folderInfo.absoluteFilePath());

    if (!sourceQuery.exec())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = sourceQuery.lastError().text();
        }

        return false;
    }

    if (!sourceQuery.next())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "Movie source not found in the database.";
        }

        return false;
    }

    const int sourceId = sourceQuery.value(0).toInt();

    const QString scanToken = QUuid::createUuid().toString(QUuid::WithoutBraces);

    if (!database_.transaction())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = database_.lastError().text();
        }
        return false;
    }

    QDirIterator iterator(
        folderInfo.absoluteFilePath(), QDir::Files | QDir::Readable, QDirIterator::Subdirectories
    );

    while (iterator.hasNext())
    {

        const QString filePath = iterator.next();

        if (!isVideoFile(filePath))
        {
            continue;
        }

        if (!saveMovie(sourceId, filePath, scanToken, errorMessage))
        {
            database_.rollback();
            return false;
        }
    }

    QSqlQuery unavailableQuery(database_);

    unavailableQuery.prepare(R"(
        UPDATE movies
        SET is_available = 0
        WHERE source_id = :sourceId
        AND (
            last_scanned IS NULL
            OR last_scanned <> :scanToken
        )
    )");

    unavailableQuery.bindValue(":sourceId", sourceId);
    unavailableQuery.bindValue(":scanToken", scanToken);

    if (!unavailableQuery.exec())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = unavailableQuery.lastError().text();
        }

        database_.rollback();
        return false;
    }

    if (!database_.commit())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = database_.lastError().text();
        }

        database_.rollback();
        return false;
    }

    return true;
}

auto MovieManager::saveMovie(
    int sourceId, const QString& filePath, const QString& scanToken, QString* errorMessage
) -> bool
{
    QFileInfo info(filePath);

    if (!info.exists() || !info.isFile())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "A movie file became unavailable during scanning.";
        }

        return false;
    }

    QSqlQuery query(database_);

    query.prepare(R"(
        INSERT INTO movies (
            source_id,
            file_path,
            file_name,
            file_extension,
            file_size,
            last_modified,
            title,
            is_available,
            last_scanned
        )
        VALUES (
            :sourceId,
            :filePath,
            :fileName,
            :extension,
            :fileSize,
            :lastModified,
            :title,
            1,
            :scanToken
        )

        ON CONFLICT(file_path) DO UPDATE SET

            file_name = excluded.file_name,
            file_extension = excluded.file_extension,
            file_size = excluded.file_size,
            last_modified = excluded.last_modified,
            is_available = 1,
            last_scanned = excluded.last_scanned

        WHERE
            movies.file_name <> excluded.file_name
            OR movies.file_extension <> excluded.file_extension
            OR movies.file_size <> excluded.file_size
            OR movies.last_modified IS NOT excluded.last_modified
            OR movies.is_available <> 1
            OR movies.last_scanned IS NOT excluded.last_scanned
    )");

    query.bindValue(":sourceId", sourceId);
    query.bindValue(":filePath", info.absoluteFilePath());
    query.bindValue(":fileName", info.fileName());
    query.bindValue(":extension", info.suffix().toLower());
    query.bindValue(":fileSize", info.size());

    query.bindValue(":lastModified", info.lastModified().toString(Qt::ISODateWithMs));

    query.bindValue(":title", info.completeBaseName());
    query.bindValue(":scanToken", scanToken);

    if (!query.exec())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = query.lastError().text();
        }
        return false;
    }
    return true;
}

auto MovieManager::getAllMovies(
    QString* errorMessage
) -> QList<Movie>
{
    QList<Movie> movies;
    QSqlQuery query(database_);

    if (!query.exec(R"(
        SELECT
            id,
            file_path,
            file_name,
            file_extension,
            file_size,
            title,
            year,
            is_favorite,
            is_watched,
            is_available
        FROM movies
        ORDER BY title COLLATE NOCASE
    )"))
    {

        if (errorMessage != nullptr)
        {
            *errorMessage = query.lastError().text();
        }
        return movies;
    }

    while (query.next())
    {

        Movie movie;

        movie.id = query.value("id").toInt();
        movie.filePath = query.value("file_path").toString();
        movie.fileName = query.value("file_name").toString();
        movie.fileExtension = query.value("file_extension").toString();
        movie.fileSize = query.value("file_size").toLongLong();
        movie.title = query.value("title").toString();
        movie.year = query.value("year").toInt();
        movie.isFavorite = query.value("is_favorite").toBool();
        movie.isWatched = query.value("is_watched").toBool();
        movie.isAvailable = query.value("is_available").toBool();

        movies.append(movie);
    }
    return movies;
}
