#include "DatabaseManager.hpp"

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
    return true;
}

QSqlDatabase& DatabaseManager::database()
{
    return database_;
}
