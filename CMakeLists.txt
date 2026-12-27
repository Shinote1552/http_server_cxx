cmake_minimum_required(VERSION 3.16)
project(http_server VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_executable(http_server
    src/cmd/main.cpp
    src/app/http_server.cpp
    src/app/http_codec.cpp
    src/router/router.cpp
)

target_include_directories(http_server PRIVATE src)
target_link_libraries(http_server PRIVATE Threads::Threads)

if(WIN32)
    target_sources(http_server PRIVATE
        src/infrastructure/tcp_socket/windows/tcp_socket.cpp
        src/infrastructure/signal_waiter/windows/signal_waiter.cpp
    )
    target_link_libraries(http_server PRIVATE ws2_32)
elseif(UNIX)
    target_sources(http_server PRIVATE
        src/infrastructure/tcp_socket/linux/tcp_socket.cpp
        src/infrastructure/signal_waiter/linux/signal_waiter.cpp
    )
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

if(MSVC)
    target_compile_options(http_server PRIVATE /W4)
else()
    target_compile_options(http_server PRIVATE -Wall -Wextra -Wpedantic)
endif()