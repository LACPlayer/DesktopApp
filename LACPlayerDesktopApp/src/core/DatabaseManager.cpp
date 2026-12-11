#include "../../includes/core/DatabaseManager.hpp"

#include <QDir>
#include <QStandardPaths>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

DatabaseManager::DatabaseManager()
{
    database_ = QSqlDatabase::addDatabase("QSQLITE");

    QString dataPath = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation
        );

    QDir().mkpath(dataPath);

    QString databasePath = dataPath + "/lacplayer.db";

    database_.setDatabaseName(databasePath);
}

bool DatabaseManager::initialize(QString *errorMessage)
{
    if (!database_.open()) {
        if (errorMessage) {
            *errorMessage = database_.lastError().text();
        }
        return false;
    }

    QSqlQuery query(database_);

    if (!query.exec("PRAGMA foreign_keys = ON")) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createUsersTable = R"(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            first_name TEXT NOT NULL DEFAULT '',
            last_name TEXT NOT NULL DEFAULT '',
            email TEXT NOT NULL DEFAULT '',
            username TEXT NOT NULL UNIQUE,
            password TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        )
    )";

    if (!query.exec(createUsersTable)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createMovieSourcesTable = R"(
        CREATE TABLE IF NOT EXISTS movie_sources (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            folder_path TEXT NOT NULL UNIQUE,
            date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        )
    )";

    if (!query.exec(createMovieSourcesTable)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createMoviesTable = R"(
        CREATE TABLE IF NOT EXISTS movies (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            source_id INTEGER NOT NULL,
            file_path TEXT NOT NULL UNIQUE,
            file_name TEXT NOT NULL,
            file_extension TEXT NOT NULL,
            file_size INTEGER NOT NULL DEFAULT 0,
            last_modified TEXT,
            title TEXT NOT NULL DEFAULT '',
            year INTEGER,
            is_favorite INTEGER NOT NULL DEFAULT 0,
            is_watched INTEGER NOT NULL DEFAULT 0,
            date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,

            FOREIGN KEY (source_id)
                REFERENCES movie_sources(id)
                ON DELETE CASCADE
        )
    )";

    if (!query.exec(createMoviesTable)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createSeriesSourcesTable = R"(
    CREATE TABLE IF NOT EXISTS series_sources (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        folder_path TEXT NOT NULL UNIQUE,
        date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
    )
)";

