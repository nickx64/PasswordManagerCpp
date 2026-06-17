cmake_minimum_required(VERSION 4.0)
project(PasswordManager)

set(CMAKE_CXX_STANDARD 20)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(PostgreSQL_ROOT "/opt/homebrew/Cellar/postgresql@18/18.3")
set(PostgreSQL_INCLUDE_DIR "/opt/homebrew/Cellar/postgresql@18/18.3/include")
set(PostgreSQL_LIBRARY "/opt/homebrew/Cellar/postgresql@18/18.3/lib/postgresql/libpq.dylib")
set(CMAKE_PREFIX_PATH "/opt/homebrew/opt/qt")

find_package(PostgreSQL REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

include_directories(/opt/homebrew/include ${PostgreSQL_INCLUDE_DIRS})
link_directories(/opt/homebrew/lib)

add_executable(PasswordManager
        main.cpp
        User.cpp
        UserManager.cpp
        mainWindow.ui
        mainWindow.cpp
        mainWindow.h
        registration.h
        registration.cpp
        registration.ui
        login.cpp
        login.h
        login.ui
        options.cpp
        options.h
        options.ui
)

target_link_libraries(PasswordManager PRIVATE pqxx ${PostgreSQL_LIBRARIES} Qt6::Widgets)
