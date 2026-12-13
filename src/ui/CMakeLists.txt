# NEXUS UI: the reusable QML components and design system used by every NEXUS
# Shell surface. Pure QML on top of Nexus.Core's Theme tokens.
qt6_add_library(nexusui STATIC)
set_target_properties(nexusui PROPERTIES POSITION_INDEPENDENT_CODE ON)
qt6_add_qml_module(nexusui
    URI Nexus.UI
    VERSION 1.0
    QML_FILES
        NxText.qml
        NxIcon.qml
        NxButton.qml
        NxSurface.qml
        NxMenu.qml
        NxMenuItem.qml
        NxMenuSeparator.qml
        NxToolTip.qml
        NxPopup.qml
        NxSwitch.qml
        NxSlider.qml
        NxTile.qml
        NxTextField.qml
        NxComboBox.qml
    IMPORTS Nexus.Core
)
target_link_libraries(nexusui PUBLIC Qt6::Quick nexuscore)
