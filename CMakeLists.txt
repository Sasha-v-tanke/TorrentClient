cmake_minimum_required(VERSION 3.29)
project(Torrent)

set(CMAKE_CXX_STANDARD 23)


# не менять->
find_package(OpenSSL REQUIRED)
include_directories(${OPENSSL_INCLUDE_DIR})

include(FetchContent)

set(CPR_USE_SYSTEM_CURL ON)
FetchContent_Declare(cpr GIT_REPOSITORY https://github.com/libcpr/cpr.git
        GIT_TAG 0817715923c9705e68994eb52ef9df3f6845beba) # The commit hash for 1.10.x. Replace with the latest from: https://github.com/libcpr/cpr/releases
FetchContent_MakeAvailable(cpr)
# <-не менять

add_executable(Torrent main.cpp
        logger.h
        logger.cpp
        run.h
        run.cpp
        bencode.cpp
        bencode.h
        byte_tools.cpp
        byte_tools.h
        torrent_file.cpp
        torrent_file.h
        piece_storage.h
        piece_storage.cpp
        piece.cpp
        piece.h
        tracker.cpp
        tracker.h
        peer.h
        file_manager.cpp
        file_manager.h
        producer.cpp
        producer.h
        tcp_connect.cpp
        tcp_connect.h
        message.cpp
        message.h
        config.h
        rated_list.h)

# не менять
target_link_libraries(${PROJECT_NAME} PUBLIC ${OPENSSL_LIBRARIES} cpr::cpr)
