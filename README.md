# shortcut

Manage shortcut of JYVUIX

Made with RICA's template qt-cpp (QTC): C++17, Qt 6 Widgets, CMake and Ninja, Qt Test.

    cmake --preset debug && cmake --build --preset debug   # build
    ctest --preset debug                                    # the tests, without a screen
    build/debug/shortcut                                    # start it
    build/debug/shortcut --version

Its data folder: the user's standard place, or the one RICA gives a level it launches (`RICA_LEVEL_DATA_DIR`).
