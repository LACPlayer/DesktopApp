cmake_minimum_required(VERSION 3.16)

project(LACPlayer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(QT_QML_GENERATE_QMLLS_INI ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Qml Widgets Sql Network QuickDialogs2 Concurrent HttpServer)
find_package(PkgConfig REQUIRED)

pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0)
pkg_check_modules(TAGLIB REQUIRED IMPORTED_TARGET taglib)
pkg_check_modules(MPV REQUIRED IMPORTED_TARGET mpv)

qt_standard_project_setup(REQUIRES 6.8)

set_source_files_properties(qml/components/Globals.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

qt_add_executable(
    LACPlayer
    src/main.cpp

    # 3rd parties

    ../3rdparty/qrcodegen/qrcodegen.hpp
    ../3rdparty/qrcodegen/qrcodegen.cpp

    # API server submodule

    ../InternalAPI/includes/WebServer.hpp
    ../InternalAPI/src/routes/DeviceManagement.cpp
    ../InternalAPI/src/WebServer.cpp

    # current software

    includes/core/Enums.hpp
    includes/core/DatabaseManager.hpp
    includes/core/AuthManager.hpp
    includes/core/MovieManager.hpp
    includes/core/NetworkSourceManager.hpp
    includes/core/ZeroConfManager.hpp
    includes/core/PodcastManager.hpp
    includes/core/PodcastFeedParser.hpp
    includes/core/SerieManager.hpp
    includes/core/musicManager/MusicManager.hpp
    includes/core/musicManager/MusicPlaylistManager.hpp
    includes/core/musicManager/MusicProfileManager.hpp
    includes/core/musicManager/MusicStruct.hpp
    includes/core/musicManager/MusicUtils.hpp
    includes/core/PlayerManager.hpp
    includes/core/QueueManager.hpp
    includes/core/StackController.hpp
    includes/core/QrController.hpp

    includes/core/InternalAPIManager.hpp
    includes/routes/ChangePageRoutes.hpp
    includes/routes/ChooseTrack.hpp
    includes/routes/MediaControl.hpp
    includes/routes/MediaQueue.hpp
    includes/routes/SoundControl.hpp

    src/core/DatabaseManager.cpp
    src/core/AuthManager.cpp
    src/core/MovieManager.cpp
    src/core/NetworkSourceManager.cpp
    src/core/ZeroConfManager.cpp
    src/core/PodcastManager.cpp
    src/core/PodcastFeedParser.cpp
    src/core/SerieManager.cpp
    src/core/musicManager/MusicManager.cpp
    src/core/musicManager/MusicPlaylistManager.cpp
    src/core/musicManager/MusicProfileManager.cpp
    src/core/musicManager/MusicUtils.cpp
    src/core/PlayerManager.cpp
    src/core/QueueManager.cpp
    src/core/StackController.cpp
    src/core/QrController.cpp

    src/core/InternalAPIManager.cpp
    src/routes/ChangePageRoutes.cpp
    src/routes/ChooseTrack.cpp
    src/routes/MediaControl.cpp
    src/routes/MediaQueue.cpp
    src/routes/SoundControl.cpp
)

qt_add_qml_module(
    LACPlayer
    URI LACPlayerModule
    VERSION 1.0
    QML_FILES
        qml/Main.qml

        qml/components/Globals.qml
        qml/components/LACTextField.qml
        qml/components/LACScrollView.qml
        qml/components/LACIconButton.qml
        qml/components/LACSlider.qml
        qml/components/LACPlaybackBar.qml
        qml/components/LACActionButton.qml
        qml/components/LACPanel.qml
        qml/components/LACTrackList.qml
        qml/components/LACCollectionList.qml
        qml/components/LACAddToPlaylistDialog.qml
        qml/components/LACPlaylistDialog.qml
        qml/components/LACQueuePanel.qml
        qml/components/LACGridView.qml

        qml/pages/auth/LoginPage.qml
        qml/pages/auth/RegisterPage.qml

        qml/pages/home/HomePage.qml
        qml/pages/home/HomeContent.qml
        qml/pages/home/PairingMode.qml
        qml/pages/home/ProfileContent.qml        

        qml/pages/music/MusicPage.qml
        qml/pages/music/MusicLibraryView.qml

        qml/pages/podcast/PodcastPage.qml
        qml/pages/podcast/PodcastLibraryView.qml
        qml/pages/podcast/SubscribeDialog.qml
)

qt_add_resources(LACPlayer "lacplayer_icons"
    PREFIX "/"
    FILES
    assets/icons/addToPlaylist.png
    assets/icons/addToQueue.png
    assets/icons/heart.png
    assets/icons/more.png
    assets/icons/nextTrack.png
    assets/icons/previousTrack.png
    assets/icons/repeat.png
    assets/icons/shuffle.png
    assets/icons/volumeOn.png
    assets/icons/volumeOff.png
    assets/icons/play.png
    assets/icons/music.png
    assets/icons/pause.png
    assets/icons/mic.png
    assets/icons/download.png
    assets/icons/darkDownload.png
    assets/icons/trash.png
    assets/icons/darkTrash.png
)

target_include_directories(LACPlayer PRIVATE
    ../InternalAPI/includes
    3rdparty/qrcodegen
    includes
    includes/core
    includes/routes
    includes/core/musicManager
)

target_link_libraries(LACPlayer PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    Qt6::QuickDialogs2
    Qt6::Concurrent
    Qt6::HttpServer    
    PkgConfig::SODIUM
    PkgConfig::GIO
    PkgConfig::TAGLIB
    PkgConfig::MPV  
)
