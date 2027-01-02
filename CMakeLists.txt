cmake_minimum_required(VERSION 3.25)
project(LeggiBot VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Con il triplet di vcpkg tutto è statico. Con librerie compilate a parte resta il
# runtime normale di Visual Studio (/MD), lo stesso usato da POCO se non si cambia nulla.
if(MSVC AND VCPKG_TARGET_TRIPLET STREQUAL "x64-windows-leggibot")
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Senza vcpkg si usano le librerie già compilate in questa cartella, se esiste.
set(librerie_predefinite "")
if(WIN32 AND NOT VCPKG_TARGET_TRIPLET AND EXISTS "C:/AB_Project/ABLib/poco")
  set(librerie_predefinite "C:/AB_Project/ABLib")
endif()
set(LEGGIBOT_LIBRERIE "${librerie_predefinite}" CACHE PATH "Cartella con poco, sqlite-master e json-develop già compilati (vuota: usa vcpkg)")
if(LEGGIBOT_LIBRERIE)
  include(cmake/LibrerieLocali.cmake)
endif()

if(WIN32)
  find_package(Poco REQUIRED COMPONENTS Foundation XML JSON Util Net NetSSLWin)
  set(LEGGIBOT_TLS Poco::NetSSLWin)
else()
  # Usato solo per provare il codice su Linux.
  find_package(Poco REQUIRED COMPONENTS Foundation XML JSON Util Net NetSSL)
  set(LEGGIBOT_TLS Poco::NetSSL)
endif()
find_package(SQLite3 REQUIRED)
if(NOT TARGET doctest::doctest)
  find_package(doctest CONFIG REQUIRED)
endif()

add_library(leggibot_core STATIC
  src/Archivio.cpp
  src/ArchivioZip.cpp
  src/Avanzamento.cpp
  src/Calendario.cpp
  src/ClientHttp.cpp
  src/Comuni.cpp
  src/Configurazione.cpp
  src/Date.cpp
  src/DivisoreTesto.cpp
  src/FonteGazzetta.cpp
  src/FonteNormattiva.cpp
  src/InvioGazzetta.cpp
  src/IstanzaUnica.cpp
  src/Messaggi.cpp
  src/Motore.cpp
  src/Processo.cpp
  src/Pubblicatore.cpp
  src/Regioni.cpp
  src/Registro.cpp
  src/RiservaGazzetta.cpp
  src/ServerLlama.cpp
  src/Sintetizzatore.cpp
  src/Testo.cpp
  src/Token.cpp
  src/Verificatore.cpp)
target_include_directories(leggibot_core PUBLIC src)
target_link_libraries(leggibot_core PUBLIC
  Poco::Foundation Poco::XML Poco::JSON Poco::Util Poco::Net ${LEGGIBOT_TLS} SQLite::SQLite3)
if(WIN32)
  target_compile_definitions(leggibot_core PUBLIC LEGGIBOT_TLS_WINDOWS NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
if(MSVC)
  target_compile_options(leggibot_core PUBLIC /utf-8 /W4 /permissive-)
else()
  target_compile_options(leggibot_core PUBLIC -Wall -Wextra)
endif()

if(WIN32)
  enable_language(RC)
  set(LEGGIBOT_ICONA risorse/leggibot.rc)
endif()

add_executable(LeggiBot src/main.cpp ${LEGGIBOT_ICONA})
target_link_libraries(LeggiBot PRIVATE leggibot_core)
if(LEGGIBOT_LIBRERIE)
  leggibot_copia_dll(LeggiBot)
endif()

# Interfaccia grafica: usa gli oggetti AB_ della FLTK modificata, che quella standard non ha.
# Il programma a riga di comando non ne dipende.
find_package(FLTK CONFIG QUIET)
set(LEGGIBOT_FLTK_AB OFF)
if(TARGET fltk::fltk)
  get_target_property(cartelle_fltk fltk::fltk INTERFACE_INCLUDE_DIRECTORIES)
  foreach(cartella IN LISTS cartelle_fltk LEGGIBOT_FLTK)
    if(EXISTS "${cartella}/FL/AB_Nav_Bar.H")
      set(LEGGIBOT_FLTK_AB ON)
    endif()
  endforeach()
endif()
if(LEGGIBOT_FLTK_AB)
  add_executable(LeggiBotUI WIN32
    src/ui/main_ui.cpp
    src/ui/FinestraPrincipale.cpp
    src/ui/PaginaCalendario.cpp
    src/ui/PaginaGazzetta.cpp
    src/ui/PaginaImpostazioni.cpp
    src/ui/Tema.cpp
    ${LEGGIBOT_ICONA})
  target_link_libraries(LeggiBotUI PRIVATE leggibot_core fltk::fltk)
  if(WIN32)
    target_link_libraries(LeggiBotUI PRIVATE dwmapi advapi32)
  endif()
  # La finestra avvia LeggiBot, che deve quindi esistere nella stessa cartella.
  add_dependencies(LeggiBotUI LeggiBot)
  if(LEGGIBOT_LIBRERIE)
    leggibot_copia_dll(LeggiBotUI)
  endif()
else()
  message(STATUS "FLTK con gli oggetti AB_ non trovata: l'interfaccia grafica non viene compilata")
endif()

enable_testing()
add_executable(leggibot_test
  tests/test_main.cpp
  tests/test_calendario.cpp
  tests/test_fonte.cpp
  tests/test_gazzetta.cpp
  tests/test_riserva.cpp
  tests/test_motore.cpp
  tests/test_rete.cpp
  tests/test_server.cpp
  tests/test_sintesi.cpp
  tests/test_testo.cpp
  tests/test_verificatore.cpp)
target_link_libraries(leggibot_test PRIVATE leggibot_core doctest::doctest)
target_compile_definitions(leggibot_test PRIVATE LEGGIBOT_CARTELLA="${CMAKE_SOURCE_DIR}")
if(LEGGIBOT_LIBRERIE)
  leggibot_copia_dll(leggibot_test)
endif()
add_test(NAME leggibot_test COMMAND leggibot_test)
