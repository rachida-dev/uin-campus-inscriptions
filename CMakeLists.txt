cmake_minimum_required(VERSION 3.20)
project(uin_campus_inscriptions VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(uincampus_core STATIC
    src/administratif.cpp
    src/calculs.cpp
    src/enseignant.cpp
    src/etudiant.cpp
    src/evaluation.cpp
    src/note.cpp
    src/persistence.cpp
    src/personne.cpp
    src/regles.cpp
    src/saisie.cpp
    src/semestre.cpp
    src/ue.cpp
    src/version.cpp
)
target_include_directories(uincampus_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_definitions(uincampus_core PRIVATE
    UIN_VERSION="${PROJECT_VERSION}"
)

add_executable(uin_campus_app
    app/main.cpp
)
target_link_libraries(uin_campus_app PRIVATE
    uincampus_core
)

enable_testing()
add_subdirectory(modules/inscriptions)