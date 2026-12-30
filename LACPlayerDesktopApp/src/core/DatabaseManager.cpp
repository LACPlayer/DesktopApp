#include "../../includes/core/DatabaseManager.hpp"

#include <QDebug>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

namespace
{

auto execSql(
    const QSqlDatabase& database, const QString& sql, QString* errorMessage
) -> bool
{
    QSqlQuery query(database);

    if (query.exec(sql))
    {
        return true;
    }

    if (errorMessage != nullptr)
    {
        *errorMessage = query.lastError().text();
    }
    return false;
}

auto ensureColumn(
    const QSqlDatabase& database,
    const QString& table,
    const QString& column,
    const QString& definition,
    QString* errorMessage,
    bool* created = nullptr
) -> bool
{
    QSqlQuery query(database);

    if (!query.exec(QString("PRAGMA table_info(%1)").arg(table)))
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    while (query.next())
    {
        if (query.value("name").toString() == column)
        {
            return true;
        }
    }

    if (created != nullptr)
    {
        *created = true;
    }

    return execSql(
        database,
        QString("ALTER TABLE %1 ADD COLUMN %2 %3").arg(table, column, definition),
        errorMessage
    );
}

const QStringList lacPlayerTables = {
    R"(CREATE TABLE IF NOT EXISTS users (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        first_name TEXT NOT NULL DEFAULT '',
        last_name TEXT NOT NULL DEFAULT '',
        email TEXT NOT NULL DEFAULT '',
        username TEXT NOT NULL UNIQUE,
        password TEXT NOT NULL,
        created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP))",

    R"(CREATE TABLE IF NOT EXISTS movie_sources (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        folder_path TEXT NOT NULL UNIQUE,
        date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP))",

    R"(CREATE TABLE IF NOT EXISTS movies (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        source_id INTEGER NOT NULL REFERENCES movie_sources(id) ON DELETE CASCADE,
        file_path TEXT NOT NULL UNIQUE,
        file_name TEXT NOT NULL,
        file_extension TEXT NOT NULL,
        file_size INTEGER NOT NULL DEFAULT 0,
        last_modified TEXT,
        title TEXT NOT NULL DEFAULT '',
        year INTEGER,
        is_favorite INTEGER NOT NULL DEFAULT 0,
        is_watched INTEGER NOT NULL DEFAULT 0,
        is_available INTEGER NOT NULL DEFAULT 1,
        last_scanned TEXT,
        date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP))",

    R"(CREATE TABLE IF NOT EXISTS series_sources (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        folder_path TEXT NOT NULL UNIQUE,
        date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP))",

    R"(CREATE TABLE IF NOT EXISTS series (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        source_id INTEGER NOT NULL REFERENCES series_sources(id) ON DELETE CASCADE,
        folder_path TEXT NOT NULL UNIQUE,
        title TEXT NOT NULL,
        year INTEGER,
        date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP))",

    R"(CREATE TABLE IF NOT EXISTS episodes (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        series_id INTEGER NOT NULL REFERENCES series(id) ON DELETE CASCADE,
        file_path TEXT NOT NULL UNIQUE,
        file_name TEXT NOT NULL,
        file_extension TEXT NOT NULL,
        file_size INTEGER NOT NULL DEFAULT 0,
        last_modified TEXT,
        title TEXT NOT NULL DEFAULT '',
        season_number INTEGER NOT NULL DEFAULT 1,
        episode_number INTEGER,
        is_watched INTEGER NOT NULL DEFAULT 0,
        date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP))",

    R"(CREATE TABLE IF NOT EXISTS music_sources (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        folder_path TEXT NOT NULL UNIQUE,
        date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP))",

    R"(CREATE TABLE IF NOT EXISTS music_tracks (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        source_id INTEGER NOT NULL REFERENCES music_sources(id) ON DELETE CASCADE,
        file_path TEXT NOT NULL UNIQUE,
        file_name TEXT NOT NULL,
        file_extension TEXT NOT NULL,
        file_size INTEGER NOT NULL DEFAULT 0,
        last_modified TEXT,
        title TEXT NOT NULL DEFAULT '',
        artist TEXT NOT NULL DEFAULT '',
        album TEXT NOT NULL DEFAULT '',
        album_artist TEXT NOT NULL DEFAULT '',
        cover_path TEXT,
        lyrics TEXT,
        genre TEXT NOT NULL DEFAULT '',
        year INTEGER,
        track_number INTEGER,
        duration_ms INTEGER NOT NULL DEFAULT 0,
        is_favorite INTEGER NOT NULL DEFAULT 0,
        is_played INTEGER NOT NULL DEFAULT 0,
        is_available INTEGER NOT NULL DEFAULT 1,
        last_scanned TEXT,
        date_added TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP))",

    "CREATE INDEX IF NOT EXISTS idx_music_tracks_source_id ON music_tracks(source_id)",

    R"(CREATE TABLE IF NOT EXISTS music_favorites (
        user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
        track_id INTEGER NOT NULL REFERENCES music_tracks(id) ON DELETE CASCADE,
        PRIMARY KEY (user_id, track_id)))",

    R"(CREATE TABLE IF NOT EXISTS music_history (
        user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
        track_id INTEGER NOT NULL REFERENCES music_tracks(id) ON DELETE CASCADE,
        play_count INTEGER NOT NULL DEFAULT 0,
        last_played TEXT,
        PRIMARY KEY (user_id, track_id)))",

    R"(CREATE TABLE IF NOT EXISTS music_resume (
        user_id INTEGER PRIMARY KEY REFERENCES users(id) ON DELETE CASCADE,
        track_id INTEGER NOT NULL REFERENCES music_tracks(id) ON DELETE CASCADE,
        position_ms INTEGER NOT NULL DEFAULT 0,
        updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP))",

    R"(CREATE TABLE IF NOT EXISTS music_playlists (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
        name TEXT NOT NULL,
        created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
        UNIQUE (user_id, name)))",

    R"(CREATE TABLE IF NOT EXISTS music_playlist_tracks (
        playlist_id INTEGER NOT NULL REFERENCES music_playlists(id) ON DELETE CASCADE,
        track_id INTEGER NOT NULL REFERENCES music_tracks(id) ON DELETE CASCADE,
        position INTEGER NOT NULL,
        PRIMARY KEY (playlist_id, track_id)))",

    R"(CREATE TABLE IF NOT EXISTS podcasts (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        feed_url TEXT NOT NULL UNIQUE,
        title TEXT NOT NULL,
        description TEXT,
        author TEXT,
        image_url TEXT,
        date_subscribed TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
        last_checked TEXT))",

    R"(CREATE TABLE IF NOT EXISTS podcast_episodes (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        podcast_id INTEGER NOT NULL REFERENCES podcasts(id) ON DELETE CASCADE,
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
        UNIQUE (podcast_id, guid)))",

    R"(CREATE TABLE IF NOT EXISTS playback_preferences (
        user_id INTEGER PRIMARY KEY REFERENCES users(id) ON DELETE CASCADE,
        volume REAL NOT NULL DEFAULT 0.7 CHECK(volume >= 0 AND volume <= 1),
        last_media_key TEXT))",

    R"(CREATE TABLE IF NOT EXISTS playback_progress (
        user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
        media_key TEXT NOT NULL,
        source TEXT NOT NULL,
        metadata_json TEXT NOT NULL,
        media_type TEXT NOT NULL,
        video_mode INTEGER NOT NULL,
        position_ms INTEGER NOT NULL DEFAULT 0 CHECK(position_ms >= 0),
        duration_ms INTEGER NOT NULL DEFAULT 0 CHECK(duration_ms >= 0),
        completed INTEGER NOT NULL DEFAULT 0 CHECK(completed IN (0, 1)),
        updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
        PRIMARY KEY (user_id, media_key)))",
};

} // namespace

