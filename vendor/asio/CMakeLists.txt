cmake_minimum_required(VERSION 3.4...3.20 FATAL_ERROR)
project(asio VERSION 1.30.2)

find_package(Threads REQUIRED)

option(ASIO_BUILD_SPERATE_LIB on)
option(ASIO_BUILD_SHARED_LIB  off)
option(ASIO_BUILD_FOR_XP      off)
option(ASIO_ENABLE_OPENSSL    off)
option(ASIO_NOEXCEPT          off)

set(ASIO_INCLUDE_DIR
        ${PROJECT_SOURCE_DIR}/include
)

set(ASIO_COMPILE_DEFINITIONS 
        ASIO_STANDALONE 
        ASIO_NO_DEPRECATED
        ASIO_DISABLE_VISIBILITY
)

set(ASIO_LINKED_LIBS
        Threads::Threads)

set(ASIO_SRC ${PROJECT_SOURCE_DIR}/src/asio.cpp)

if(CMAKE_SYSTEM_NAME MATCHES "Windows")
    # macro see @ https://stackoverflow.com/a/40217291/1746503
    macro(get_win32_winnt version)
        if(CMAKE_SYSTEM_VERSION)
            set(ver ${CMAKE_SYSTEM_VERSION})
            string(REGEX MATCH "^([0-9]+).([0-9])" ver ${ver})
            string(REGEX MATCH "^([0-9]+)" verMajor ${ver})
            # Check for Windows 10, b/c we'll need to convert to hex 'A'.
            if("${verMajor}" MATCHES "10")
              set(verMajor "A")
              string(REGEX REPLACE "^([0-9]+)" ${verMajor} ver ${ver})
            endif("${verMajor}" MATCHES "10")
            # Remove all remaining '.' characters.
            string(REPLACE "." "" ver ${ver})
            # Prepend each digit with a zero.
            string(REGEX REPLACE "([0-9A-Z])" "0\\1" ver ${ver})
            set(${version} "0x${ver}")
        endif()
    endmacro()

    if(NOT DEFINED _WIN32_WINNT AND NOT ASIO_BUILD_FOR_XP)
        get_win32_winnt(ver)
        set(_WIN32_WINNT 0x0601)
    elseif(ASIO_BUILD_FOR_XP)
        set(_WIN32_WINNT 0x0501)
        list(APPEND ASIO_COMPILE_DEFINITIONS ASIO_ENABLE_CANCELIO ASIO_DISABLE_IOCP)
    endif()

    message(STATUS "ASIO: Set _WIN32_WINNET=${_WIN32_WINNT}")

    list(APPEND ASIO_COMPILE_DEFINITIONS _WIN32_WINNT=${_WIN32_WINNT} WIN32_LEAN_AND_MEAN)
endif()

if(ASIO_NOEXCEPT)
    list(APPEND ASIO_COMPILE_DEFINITIONS ASIO_NO_EXCEPTIONS)
endif()

if(ASIO_ENABLE_OPENSSL)
    list(APPEND ASIO_SRC ${PROJECT_SOURCE_DIR}/src/asio_ssl.cpp)
    list(APPEND ASIO_LINKED_LIBS ssl)
    list(APPEND ASIO_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/openssl-cmake/include)
    add_subdirectory(openssl-cmake)
endif()

set(ASIO_TRAGET_KEYWORD INTERFACE)

if(ASIO_BUILD_SPERATE_LIB)
    message(STATUS "ASIO: building seperated library")
    list(APPEND ASIO_COMPILE_DEFINITIONS ASIO_SEPARATE_COMPILATION)
    if(ASIO_BUILD_SHARED_LIB)
        list(APPEND ASIO_COMPILE_DEFINITIONS ASIO_DYN_LINK)
        add_library(${PROJECT_NAME} SHARED ${ASIO_SRC})
    else()
        add_library(${PROJECT_NAME} STATIC ${ASIO_SRC})
    endif()
    set(ASIO_TRAGET_KEYWORD PUBLIC)
else()
    add_library(${PROJECT_NAME} INTERFACE)
endif()

target_compile_definitions(${PROJECT_NAME} 
    ${ASIO_TRAGET_KEYWORD}
        ${ASIO_COMPILE_DEFINITIONS}
        _SILENCE_CXX17_ALLOCATOR_VOID_DEPRECATION_WARNING
)
target_link_libraries(${PROJECT_NAME}
    ${ASIO_TRAGET_KEYWORD}
        ${ASIO_LINKED_LIBS}
)
target_include_directories(${PROJECT_NAME} 
    ${ASIO_TRAGET_KEYWORD}
        ${ASIO_INCLUDE_DIR}
)

add_library(asio::asio ALIAS ${PROJECT_NAME})