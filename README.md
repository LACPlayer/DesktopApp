# LACPlayer

LACPlayer is a native desktop media center built with C++, Qt 6 and SQLite.

## Requirements

Make sure the following dependencies are installed:

- Ubuntu 24.04
- C++17 compiler (G++)
- CMake
- Qt 6 (Widgets and SQL)
- SQLite
- libsodium
- GIO
- TagLib
- Libmpv

### Install dependencies

```bash
sudo apt update

sudo apt install -y \
    build-essential \
    cmake \
    pkg-config \
    qt6-base-dev \
    qt6-declarative-dev \
    libqt6sql6-sqlite \
    qml6-module-qtquick \
    qml6-module-qtquick-controls \
    qml6-module-qtquick-layouts \
    qml6-module-qtquick-dialogs \
    qml6-module-qtquick-templates \
    qml6-module-qtquick-window \
    qml6-module-qtqml \
    libgl1-mesa-dev \
    libxkbcommon-dev \
    libsodium-dev \
    libglib2.0-dev \
    avahi-utils \
    libtag1-dev \
    libmpv-dev
```

## Build

Clone the repository and navigate to the project directory.

```bash
cd LACPlayerDesktopApp
```

Configure and compile the project:

```bash
./build.sh all
```

## Run

Launch the application:

```bash
./build.sh run
```


## Build Commands

| Command | Description |
|---|---|
| `./build.sh configure` | Configure the project with CMake |
| `./build.sh build` | Compile the application |
| `./build.sh all` | Configure and compile |
| `./build.sh run` | Launch LACPlayer |
| `./build.sh clean` | Remove the build directory |
| `./build.sh rebuild` | Clean, configure and compile |

## Project Technologies

- **Language:** C++17
- **Framework:** Qt 6 Widgets
- **Build System:** CMake
- **Database:** SQLite
- **Password Hashing:** libsodium
- **Platform:** Linux / Ubuntu
