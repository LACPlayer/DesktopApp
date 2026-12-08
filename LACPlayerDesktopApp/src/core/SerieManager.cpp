#include "../../includes/core/SerieManager.hpp"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QSet>

SerieManager::SerieManager(QSqlDatabase &database)
    : database_(database)
{
}

bool SerieManager::addSeriesSource(
    const QString &folderPath,
    QString *errorMessage
)
{
    const QDir directory(folderPath);

    if (!directory.exists()) {
        if (errorMessage) {
            *errorMessage = "The selected folder does not exist.";
        }
        return false;
    }

    QSqlQuery query(database_);

    query.prepare(R"(
        INSERT INTO series_sources (folder_path)
        VALUES (:folder_path)
        ON CONFLICT(folder_path) DO NOTHING
    )");

    query.bindValue(":folder_path", directory.absolutePath());

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    return scanSource(directory.absolutePath(), errorMessage);
}

bool SerieManager::scanAllSources(QString *errorMessage)
{
    QSqlQuery query(database_);

    if (!query.exec("SELECT folder_path FROM series_sources")) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QStringList sourcePaths;

    while (query.next()) {
        sourcePaths.append(query.value(0).toString());
    }

    for (const QString &sourcePath : sourcePaths) {
        if (!scanSource(sourcePath, errorMessage)) {
            return false;
        }
    }

    return true;
}

bool SerieManager::scanSource(
    const QString &folderPath,
    QString *errorMessage
)
{
    const QDir sourceDirectory(folderPath);

    if (!sourceDirectory.exists()) {
        if (errorMessage) {
            *errorMessage = "The series source folder is not available: " + folderPath;
        }
        return false;
    }

    QSqlQuery sourceQuery(database_);

    sourceQuery.prepare(R"(
        SELECT id
        FROM series_sources
        WHERE folder_path = :folder_path
    )");

    sourceQuery.bindValue(":folder_path", sourceDirectory.absolutePath());

    if (!sourceQuery.exec() || !sourceQuery.next()) {
        if (errorMessage) {
            *errorMessage = sourceQuery.lastError().text();
        }
        return false;
    }

    const int sourceId = sourceQuery.value(0).toInt();

    const QStringList videoExtensions = {
        "mkv",
        "mp4",
        "avi",
        "mov",
        "wmv",
        "flv",
        "webm",
        "m4v",
        "mpg",
        "mpeg",
        "ts"
    };

    const QRegularExpression episodePattern(
        R"([Ss](\d{1,2})[Ee](\d{1,3}))"
    );

    QDirIterator iterator(
        sourceDirectory.absolutePath(),
        QDir::Files,
        QDirIterator::Subdirectories
    );

    while (iterator.hasNext()) {
        const QString filePath = iterator.next();
        const QFileInfo fileInfo(filePath);

        if (!videoExtensions.contains(fileInfo.suffix().toLower())) {
            continue;
        }

        const QRegularExpressionMatch match =
            episodePattern.match(fileInfo.completeBaseName());

        if (!match.hasMatch()) {
            continue;
        }

        const int seasonNumber = match.captured(1).toInt();
        const int episodeNumber = match.captured(2).toInt();

        const QString relativePath = sourceDirectory.relativeFilePath(filePath);
        const QStringList pathParts = relativePath.split(
            QDir::separator(),
            Qt::SkipEmptyParts
        );

        QString seriesTitle;
        QString seriesFolderPath;

        if (pathParts.size() > 1) {
            seriesTitle = pathParts.first();
            seriesFolderPath = sourceDirectory.filePath(seriesTitle);
        } else {
            seriesTitle = sourceDirectory.dirName();
            seriesFolderPath = sourceDirectory.absolutePath();
        }

        QSqlQuery seriesQuery(database_);

        seriesQuery.prepare(R"(
            INSERT INTO series (source_id, folder_path, title)
            VALUES (:source_id, :folder_path, :title)
            ON CONFLICT(folder_path)
            DO UPDATE SET
                source_id = excluded.source_id,
                title = excluded.title
        )");

        seriesQuery.bindValue(":source_id", sourceId);
        seriesQuery.bindValue(":folder_path", seriesFolderPath);
        seriesQuery.bindValue(":title", seriesTitle);

        if (!seriesQuery.exec()) {
            if (errorMessage) {
                *errorMessage = seriesQuery.lastError().text();
            }
            return false;
        }

        QSqlQuery idQuery(database_);

        idQuery.prepare(R"(
            SELECT id
            FROM series
            WHERE folder_path = :folder_path
        )");

        idQuery.bindValue(":folder_path", seriesFolderPath);

        if (!idQuery.exec() || !idQuery.next()) {
            if (errorMessage) {
                *errorMessage = idQuery.lastError().text();
            }
            return false;
        }

        const int seriesId = idQuery.value(0).toInt();

        if (!scanEpisode(
                seriesId,
                filePath,
                seasonNumber,
                episodeNumber,
                errorMessage
            )) {
            return false;
        }
    }

    return true;
}

