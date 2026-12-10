add_library(UInput-qml MODULE
    plugin.cpp
    uinput.cpp
)

target_include_directories(UInput-qml PRIVATE ${LIBEVDEV_INCLUDE_DIRS})
target_link_libraries(UInput-qml Qt5::Qml ${LIBEVDEV_LDFLAGS})
add_lomiri_plugin(UInput 0.1 UInput TARGETS UInput-qml)
