cmake_minimum_required(VERSION 3.21)
project(http_server VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(http_server src/cmd/main.cpp)

# ----- Подключение Abseil вручную -----
set(ABSL_TARGETS_FILE "${CMAKE_BINARY_DIR}/vcpkg_installed/${VCPKG_TARGET_TRIPLET}/share/absl/abslTargets.cmake")
if(EXISTS ${ABSL_TARGETS_FILE})
    include(${ABSL_TARGETS_FILE})
else()
    message(FATAL_ERROR "Abseil targets file not found: ${ABSL_TARGETS_FILE}")
endif()
target_link_libraries(http_server PRIVATE
    absl::flat_hash_map
)

target_include_directories(http_server PRIVATE src)

target_include_directories(http_server PRIVATE
    "${CMAKE_BINARY_DIR}/vcpkg_installed/${VCPKG_TARGET_TRIPLET}/include"
)

target_sources(http_server PRIVATE
    src/app/http_server.cpp
    src/app/http_server.hpp
    src/app/deps/request_handler_interface.hpp
    src/app/deps/socket_interface.hpp

    src/domain/request.hpp
    src/domain/response.hpp
    src/domain/status.hpp

    src/infrastructure/tcp_socket/tcp_socket.hpp
)


# Подключаем Winsock на Windows
if(WIN32)
    target_link_libraries(http_server PRIVATE ws2_32)
    target_sources(http_server PRIVATE src/infrastructure/tcp_socket/windows/tcp_socket.cpp)
elseif(UNIX)
    target_sources(http_server PRIVATE src/infrastructure/tcp_socket/linux/tcp_socket.cpp)
endif()


# На Linux сокеты встроены в стандартную библиотеку
if(UNIX)
endif()

if(BUILD_STATIC)
    if(WIN32)
    # На Linux для статической линковки системных библиотек добавляем флаг -static
    elseif(UNIX)
        target_link_options(http_server PRIVATE -static)

    endif()
endif()