bool SerieManager::scanEpisode(
    int seriesId,
    const QString &filePath,
    int seasonNumber,
    int episodeNumber,
    QString *errorMessage
)
{
    const QFileInfo fileInfo(filePath);

    QString episodeTitle = fileInfo.completeBaseName();

    const QRegularExpression episodePattern(
        R"([._\s-]*[Ss]\d{1,2}[Ee]\d{1,3}.*$)"
    );

    episodeTitle.remove(episodePattern);
    episodeTitle.replace('.', ' ');
    episodeTitle.replace('_', ' ');
    episodeTitle.replace('-', ' ');
    episodeTitle = episodeTitle.trimmed();

    if (episodeTitle.isEmpty()) {
        episodeTitle = fileInfo.completeBaseName();
    }

    QSqlQuery query(database_);

    query.prepare(R"(
        INSERT INTO episodes (
            series_id,
            file_path,
            file_name,
            file_extension,
            file_size,
            last_modified,
            title,
            season_number,
            episode_number
        )
        VALUES (
            :series_id,
            :file_path,
            :file_name,
            :file_extension,
            :file_size,
            :last_modified,
            :title,
            :season_number,
            :episode_number
        )
        ON CONFLICT(file_path)
        DO UPDATE SET
            series_id = excluded.series_id,
            file_name = excluded.file_name,
            file_extension = excluded.file_extension,
            file_size = excluded.file_size,
            last_modified = excluded.last_modified,
            title = excluded.title,
            season_number = excluded.season_number,
            episode_number = excluded.episode_number
    )");

    query.bindValue(":series_id", seriesId);
    query.bindValue(":file_path", fileInfo.absoluteFilePath());
    query.bindValue(":file_name", fileInfo.fileName());
    query.bindValue(":file_extension", fileInfo.suffix().toLower());
    query.bindValue(":file_size", fileInfo.size());
    query.bindValue(
        ":last_modified",
        fileInfo.lastModified().toString(Qt::ISODate)
    );
    query.bindValue(":title", episodeTitle);
    query.bindValue(":season_number", seasonNumber);
    query.bindValue(":episode_number", episodeNumber);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    return true;
}

QList<Series> SerieManager::getAllSeries(QString *errorMessage)
{
    QList<Series> seriesList;

    QSqlQuery query(database_);

    query.prepare(R"(
        SELECT
            s.id,
            s.title,
            COUNT(DISTINCT e.season_number) AS season_count,
            COUNT(e.id) AS episode_count
        FROM series s
        LEFT JOIN episodes e ON e.series_id = s.id
        GROUP BY s.id, s.title
        ORDER BY s.title COLLATE NOCASE
    )");

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return seriesList;
    }

    while (query.next()) {
        Series series;

        series.id = query.value("id").toInt();
        series.title = query.value("title").toString();
        series.seasonCount = query.value("season_count").toInt();
        series.episodeCount = query.value("episode_count").toInt();

        seriesList.append(series);
    }

    return seriesList;
}
