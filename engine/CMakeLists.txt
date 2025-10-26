cmake_minimum_required(VERSION 3.16)
project(crypto-arbitrage-engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -Wall -Wextra")

# ── Dependencies ──────────────────────────────────────────────────────
# Boost 1.90+: Beast/Asio/System are all header-only, use CONFIG mode
find_package(Boost CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

# RapidJSON (header-only)
find_path(RAPIDJSON_INCLUDE_DIR rapidjson/document.h
    HINTS /usr/local/include /opt/homebrew/include /usr/include)

# hiredis
find_library(HIREDIS_LIB hiredis HINTS /usr/local/lib /opt/homebrew/lib)
find_path(HIREDIS_INCLUDE_DIR hiredis/hiredis.h
    HINTS /usr/local/include /opt/homebrew/include /usr/include)

# ── Main engine binary ───────────────────────────────────────────────
add_executable(arbitrage-engine
    src/main.cpp
)

target_include_directories(arbitrage-engine PRIVATE
    ${Boost_INCLUDE_DIRS}
    ${OPENSSL_INCLUDE_DIR}
    ${RAPIDJSON_INCLUDE_DIR}
    ${HIREDIS_INCLUDE_DIR}
)

target_link_libraries(arbitrage-engine PRIVATE
    Boost::boost
    OpenSSL::SSL
    OpenSSL::Crypto
    ${HIREDIS_LIB}
    Threads::Threads
)

# ── Tests ─────────────────────────────────────────────────────────────
enable_testing()

add_executable(test_ring_buffer tests/test_ring_buffer.cpp)
target_include_directories(test_ring_buffer PRIVATE ${RAPIDJSON_INCLUDE_DIR})
target_link_libraries(test_ring_buffer PRIVATE Threads::Threads)
add_test(NAME RingBufferTests COMMAND test_ring_buffer)

add_executable(test_parsers tests/test_parsers.cpp)
target_include_directories(test_parsers PRIVATE ${RAPIDJSON_INCLUDE_DIR})
add_test(NAME ParserTests COMMAND test_parsers)

add_executable(test_detector tests/test_detector.cpp)
target_include_directories(test_detector PRIVATE
    ${RAPIDJSON_INCLUDE_DIR}
    ${HIREDIS_INCLUDE_DIR}
)
target_link_libraries(test_detector PRIVATE ${HIREDIS_LIB} Threads::Threads)
add_test(NAME DetectorTests COMMAND test_detector)
