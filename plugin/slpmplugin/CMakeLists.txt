add_library(slpmplugin MODULE
    slpmplugin.cpp
    slpmwidget.cpp
    protocolengine.cpp)

target_link_libraries(slpmplugin qdlt ${QT_PREFIX}::Widgets)
add_plugin(slpmplugin)

# Install protocol definition files alongside the plugin binary
install(DIRECTORY protocols/
    DESTINATION ${DLT_PLUGIN_INSTALLATION_PATH}/protocols
    FILES_MATCHING PATTERN "*.json")
