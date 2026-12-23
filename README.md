# shortcut

Manage shortcut of JYVUIX

Made with RICA's template qt-cpp (QTC): C++17, Qt 6 Widgets, CMake and Ninja, Qt Test.

    cmake --preset debug && cmake --build --preset debug   # build
    ctest --preset debug                                    # the tests, without a screen
    build/debug/shortcut                                    # start it
    build/debug/shortcut --version

Its data folder: the user's standard place, or the one RICA gives a level it launches (`RICA_LEVEL_DATA_DIR`).

Its download for Linux: "Publish on GitHub" in RICA's Git tab starts `.github/workflows/publish.yml`, which builds one
file (an AppImage, Qt inside) and offers it on the page of the version. `linux/` holds its menu entry and its icon.
