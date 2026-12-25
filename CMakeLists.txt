cmake_minimum_required(VERSION 3.25)
project(LeggiBot VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(WIN32)
  find_package(Poco REQUIRED COMPONENTS Foundation JSON Util Net NetSSLWin)
  set(LEGGIBOT_TLS Poco::NetSSLWin)
else()
  # Usato solo per provare il codice su Linux.
  find_package(Poco REQUIRED COMPONENTS Foundation JSON Util Net NetSSL)
  set(LEGGIBOT_TLS Poco::NetSSL)
endif()
find_package(SQLite3 REQUIRED)
find_package(doctest CONFIG REQUIRED)

add_library(leggibot_core STATIC
  src/Archivio.cpp
  src/ArchivioZip.cpp
  src/ClientHttp.cpp
  src/Configurazione.cpp
  src/Date.cpp
  src/DivisoreTesto.cpp
  src/FonteNormattiva.cpp
  src/IstanzaUnica.cpp
  src/Messaggi.cpp
  src/Motore.cpp
  src/Pubblicatore.cpp
  src/Registro.cpp
  src/Sintetizzatore.cpp
  src/Testo.cpp
  src/Verificatore.cpp)
target_include_directories(leggibot_core PUBLIC src)
target_link_libraries(leggibot_core PUBLIC
  Poco::Foundation Poco::JSON Poco::Util Poco::Net ${LEGGIBOT_TLS} SQLite::SQLite3)
if(WIN32)
  target_compile_definitions(leggibot_core PUBLIC LEGGIBOT_TLS_WINDOWS NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
if(MSVC)
  target_compile_options(leggibot_core PUBLIC /utf-8 /W4 /permissive-)
else()
  target_compile_options(leggibot_core PUBLIC -Wall -Wextra)
endif()

add_executable(LeggiBot src/main.cpp)
target_link_libraries(LeggiBot PRIVATE leggibot_core)

enable_testing()
add_executable(leggibot_test
  tests/test_main.cpp
  tests/test_fonte.cpp
  tests/test_motore.cpp
  tests/test_rete.cpp
  tests/test_sintesi.cpp
  tests/test_testo.cpp
  tests/test_verificatore.cpp)
target_link_libraries(leggibot_test PRIVATE leggibot_core doctest::doctest)
target_compile_definitions(leggibot_test PRIVATE LEGGIBOT_CARTELLA="${CMAKE_SOURCE_DIR}")
add_test(NAME leggibot_test COMMAND leggibot_test)