DatabaseManager::DatabaseManager()
{
    database_ = QSqlDatabase::addDatabase("QSQLITE");

    const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataPath);

    database_.setDatabaseName(dataPath + "/lacplayer.db");
}

auto DatabaseManager::initialize(
    QString* errorMessage
) -> bool
{
    if (!database_.open())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = database_.lastError().text();
        }
        return false;
    }

    for (const char* pragma :
         {"PRAGMA foreign_keys = ON", "PRAGMA journal_mode = WAL", "PRAGMA busy_timeout = 5000"})
    {
        if (!execSql(database_, pragma, errorMessage))
        {
            return false;
        }
    }

    for (const QString& statement : lacPlayerTables)
    {
        if (!execSql(database_, statement, errorMessage))
        {
            return false;
        }
    }

    const bool migrated =
        ensureColumn(
            database_, "movies", "is_available", "INTEGER NOT NULL DEFAULT 1", errorMessage
        ) &&
        ensureColumn(database_, "movies", "last_scanned", "TEXT", errorMessage) &&
        ensureColumn(database_, "music_tracks", "lyrics", "TEXT", errorMessage) &&
        ensureColumn(database_, "music_tracks", "cover_path", "TEXT", errorMessage) &&
        ensureColumn(database_, "playback_preferences", "last_media_key", "TEXT", errorMessage);

    return migrated;
}

auto DatabaseManager::database() -> QSqlDatabase&
{
    return database_;
}
