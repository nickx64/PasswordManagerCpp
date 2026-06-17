# PasswordManager

A small Qt 6 desktop password manager that stores its users in a PostgreSQL
database (via `libpqxx`).

The project builds on **Windows**, **macOS** and **Linux**. The previous build
configuration only worked on Apple Silicon macOS because it baked Homebrew
paths into `CMakeLists.txt`; the build is now driven entirely by `find_package`
and CMake presets so it is fully cross-platform.

## Prerequisites

- A C++20 compiler
  - Windows: Visual Studio 2022 (MSVC v143) **or** Clang with Ninja
  - macOS: AppleClang 15+ (Xcode Command Line Tools)
  - Linux: GCC 11+ or Clang 14+
- CMake 3.21 or newer
- Qt 6 (Widgets module)
- libpqxx and libpq (PostgreSQL client library)
- A reachable PostgreSQL server (see [Database setup](#database-setup))

## Building on Windows

The recommended setup uses [vcpkg](https://github.com/microsoft/vcpkg) in
manifest mode together with the supplied `CMakePresets.json`. This is what
makes the project "just work" on Windows without any hand-edited paths.

1. Install Visual Studio 2022 with the *Desktop development with C++* workload
   (this gives you MSVC, CMake, and Ninja).
2. Install vcpkg once and expose it to CMake:

   ```powershell
   git clone https://github.com/microsoft/vcpkg "$env:USERPROFILE\vcpkg"
   & "$env:USERPROFILE\vcpkg\bootstrap-vcpkg.bat"
   [Environment]::SetEnvironmentVariable("VCPKG_ROOT", "$env:USERPROFILE\vcpkg", "User")
   ```

   Open a new PowerShell window so `VCPKG_ROOT` is picked up.

3. Configure and build using a preset. From the repo root:

   ```powershell
   cmake --preset windows-msvc
   cmake --build --preset windows-msvc
   ```

   The first configure step will take a while because vcpkg compiles Qt 6 and
   libpqxx from source. Subsequent builds are fast.

4. The runnable executable is produced at
   `build\windows-msvc\bin\Release\PasswordManager.exe`. `windeployqt` is
   invoked automatically as a post-build step, so the `bin\Release` directory
   already contains all the Qt DLLs and plugins needed to run the app — you
   can copy that folder anywhere.

### Alternative: Ninja + Developer Command Prompt

If you prefer Ninja (faster, single-config builds), open an
*x64 Native Tools Command Prompt for VS 2022* and run:

```bat
cmake --preset windows-ninja
cmake --build --preset windows-ninja
```

### Alternative: pre-built Qt instead of vcpkg

If you already have an official Qt 6 installation from
[the Qt online installer](https://www.qt.io/download), and libpqxx + libpq from
another source (for example pre-built binaries), point CMake at them:

```powershell
cmake -S . -B build ^
    -DCMAKE_PREFIX_PATH="C:/Qt/6.7.2/msvc2022_64;C:/path/to/libpqxx;C:/path/to/postgresql"
cmake --build build --config Release
```

## Building on macOS

```bash
brew install cmake ninja qt libpqxx libpq
cmake --preset macos
cmake --build --preset macos
```

If Homebrew installs Qt to a non-default prefix, pass it through:

```bash
cmake --preset macos -DCMAKE_PREFIX_PATH="$(brew --prefix qt);$(brew --prefix libpq)"
```

## Building on Linux

On Debian/Ubuntu:

```bash
sudo apt install build-essential cmake ninja-build \
    qt6-base-dev libpqxx-dev libpq-dev
cmake --preset linux
cmake --build --preset linux
```

On Fedora:

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel \
    libpqxx-devel libpq-devel
cmake --preset linux
cmake --build --preset linux
```

## Database setup

The application connects to a local PostgreSQL instance with the connection
string `host=localhost dbname=password_manager`. Create the database and
required schema before starting the app:

```sql
CREATE DATABASE password_manager;
\c password_manager

CREATE TYPE user_role AS ENUM ('USER', 'MOD', 'ADMIN', 'ROOT');

CREATE TABLE users (
    id                 SERIAL PRIMARY KEY,
    username           TEXT NOT NULL UNIQUE,
    password           TEXT NOT NULL,
    role               user_role NOT NULL DEFAULT 'USER',
    has_recovery_set   BOOLEAN NOT NULL DEFAULT FALSE,
    recovery_question  TEXT,
    recovery_answer    TEXT
);
```

If you connect to a remote server or use authentication, override the default
connection string by editing `UserManager.h` (the constructor's `host=...`
parameters) or by extending it to read from an environment variable.

On Windows, make sure the PostgreSQL server's `bin` directory is on `PATH`
(or that `libpq.dll` is alongside `PasswordManager.exe`) so the client library
can be loaded at runtime — when building through vcpkg this is handled
automatically.

## Project layout

```
.
├── CMakeLists.txt        # cross-platform build script
├── CMakePresets.json     # ready-to-use Windows / macOS / Linux presets
├── vcpkg.json            # manifest used for Windows builds via vcpkg
├── main.cpp              # Qt application entry point
├── mainWindow.{h,cpp,ui} # main window
├── login.{h,cpp,ui}      # login + forgotten-password dialog
├── registration.{h,cpp,ui}
├── options.{h,cpp,ui}    # account/admin options dialog
├── User.{h,cpp}          # user model
└── UserManager.{h,cpp}   # database access layer
```
