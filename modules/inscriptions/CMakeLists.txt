# Bibliotheque d'en-tetes du module (aucun fichier .cpp a compiler).
add_library(uincampus_inscriptions INTERFACE)
target_include_directories(uincampus_inscriptions INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/uincampus/inscriptions)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(uincampus_inscriptions INTERFACE -Wall -Wextra)
endif()

# Quand le socle est present, decommenter :
# target_link_libraries(uincampus_inscriptions INTERFACE uincampus_core)

# Application : le menu.
add_executable(uin-inscriptions app/main.cpp)
target_link_libraries(uin-inscriptions PRIVATE uincampus_inscriptions)

# Tests et programme de verification.
foreach(nom verification test_graphe test_maquette test_inscription test_persistance)
    add_executable(${nom} tests/${nom}.cpp)
    target_link_libraries(${nom} PRIVATE uincampus_inscriptions)
    add_test(NAME ${nom} COMMAND ${nom})
endforeach()

# GCC sous MSYS2 : std::println demande la bibliotheque stdc++exp.
if(MINGW)
    target_link_libraries(test_graphe PRIVATE stdc++exp)
endif()