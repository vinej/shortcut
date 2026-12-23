# QTC-02 { C++17 and Qt 6 Widgets, built with CMake and Ninja from the presets (CMakePresets.json); ctest runs the
# tests. } QTC-02
cmake_minimum_required(VERSION 3.21)
project(shortcut VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test LinguistTools)
qt_standard_project_setup(I18N_TRANSLATED_LANGUAGES fr)

# The program, without its main: the tests link it too.
add_library(program STATIC
    src/app/Toml.cpp src/app/Toml.h
    src/app/Manifest.cpp src/app/Manifest.h
    src/app/Paths.cpp src/app/Paths.h
    src/app/Log.cpp src/app/Log.h
    src/app/Errors.cpp src/app/Errors.h
    src/app/Backups.cpp src/app/Backups.h
    src/app/SafeFile.cpp src/app/SafeFile.h
    src/app/Language.cpp src/app/Language.h
    # REQ-02 {
    src/app/ShortcutFile.cpp src/app/ShortcutFile.h
    # } REQ-02
    src/ui/MainWindow.cpp src/ui/MainWindow.h
    # REQ-06 {
    src/ui/MainWindowEdit.cpp
    src/ui/ShortcutDialog.cpp src/ui/ShortcutDialog.h
    # } REQ-06
    # BUG-01 {
    src/ui/FieldWidth.cpp src/ui/FieldWidth.h
    # } BUG-01
)
target_include_directories(program PUBLIC src)
target_link_libraries(program PUBLIC Qt6::Widgets)
# QTC-01 {
# the manifest travels in the program: it is read and checked at each start
qt_add_resources(program manifest PREFIX "/" FILES program.toml)
# } QTC-01
# QTC-09 {
# the texts of the interface, translated with Qt's tools: i18n/*.ts, built into the program
qt_add_translations(program TS_FILES i18n/app_fr.ts RESOURCE_PREFIX "/i18n")
# } QTC-09

qt_add_executable(shortcut src/main.cpp)
target_link_libraries(shortcut PRIVATE program)

# QTC-12 {
# the tests: Qt Test, one executable per file it tests, run by ctest without a screen
enable_testing()
function(program_test name source)
    qt_add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE program Qt6::Test)
    target_compile_definitions(${name} PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()
program_test(toml_test tests/app/TomlTest.cpp)
program_test(manifest_test tests/app/ManifestTest.cpp)
program_test(paths_test tests/app/PathsTest.cpp)
program_test(log_test tests/app/LogTest.cpp)
program_test(backups_test tests/app/BackupsTest.cpp)
program_test(safe_file_test tests/app/SafeFileTest.cpp)
program_test(language_test tests/app/LanguageTest.cpp)
program_test(main_window_test tests/ui/MainWindowTest.cpp)
program_test(file_size_test tests/FileSizeTest.cpp)
# } QTC-12
# REQ-02 {
program_test(shortcut_file_test tests/app/ShortcutFileTest.cpp)
# } REQ-02
# REQ-07 {
program_test(comment_test tests/ui/CommentTest.cpp)
# } REQ-07
# REQ-06 {
program_test(add_shortcut_test tests/ui/AddShortcutTest.cpp)
# } REQ-06
# REQ-08 {
program_test(edit_shortcut_test tests/ui/EditShortcutTest.cpp)
# } REQ-08
# REQ-09 {
program_test(remove_shortcut_test tests/ui/RemoveShortcutTest.cpp)
# } REQ-09
# REQ-05 {
program_test(invalid_file_test tests/ui/InvalidFileTest.cpp)
# } REQ-05
# REQ-12 {
program_test(remove_comment_test tests/ui/RemoveCommentTest.cpp)
# } REQ-12
# BUG-01 {
program_test(field_width_test tests/ui/FieldWidthTest.cpp)
# } BUG-01
