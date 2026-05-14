cmake_minimum_required(VERSION 3.15)
project(my_sfml_project)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Путь к твоей библиотеке
set(SFML_DIR "D:/projects/test1122/SFML/lib/cmake/SFML")

# В SFML 3 названия компонентов пишутся с БОЛЬШОЙ буквы:
find_package(SFML 3 REQUIRED COMPONENTS Window Graphics Audio System PATHS "${SFML_DIR}" NO_DEFAULT_PATH)

add_executable(my_app main.cpp)

# Здесь тоже используем большие буквы для целей (targets)
target_link_libraries(my_app PRIVATE SFML::Window SFML::Graphics SFML::Audio SFML::System)

if(WIN32)
    add_custom_command(TARGET my_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "D:/projects/test1122/SFML/bin"
        "$<TARGET_FILE_DIR:my_app>"
    )
endif()