add_library(slpmplugin MODULE
    slpmplugin.cpp
    slpmwidget.cpp
    slpmdecoder.cpp)

target_link_libraries(slpmplugin qdlt ${QT_PREFIX}::Widgets)
add_plugin(slpmplugin)
