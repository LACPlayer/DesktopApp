cmake_minimum_required(VERSION 3.16)

project(LACPlayer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(QT_QML_GENERATE_QMLLS_INI ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Qml Widgets Sql Network QuickDialogs2 HttpServer)
find_package(PkgConfig REQUIRED)

pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0)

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
    includes/core/PairingManager.hpp
    includes/core/ZeroConfManager.hpp
    includes/core/PodcastManager.hpp
    includes/core/PodcastFeedParser.hpp
    includes/core/SerieManager.hpp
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
    src/core/PairingManager.cpp
    src/core/PodcastManager.cpp
    src/core/PodcastFeedParser.cpp
    src/core/SerieManager.cpp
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

        qml/pages/auth/LoginPage.qml
        qml/pages/auth/RegisterPage.qml

        qml/pages/home/HomePage.qml
        qml/pages/home/HomeContent.qml
        qml/pages/home/PairingMode.qml
        qml/pages/home/ProfileContent.qml
)

target_include_directories(LACPlayer PRIVATE
    includes
    includes/core
    includes/routes
    3rdparty/qrcodegen

    # SERVER API SUBMODULE

    ../InternalAPI/includes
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
    Qt6::HttpServer
    PkgConfig::SODIUM
    PkgConfig::GIO
)
