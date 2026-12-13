pragma ComponentBehavior: Bound
import QtQuick
import EmojiPicker

Item {
    id: panel
    required property Picker picker

    readonly property var themeColors: picker.colors
    readonly property int columns: 8
    readonly property int maxSelection: 32
    readonly property var toneColors: ["#ffcd60", "#f7dbbb", "#e4b285", "#bc8154", "#9b623d", "#65412c"]
    readonly property var toneNames: [
        qsTr("Default skin tone"), qsTr("Light skin tone"), qsTr("Medium-light skin tone"),
        qsTr("Medium skin tone"), qsTr("Medium-dark skin tone"), qsTr("Dark skin tone")
    ]

    width: 480
    height: 525

    function vivid(color: color): color {
        return Qt.hsla(color.hslHue, Math.min(1, color.hslSaturation * 1.35), color.hslLightness, 1)
    }

    LiquidGlass {
        anchors.fill: parent
        surface: panel.themeColors.surface
        primary: panel.vivid(panel.themeColors.accent)
        secondary: panel.vivid(panel.themeColors.secondary)
        tertiary: panel.vivid(panel.themeColors.tertiary)
    }

    component GlassButton: Rectangle {
        id: face
        property color fill: panel.themeColors.raised
        property color rim: panel.themeColors.outline
        property real opacityLevel: 0.62
        property bool highlighted: false
        property bool hovered: false
        property bool pressed: false

        border.color: Qt.alpha(rim, highlighted ? 0.65 : hovered ? 0.53 : 0.32)
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Qt.alpha(Qt.tint(panel.vivid(face.fill),
                                         Qt.alpha(face.highlighted ? panel.vivid(face.rim) : panel.themeColors.text,
                                                  face.hovered ? 0.33 : 0.21)),
                                Math.min(1, face.opacityLevel + 0.10))
            }
            GradientStop {
                position: 1
                color: Qt.alpha(Qt.tint(panel.vivid(face.fill),
                                         Qt.alpha(panel.themeColors.surface, face.pressed ? 0.34 : 0.09)),
                                face.opacityLevel)
            }
        }
    }

    function updateResults() {
        picker.filter(search.text)
        grid.currentIndex = grid.count > 0 ? 0 : -1
        grid.positionViewAtBeginning()
    }

    function moveSelection(offset: int) {
        if (grid.count === 0)
            return
        if (Math.abs(offset) === columns)
            grid.currentIndex = Math.max(0, Math.min(grid.count - 1, grid.currentIndex + offset))
        else
            grid.currentIndex = (grid.currentIndex + offset + grid.count) % grid.count
        grid.positionViewAtIndex(grid.currentIndex, GridView.Contain)
    }

    function pickerCopy(event: KeyEvent): bool {
        return event.key === Qt.Key_C && event.modifiers === Qt.ControlModifier
    }

    Connections {
        target: panel.picker
        function onOpening() {
            search.clear()
            panel.updateResults()
            search.forceActiveFocus()
        }
    }

    Rectangle {
        id: searchField
        x: 18
        y: 16
        width: 260
        height: 42
        radius: 17
        color: Qt.alpha(panel.themeColors.surface, 0.66)
        border.color: Qt.alpha(panel.vivid(panel.themeColors.accent), search.activeFocus ? 0.63 : 0.22)

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Search emoji")
            visible: search.text.length === 0 && !search.inputMethodComposing
            color: panel.themeColors.muted
            font.pixelSize: 15
        }

        TextInput {
            id: search
            objectName: "search"
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            verticalAlignment: TextInput.AlignVCenter
            color: panel.themeColors.text
            selectionColor: panel.themeColors.accent
            selectedTextColor: panel.themeColors.onAccent
            font.pixelSize: 15
            maximumLength: 120
            clip: true
            focus: true
            Accessible.name: qsTr("Search emoji")
            onTextEdited: panel.updateResults()
            Keys.onShortcutOverride: event => {
                if (panel.pickerCopy(event))
                    event.accepted = true
            }
            Keys.onPressed: event => {
                if (panel.pickerCopy(event)) {
                    if (!event.isAutoRepeat)
                        panel.picker.choose(grid.currentIndex, true)
                } else if (event.key === Qt.Key_Escape) {
                    panel.picker.hide()
                } else if (event.key === Qt.Key_F2) {
                    panel.picker.tone = (panel.picker.tone + 1) % panel.toneColors.length
                } else if (event.modifiers === Qt.NoModifier &&
                           (event.key === Qt.Key_Left || event.key === Qt.Key_Right ||
                            event.key === Qt.Key_Up || event.key === Qt.Key_Down)) {
                    switch (event.key) {
                    case Qt.Key_Left: panel.moveSelection(-1); break
                    case Qt.Key_Right: panel.moveSelection(1); break
                    case Qt.Key_Up: panel.moveSelection(-panel.columns); break
                    case Qt.Key_Down: panel.moveSelection(panel.columns); break
                    }
                } else {
                    return
                }
                event.accepted = true
            }
            Keys.onReleased: event => {
                if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter)
                    return
                if (event.isAutoRepeat)
                    return
                if (event.modifiers === Qt.ShiftModifier)
                    panel.picker.addToSelection(grid.currentIndex)
                else if (event.modifiers === Qt.NoModifier || event.modifiers === Qt.KeypadModifier)
                    panel.picker.choose(grid.currentIndex, false)
                event.accepted = true
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 18
        anchors.verticalCenter: searchField.verticalCenter
        spacing: 4

        Repeater {
            model: panel.toneColors

            GlassButton {
                id: swatch
                required property int index
                required property string modelData
                readonly property bool selected: panel.picker.tone === index
                width: 25
                height: 30
                radius: 12
                fill: selected ? panel.themeColors.tertiaryContainer : panel.themeColors.raised
                rim: selected ? panel.themeColors.tertiary : panel.themeColors.outline
                opacityLevel: selected ? 0.83 : hovered ? 0.48 : 0.30
                highlighted: selected
                hovered: tonePointer.containsMouse
                pressed: tonePointer.pressed
                Accessible.role: Accessible.Button
                Accessible.name: panel.toneNames[index]
                Accessible.onPressAction: selectTone()

                function selectTone() {
                    panel.picker.tone = index
                    search.forceActiveFocus()
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 13
                    height: 13
                    radius: 7
                    color: swatch.modelData
                    border.color: Qt.alpha(panel.themeColors.text, 0.45)
                }

                MouseArea {
                    id: tonePointer
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: swatch.selectTone()
                }
            }
        }
    }

    GridView {
        id: grid
        objectName: "emojiGrid"
        anchors.horizontalCenter: parent.horizontalCenter
        y: 71
        width: panel.columns * cellWidth
        height: 8 * cellHeight
        cellWidth: 55
        cellHeight: 52
        model: panel.picker.emojis
        reuseItems: true
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        keyNavigationEnabled: false
        currentIndex: 0

        delegate: EmojiCell {}

        component EmojiCell: Item {
            id: cell
            required property int index
            required property string glyph
            required property string emojiName
            readonly property bool selected: GridView.isCurrentItem
            property bool zoomed: false
            width: grid.cellWidth
            height: grid.cellHeight
            z: zoomed ? 1 : 0
            Accessible.role: Accessible.Button
            Accessible.name: emojiName
            Accessible.onPressAction: panel.picker.choose(index, false)
            GridView.onPooled: {
                hoverDelay.stop()
                zoomed = false
            }

            GlassButton {
                anchors.fill: parent
                anchors.margins: 3
                radius: 16
                fill: cell.selected ? panel.themeColors.primaryContainer
                                    : cell.zoomed ? panel.themeColors.raisedHigh : panel.themeColors.raised
                rim: cell.selected ? panel.themeColors.accent : panel.themeColors.outline
                opacityLevel: cell.selected ? 0.83 : 0.63
                highlighted: cell.selected
                hovered: cell.zoomed
                pressed: pointer.pressed
                scale: pointer.pressed ? 0.96 : cell.zoomed ? 1.07 : 1
                Behavior on scale {
                    NumberAnimation { duration: 70; easing.type: Easing.OutQuad }
                }

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 3
                    radius: 13
                    color: "transparent"
                    border.color: cell.selected ? Qt.alpha(panel.themeColors.accent, 0.22) : "transparent"
                }

                Text {
                    anchors.centerIn: parent
                    text: cell.glyph
                    font.family: "Noto Color Emoji"
                    font.pixelSize: 27
                    renderType: Text.NativeRendering
                    color: cell.selected ? panel.themeColors.onPrimaryContainer : panel.themeColors.text
                }
            }

            Timer {
                id: hoverDelay
                interval: 70
                onTriggered: cell.zoomed = true
            }

            MouseArea {
                id: pointer
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onEntered: hoverDelay.start()
                onExited: {
                    hoverDelay.stop()
                    cell.zoomed = false
                }
                onClicked: mouse => {
                    grid.currentIndex = cell.index
                    if (mouse.modifiers & Qt.ShiftModifier)
                        panel.picker.addToSelection(cell.index)
                    else
                        panel.picker.choose(cell.index, false)
                }
            }
        }
    }

    Text {
        anchors.centerIn: grid
        visible: grid.count === 0
        text: search.text.length > 0 ? qsTr("No matching emoji") : qsTr("No emoji here yet")
        font.pixelSize: 15
        color: panel.themeColors.muted
    }

    Text {
        id: selectionLabel
        x: 20
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 14
        width: panel.picker.selectionCount > 0 ? 380 : 190
        elide: Text.ElideRight
        text: panel.picker.selectionCount > 0
              ? qsTr("%1/%2 queued · Enter inserts all").arg(panel.picker.selectionCount).arg(panel.maxSelection)
              : ((grid.currentItem as EmojiCell)?.emojiName ?? "")
        font.pixelSize: 12
        color: panel.picker.selectionCount > 0 ? panel.themeColors.tertiary : panel.themeColors.accent
    }

    Text {
        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.verticalCenter: selectionLabel.verticalCenter
        visible: panel.picker.selectionCount === 0
        text: qsTr("Shift+Enter Queue    Ctrl+C Copy    F2 Tone")
        color: panel.themeColors.muted
        font.pixelSize: 11
    }

    GlassButton {
        id: clearButton
        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.verticalCenter: selectionLabel.verticalCenter
        width: 58
        height: 24
        radius: 8
        visible: panel.picker.selectionCount > 0
        fill: panel.themeColors.tertiaryContainer
        rim: panel.themeColors.tertiary
        opacityLevel: 0.86
        highlighted: true
        hovered: clearPointer.containsMouse
        pressed: clearPointer.pressed
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Clear selection")
        Accessible.onPressAction: panel.picker.clearSelection()

        Text {
            anchors.centerIn: parent
            text: qsTr("Clear")
            color: panel.themeColors.onTertiaryContainer
            font.pixelSize: 12
        }

        MouseArea {
            id: clearPointer
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: panel.picker.clearSelection()
        }
    }
}
