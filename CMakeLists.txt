cmake_minimum_required (VERSION 3.26)

project (oop1_ex04)
set (MY_AUTHORS "Elyasaf_Tsubara-Netanel_Markovsky")

include (cmake/CompilerSettings.cmake)

add_executable (${CMAKE_PROJECT_NAME})

if (MSVC)
    target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE /utf-8)
endif()

target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE $<$<CONFIG:DEBUG>:-fsanitize=address>)
if (NOT MSVC)
    target_link_options(${CMAKE_PROJECT_NAME} PRIVATE $<$<CONFIG:DEBUG>:-fsanitize=address>)
endif()

add_subdirectory (include)
add_subdirectory (src)
add_subdirectory (resources)

include (cmake/Zip.cmake)

if (WIN32)
    set (SFML_LOCATION "C:/SFML/SFML-3.1.0")
    set (SFML_DIR "${SFML_LOCATION}/lib/cmake/SFML")
    find_package (SFML 3.1 COMPONENTS Graphics Main REQUIRED)
    target_link_libraries (${CMAKE_PROJECT_NAME} SFML::Graphics SFML::Main)
    include (cmake/SFML.cmake)
else ()
    find_package (SFML 3.1 COMPONENTS Graphics REQUIRED)
    target_link_libraries (${CMAKE_PROJECT_NAME} SFML::Graphics)
endif ()
