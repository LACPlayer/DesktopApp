cmake_minimum_required(VERSION 3.16)

project(LACPlayer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Network)
find_package(PkgConfig REQUIRED)

pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0)

qt_standard_project_setup()

qt_add_executable(
    LACPlayer
    src/main.cpp

    src/ui/MainWindow.hpp
    src/ui/MainWindow.cpp

    src/ui/common/SideBar.hpp
    src/ui/common/SideBar.cpp

    src/core/DatabaseManager.hpp
    src/core/DatabaseManager.cpp
    src/core/AuthManager.hpp
    src/core/AuthManager.cpp

    src/ui/auth/LoginPage.hpp
    src/ui/auth/LoginPage.cpp
    src/ui/auth/RegisterPage.hpp
    src/ui/auth/RegisterPage.cpp
    src/ui/home/HomePage.hpp
    src/ui/home/HomePage.cpp
    
    src/core/MovieManager.hpp
    src/core/MovieManager.cpp
    src/ui/movies/MoviesPage.hpp
    src/ui/movies/MoviesPage.cpp
    src/core/NetworkSourceManager.hpp
    src/core/NetworkSourceManager.cpp
    src/ui/movies/SmbConnectionDialog.hpp
    src/ui/movies/SmbConnectionDialog.cpp

    src/core/PairingManager.hpp
    src/core/PairingManager.cpp
    src/ui/home/PairingPage.hpp
    src/ui/home/PairingPage.cpp

    src/core/ZeroConfManager.hpp
    src/core/ZeroConfManager.cpp

    src/ui/series/SeriesPage.hpp
    src/ui/series/SeriesPage.cpp
    src/ui/movies/MoviesPage.hpp
    src/ui/movies/MoviesPage.cpp
    src/ui/music/MusicPage.hpp
    src/ui/music/MusicPage.cpp
    src/ui/podcasts/PodcastsPage.hpp
    src/ui/podcasts/PodcastsPage.cpp
)

target_include_directories(LACPlayer PRIVATE
    src/ui
)

target_link_libraries(LACPlayer PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    PkgConfig::SODIUM
    PkgConfig::GIO
)