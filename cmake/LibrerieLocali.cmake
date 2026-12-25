# Usa POCO, SQLite e doctest già presenti sul PC, senza vcpkg.
# I percorsi partono da LEGGIBOT_LIBRERIE, ma ognuno si può cambiare con -D.
file(TO_CMAKE_PATH "${LEGGIBOT_LIBRERIE}" LEGGIBOT_LIBRERIE)

set(LEGGIBOT_POCO "${LEGGIBOT_LIBRERIE}/poco" CACHE PATH "Cartella di POCO, compilato al suo interno")
set(LEGGIBOT_SQLITE "${LEGGIBOT_LIBRERIE}/sqlite-master/sqlite-master" CACHE PATH "Cartella di SQLite")
set(LEGGIBOT_FLTK "${LEGGIBOT_LIBRERIE}/fltk-1.4.2_VS2022_X64/fltk-1.4.2_VS2022_X64" CACHE PATH "Cartella di FLTK, compilata al suo interno")
set(LEGGIBOT_DOCTEST "${LEGGIBOT_LIBRERIE}/json-develop/tests/thirdparty" CACHE PATH "Cartella che contiene doctest/doctest.h")

# POCO: i file di configurazione stanno in "Poco" se è compilato nella cartella dei
# sorgenti, in "cmake" o "lib/cmake/Poco" se è stato installato.
find_path(LEGGIBOT_POCO_CONFIG PocoConfig.cmake
  PATHS "${LEGGIBOT_POCO}/Poco" "${LEGGIBOT_POCO}/cmake" "${LEGGIBOT_POCO}/lib/cmake/Poco"
  NO_DEFAULT_PATH)
if(NOT LEGGIBOT_POCO_CONFIG)
  message(FATAL_ERROR "PocoConfig.cmake non trovato in ${LEGGIBOT_POCO}. Configura POCO con CMake oppure indica la cartella con -DLEGGIBOT_POCO=...")
endif()
if(WIN32 AND NOT EXISTS "${LEGGIBOT_POCO_CONFIG}/PocoNetSSLWinConfig.cmake")
  message(FATAL_ERROR
    "A questo POCO manca NetSSL_Win, il modulo per HTTPS. Aggiungilo con:\n"
    "  cmake -S ${LEGGIBOT_POCO} -B ${LEGGIBOT_POCO} -DENABLE_NETSSL_WIN=ON -DENABLE_NETSSL=OFF -DENABLE_CRYPTO=OFF -DENABLE_JWT=OFF\n"
    "e ricompila POCO. Vedi README, \"Usare le proprie librerie\".")
endif()
set(Poco_DIR "${LEGGIBOT_POCO_CONFIG}" CACHE PATH "Configurazione di POCO" FORCE)

# Poco/OrderedMap.h include "Poco/ordered_map.h", che sta tra le dipendenze di POCO.
# Un POCO installato lo copia insieme agli altri, uno usato dai sorgenti non lo espone.
if(EXISTS "${LEGGIBOT_POCO}/dependencies/tessil/include/Poco/ordered_map.h")
  include_directories(SYSTEM "${LEGGIBOT_POCO}/dependencies/tessil/include")
endif()

# FLTK è facoltativa: senza, manca solo l'interfaccia grafica.
if(EXISTS "${LEGGIBOT_FLTK}/FLTKConfig.cmake")
  set(FLTK_DIR "${LEGGIBOT_FLTK}" CACHE PATH "Configurazione di FLTK" FORCE)
endif()

# SQLite: find_package(SQLite3) usa queste due variabili.
find_path(SQLite3_INCLUDE_DIR sqlite3.h
  PATHS "${LEGGIBOT_SQLITE}/include" "${LEGGIBOT_SQLITE}" NO_DEFAULT_PATH)
find_library(SQLite3_LIBRARY NAMES sqlite3
  PATHS "${LEGGIBOT_SQLITE}/lib" "${LEGGIBOT_SQLITE}" NO_DEFAULT_PATH)
find_file(LEGGIBOT_SQLITE_DLL sqlite3.dll
  PATHS "${LEGGIBOT_SQLITE}/bin" "${LEGGIBOT_SQLITE}" "${LEGGIBOT_SQLITE}/lib" NO_DEFAULT_PATH)
if(NOT SQLite3_INCLUDE_DIR OR NOT SQLite3_LIBRARY)
  message(FATAL_ERROR "sqlite3.h o sqlite3.lib non trovati in ${LEGGIBOT_SQLITE}. Indica la cartella con -DLEGGIBOT_SQLITE=...")
endif()

# doctest è un solo file di intestazione.
if(NOT EXISTS "${LEGGIBOT_DOCTEST}/doctest/doctest.h")
  message(FATAL_ERROR "doctest/doctest.h non trovato in ${LEGGIBOT_DOCTEST}. Indica la cartella con -DLEGGIBOT_DOCTEST=...")
endif()
add_library(doctest::doctest INTERFACE IMPORTED)
target_include_directories(doctest::doctest INTERFACE "${LEGGIBOT_DOCTEST}")

# Mette accanto all'eseguibile le DLL di POCO e SQLite, altrimenti Windows non lo avvia.
function(leggibot_copia_dll programma)
  if(NOT WIN32)
    return()
  endif()
  set(dll "$<TARGET_RUNTIME_DLLS:${programma}>")
  add_custom_command(TARGET ${programma} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E "$<IF:$<BOOL:${dll}>,copy_if_different;${dll};$<TARGET_FILE_DIR:${programma}>,true>"
    COMMAND_EXPAND_LISTS)
  if(LEGGIBOT_SQLITE_DLL)
    add_custom_command(TARGET ${programma} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "${LEGGIBOT_SQLITE_DLL}" "$<TARGET_FILE_DIR:${programma}>")
  endif()
endfunction()