if (!query.exec(createSeriesSourcesTable)) {
    if (errorMessage) {
        *errorMessage = query.lastError().text();
    }
    return false;
}

    QString createSeriesTable = R"(
        CREATE TABLE IF NOT EXISTS series (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            source_id INTEGER NOT NULL,
            folder_path TEXT NOT NULL UNIQUE,
            title TEXT NOT NULL,
            year INTEGER,
            date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,

            FOREIGN KEY (source_id)
                REFERENCES series_sources(id)
                ON DELETE CASCADE
        )
    )";

    if (!query.exec(createSeriesTable)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createEpisodesTable = R"(
        CREATE TABLE IF NOT EXISTS episodes (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            series_id INTEGER NOT NULL,
            file_path TEXT NOT NULL UNIQUE,
            file_name TEXT NOT NULL,
            file_extension TEXT NOT NULL,
            file_size INTEGER NOT NULL DEFAULT 0,
            last_modified TEXT,
            title TEXT NOT NULL DEFAULT '',
            season_number INTEGER NOT NULL DEFAULT 1,
            episode_number INTEGER,
            is_watched INTEGER NOT NULL DEFAULT 0,
            date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,

            FOREIGN KEY (series_id)
                REFERENCES series(id)
                ON DELETE CASCADE
        )
    )";

    if (!query.exec(createEpisodesTable)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createMusicSourcesTable = R"(
        CREATE TABLE IF NOT EXISTS music_sources (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            folder_path TEXT NOT NULL UNIQUE,
            date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        )
    )";

    if (!query.exec(createMusicSourcesTable)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createMusicTracksTable = R"(
        CREATE TABLE IF NOT EXISTS music_tracks (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            source_id INTEGER NOT NULL,
            file_path TEXT NOT NULL UNIQUE,
            file_name TEXT NOT NULL,
            file_extension TEXT NOT NULL,
            file_size INTEGER NOT NULL DEFAULT 0,
            last_modified TEXT,
            title TEXT NOT NULL DEFAULT '',
            artist TEXT NOT NULL DEFAULT '',
            album TEXT NOT NULL DEFAULT '',
            album_artist TEXT NOT NULL DEFAULT '',
            cover_image BLOB,
            genre TEXT NOT NULL DEFAULT '',
            year INTEGER,
            track_number INTEGER,
            duration_ms INTEGER NOT NULL DEFAULT 0,
            is_favorite INTEGER NOT NULL DEFAULT 0,
            is_played INTEGER NOT NULL DEFAULT 0,
            is_available INTEGER NOT NULL DEFAULT 1,
            last_scanned TEXT,
            date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,

            FOREIGN KEY (source_id)
                REFERENCES music_sources(id)
                ON DELETE CASCADE
        )
    )";

    if (!query.exec(createMusicTracksTable)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createMusicTracksIndex = R"(
        CREATE INDEX IF NOT EXISTS idx_music_tracks_source_id
        ON music_tracks(source_id)
    )";

    if (!query.exec(createMusicTracksIndex)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createPodcastsTable = R"(
        CREATE TABLE IF NOT EXISTS podcasts (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            feed_url TEXT NOT NULL UNIQUE,
            title TEXT NOT NULL,
            description TEXT,
            author TEXT,
            image_url TEXT,
            date_subscribed TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            last_checked TEXT
        )
    )";

    if (!query.exec(createPodcastsTable)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QString createPodcastEpisodesTable = R"(
        CREATE TABLE IF NOT EXISTS podcast_episodes (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            podcast_id INTEGER NOT NULL,
            guid TEXT NOT NULL,
            title TEXT NOT NULL,
            description TEXT,
            audio_url TEXT,
            image_url TEXT,
            publication_date TEXT,
            duration TEXT,
            is_downloaded INTEGER NOT NULL DEFAULT 0,
            local_file_path TEXT,
            is_played INTEGER NOT NULL DEFAULT 0,
            date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,

            FOREIGN KEY (podcast_id)
                REFERENCES podcasts(id)
                ON DELETE CASCADE,

            UNIQUE (podcast_id, guid)
        )
    )";

    if (!query.exec(createPodcastEpisodesTable)) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }
    
    bool hasAvailabilityColumn = false;
    bool hasLastScannedColumn = false;

    QSqlQuery columnsQuery(database_);

    if (!columnsQuery.exec("PRAGMA table_info(movies)")) {
        if (errorMessage) {
            *errorMessage = columnsQuery.lastError().text();
        }
        return false;
    }

    while (columnsQuery.next()) {
        const QString columnName = columnsQuery.value("name").toString();

        if (columnName == "is_available") {
            hasAvailabilityColumn = true;
        }
        if (columnName == "last_scanned") {
            hasLastScannedColumn = true;
        }
    }

    if (!hasAvailabilityColumn) {
        QSqlQuery migrationQuery(database_);

        if (!migrationQuery.exec(R"(
            ALTER TABLE movies
            ADD COLUMN is_available INTEGER NOT NULL DEFAULT 1
        )")) {
            if (errorMessage) {
                *errorMessage = migrationQuery.lastError().text();
            }
            return false;
        }
    }

    if (!hasLastScannedColumn) {
        QSqlQuery migrationQuery(database_);
        if (!migrationQuery.exec(R"(
            ALTER TABLE movies
            ADD COLUMN last_scanned TEXT
        )")) {
            if (errorMessage) {
                *errorMessage = migrationQuery.lastError().text();
            }
            return false;
        }
    }

    return true;
}

QSqlDatabase& DatabaseManager::database()
{
    return database_;
}
