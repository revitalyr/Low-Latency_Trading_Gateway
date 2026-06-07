cmake_minimum_required(VERSION 3.28)
project(trading_gateway LANGUAGES CXX)

# Suppress developer warnings from external dependencies
set(CMAKE_SUPPRESS_DEVELOPER_WARNINGS ON CACHE INTERNAL "")
if(POLICY CMP0169)
    cmake_policy(SET CMP0169 OLD)
endif()
if(POLICY CMP0175)
    cmake_policy(SET CMP0175 NEW)
endif()

# Настройки стандарта C++
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Компиляторные варнинги как ошибки
if(MSVC)
    add_compile_options(/W4 /WX)
    add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/EHsc>)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# Санитайзеры (передаётся из CI: -DUSE_SANITIZER=address,undefined,thread)
option(USE_SANITIZER "Enable sanitizer" "")
if(USE_SANITIZER)
    message(STATUS "Building with sanitizer: ${USE_SANITIZER}")
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fno-omit-frame-pointer -g -O1 -fsanitize=${USE_SANITIZER})
        add_link_options(-fno-omit-frame-pointer -fsanitize=${USE_SANITIZER})
    endif()
endif()

# Поиск потоков (Threads)
find_package(Threads REQUIRED)

# Поиск Boost (конфигурационные файлы от vcpkg)
find_package(Boost CONFIG REQUIRED COMPONENTS system asio)

# Поиск OpenSSL (TLS)
find_package(OpenSSL REQUIRED)

# --- 1. Lock-free queue library ---
add_library(lockfree_queue STATIC
    lockfree_queue/lockfree_queue.h
    lockfree_queue/lockfree_queue.cpp
)
# Настройка инклюдов: PUBLIC позволяет зависимым целям видеть эти хедеры
target_include_directories(lockfree_queue PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/lockfree_queue>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/interfaces>
)
target_link_libraries(lockfree_queue PRIVATE Threads::Threads)

# --- 2. StatsD client library ---
add_library(statsd_client STATIC
    network/statsd_client.h
    network/statsd_client.cpp
)
target_include_directories(statsd_client PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/network>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/interfaces>
)
target_link_libraries(statsd_client PUBLIC Boost::system Boost::asio)
if(WIN32)
    target_link_libraries(statsd_client PUBLIC Ws2_32)
endif()

# --- 3. Network library ---
add_library(network STATIC
    network/tcp_server.h
    network/tcp_server.cpp
    network/message_parser.h
    network/message_parser.cpp
)
target_include_directories(network PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/network>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/interfaces>
)
target_link_libraries(network PUBLIC Boost::system Boost::asio OpenSSL::SSL OpenSSL::Crypto PRIVATE Threads::Threads)
if(WIN32)
    target_link_libraries(network PUBLIC Ws2_32)
endif()

# --- 4. Matching engine library ---
add_library(matching_engine STATIC
    matching_engine/order_book.h
    matching_engine/order_book.cpp
    matching_engine/matching_engine.h
    matching_engine/matching_engine.cpp
)
target_include_directories(matching_engine PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/matching_engine>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/interfaces>
)
# matching_engine зависит от lockfree_queue
target_link_libraries(matching_engine 
    PUBLIC lockfree_queue 
    PRIVATE Threads::Threads
)

# --- 5. Order gateway executable ---
add_executable(order_gateway
    order_gateway/main.cpp
    order_gateway/gateway_server.h
    order_gateway/gateway_server.cpp
)
target_include_directories(order_gateway PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/order_gateway
)
# Линкуем только прямые зависимости (транзитивность сработает сама)
target_link_libraries(order_gateway PRIVATE 
    network 
    matching_engine
    lockfree_queue
    statsd_client
)

# --- Флаги компиляции (Target-specific) ---
if(MSVC)
    # Флаги только для Debug: включаем проверки RTC1, отключаем оптимизацию
    target_compile_options(order_gateway PRIVATE 
        $<$<CONFIG:Debug>:/Od /RTC1 /Oy->
    )

    # Флаги только для Release: включаем оптимизацию O2
    target_compile_options(order_gateway PRIVATE 
        $<$<CONFIG:Release>:/O2 /Oi /Ot>
    )
else()
    # Для GCC/Clang
    target_compile_options(order_gateway PRIVATE 
        $<$<CONFIG:Release>:-O3 -march=native>
        $<$<CONFIG:Debug>:-g -O0 -fno-omit-frame-pointer>
    )
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_compile_options(order_gateway PRIVATE -pthread)
        target_link_options(order_gateway PRIVATE -pthread)
    endif()
endif()

# Установка
include(GNUInstallDirs)
install(TARGETS order_gateway DESTINATION ${CMAKE_INSTALL_BINDIR})

# Copy OpenSSL DLLs to output directory for Windows
if(WIN32)
    # Get OpenSSL DLL paths from vcpkg installed directory
    set(OPENSSL_BIN_DIR "${CMAKE_PREFIX_PATH}/bin")
    
    # Function to copy DLLs for a target
    function(copy_openssl_dlls target)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENSSL_BIN_DIR}/libssl-3-x64.dll"
                "${OPENSSL_BIN_DIR}/libcrypto-3-x64.dll"
                $<TARGET_FILE_DIR:${target}>
            COMMENT "Copying OpenSSL DLLs to output directory"
        )
    endfunction()
    
    # Apply to order_gateway executable
    copy_openssl_dlls(order_gateway)
endif()

# --- 6. Tests (опционально) ---
option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS)
    find_package(Threads REQUIRED)
    find_package(OpenSSL REQUIRED)

    include(FetchContent)
    FetchContent_Declare(
        ut
        GIT_REPOSITORY https://github.com/boost-ext/ut
        GIT_TAG v1.1.9
    )
    FetchContent_MakeAvailable(ut)

    set(TEST_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_main.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_lockfree_queue.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_message_parser.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_matching_engine.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_performance.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_tcp_server.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_gateway_server.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/order_gateway/gateway_server.cpp"
    )

    add_executable(trading_gateway_tests ${TEST_SOURCES})

    target_include_directories(trading_gateway_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/lockfree_queue
        ${CMAKE_CURRENT_SOURCE_DIR}/network
        ${CMAKE_CURRENT_SOURCE_DIR}/matching_engine
        ${CMAKE_CURRENT_SOURCE_DIR}/interfaces
        ${CMAKE_CURRENT_SOURCE_DIR}/order_gateway
        ${CMAKE_CURRENT_SOURCE_DIR}/constants
    )

    target_link_libraries(trading_gateway_tests
        PRIVATE
        network
        matching_engine
        statsd_client
        ut
        Threads::Threads
    )

    if(WIN32)
        target_link_libraries(trading_gateway_tests PRIVATE Ws2_32)
    endif()

    target_compile_definitions(trading_gateway_tests PRIVATE BOOST_UT_DISABLE_MODULE _CRT_SECURE_NO_WARNINGS)

    # Copy OpenSSL DLLs for test executable on Windows
    if(WIN32)
        set(OPENSSL_BIN_DIR "${CMAKE_PREFIX_PATH}/bin")
        
        add_custom_command(TARGET trading_gateway_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENSSL_BIN_DIR}/libssl-3-x64.dll"
                "${OPENSSL_BIN_DIR}/libcrypto-3-x64.dll"
                $<TARGET_FILE_DIR:trading_gateway_tests>
            COMMENT "Copying OpenSSL DLLs to test output directory"
        )
    endif()

    include(CTest)
    add_test(NAME AllTests COMMAND trading_gateway_tests)
    set_tests_properties(AllTests PROPERTIES TIMEOUT 120)
endif()