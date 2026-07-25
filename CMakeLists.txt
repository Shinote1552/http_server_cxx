cmake_minimum_required(VERSION 3.21)
project(http_server VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(http_server src/cmd/main.cpp)

# Подключаем Winsock на Windows
if(WIN32)
    target_link_libraries(http_server PRIVATE ws2_32)
endif()


# На Linux сокеты встроены в стандартную библиотеку
if(UNIX)
endif()

if(BUILD_STATIC)
    if(WIN32)
    endif()

    # На Linux для статической линковки системных библиотек добавляем флаг -static
    if(UNIX)
        target_link_options(http_server PRIVATE -static)
    endif()
endif()