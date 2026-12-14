cmake_minimum_required(VERSION 3.16)

project(LACPlayer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(QT_QML_GENERATE_QMLLS_INI ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Qml Widgets Sql Network QuickDialogs2)
find_package(PkgConfig REQUIRED)

pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0)
pkg_check_modules(TAGLIB REQUIRED IMPORTED_TARGET taglib)

qt_standard_project_setup(REQUIRES 6.8)

set_source_files_properties(qml/components/Enum.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

qt_add_executable(
    LACPlayer
    src/main.cpp
    #includes/ui/MainWindow.hpp
    #src/ui/MainWindow.cpp

    includes/core/DatabaseManager.hpp
    includes/core/AuthManager.hpp
    includes/core/MovieManager.hpp
    includes/core/NetworkSourceManager.hpp
    includes/core/PairingManager.hpp
    includes/core/ZeroConfManager.hpp
    includes/core/PodcastManager.hpp
    includes/core/PodcastFeedParser.hpp
    includes/core/SerieManager.hpp
    includes/core/MusicManager.hpp

    #includes/ui/common/SideBar.hpp
    #includes/ui/auth/LoginPage.hpp
    #includes/ui/auth/RegisterPage.hpp
    #includes/ui/home/HomePage.hpp
    #includes/ui/home/PairingPage.hpp
    #includes/ui/movies/MoviesPage.hpp
    #includes/ui/movies/SmbConnectionDialog.hpp
    #includes/ui/series/SeriesPage.hpp
    #includes/ui/music/MusicPage.hpp
    #includes/ui/podcasts/PodcastsPage.hpp
    #includes/ui/podcasts/SubscribePodcastDialog.hpp
    #includes/ui/settings/SettingsPage.hpp

    src/core/DatabaseManager.cpp
    src/core/AuthManager.cpp
    src/core/MovieManager.cpp
    src/core/NetworkSourceManager.cpp
    src/core/ZeroConfManager.cpp
    src/core/PairingManager.cpp
    src/core/PodcastManager.cpp
    src/core/PodcastFeedParser.cpp
    src/core/SerieManager.cpp
    src/core/MusicManager.cpp

    #src/ui/common/SideBar.cpp
    #src/ui/auth/LoginPage.cpp
    #src/ui/auth/RegisterPage.cpp
    #src/ui/home/HomePage.cpp
    #src/ui/home/PairingPage.cpp
    #src/ui/movies/MoviesPage.cpp
    #src/ui/movies/SmbConnectionDialog.cpp
    #src/ui/series/SeriesPage.cpp
    #src/ui/music/MusicPage.cpp
    #src/ui/podcasts/PodcastsPage.cpp
    #src/ui/podcasts/SubscribePodcastDialog.cpp
    #src/ui/settings/SettingsPage.cpp
)

qt_add_qml_module(
    LACPlayer
    URI LACPlayerModule
    VERSION 1.0
    QML_FILES
        qml/Main.qml

        qml/components/Enum.qml
        qml/components/LACTextField.qml
        qml/components/LACScrollView.qml

        qml/pages/auth/LoginPage.qml
        qml/pages/auth/RegisterPage.qml

        qml/pages/home/HomePage.qml
        qml/pages/home/HomeContent.qml
)

qt_add_resources(LACPlayer "lacplayer_qml"
    PREFIX "/"
    FILES
        qml/pages/music/MusicPage.qml
        qml/pages/music/LACPlaybackBar.qml
        
        qml/components/LACIconButton.qml
        qml/components/LACSlider.qml
)

target_include_directories(LACPlayer PRIVATE
    includes
    includes/core
)

target_link_libraries(LACPlayer PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    Qt6::Quick
    Qt6::Qml
    Qt6::QuickWidgets
    Qt6::Concurrent
    PkgConfig::SODIUM
    PkgConfig::GIO
    PkgConfig::TAGLIB
    Qt6::QuickDialogs2
    PkgConfig::SODIUM
    PkgConfig::GIO
)
