# Un solo eseguibile, senza DLL di terze parti accanto.
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE static)
set(VCPKG_LIBRARY_LINKAGE static)
# HTTPS con Schannel: i certificati radice sono quelli di Windows, aggiornati dal sistema.
set(POCO_ENABLE_NETSSL_WIN ON)
