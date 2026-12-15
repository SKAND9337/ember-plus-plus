pragma ComponentBehavior: Bound
import QtQuick
import EmojiPicker

Item {
    id: panel
    required property Picker picker

    readonly property var themeColors: picker.colors
    readonly property list<string> selectionGlyphs: picker.selectionGlyphs
    readonly property int minColumns: picker.minGridColumns
    readonly property int maxColumns: picker.maxGridColumns
    readonly property int columns: picker.gridColumns
    readonly property var toneColors: ["#ffcd60", "#f7dbbb", "#e4b285", "#bc8154", "#9b623d", "#65412c"]
    readonly property var toneNames: [
        qsTr("Default skin tone"), qsTr("Light skin tone"), qsTr("Medium-light skin tone"),
        qsTr("Medium skin tone"), qsTr("Medium-dark skin tone"), qsTr("Dark skin tone")
    ]

    width: 480
    height: 525

    // The compositor blurs the desktop behind this translucent surface.
    Rectangle {
        anchors.fill: parent
        radius: 28
        color: Qt.alpha(panel.themeColors.surface, 0.65)
        border.color: Qt.rgba(1, 1, 1, 0.15)
    }

    component GlassButton: Rectangle {
        id: face
        property real idleOpacity: 0.63
        property bool cursorHere: false
        property bool chosen: false
        property bool pointerHovered: false
        readonly property bool showHover: pointerHovered && !cursorHere && !chosen
        // A queued tile keeps its container under the keyboard focus ring.
        readonly property color fill: chosen ? panel.themeColors.primaryContainer
                                      : cursorHere ? panel.themeColors.secondaryContainer
                                      : showHover ? panel.themeColors.hover : panel.themeColors.raised
        readonly property color contentColor: chosen ? panel.themeColors.onPrimaryContainer
                                              : cursorHere ? panel.themeColors.onSecondaryContainer
                                              : showHover ? panel.themeColors.onHover : panel.themeColors.text
        readonly property real fillOpacity: cursorHere || chosen ? 0.83 : showHover ? 0.77 : idleOpacity

        border.width: cursorHere ? 2 : 1
        border.color: cursorHere ? panel.themeColors.secondary
                    : chosen ? panel.themeColors.accent
                    : Qt.alpha(panel.themeColors.outline, showHover ? 0.65 : 0.32)
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Qt.alpha(Qt.tint(face.fill, Qt.alpha(face.contentColor, 0.12)),
                                face.fillOpacity + 0.10)
            }
            GradientStop {
                position: 1
                color: Qt.alpha(face.fill, face.fillOpacity)
            }
        }
    }

    component ToneDot: Rectangle {
        width: 16
        height: width
        radius: width / 2
    }

    component EmojiSizeButton: GlassButton {
        id: sizeButton
        required property int sizeStep
        width: 30
        height: 26
        radius: 9
        enabled: sizeStep > 0 ? panel.columns > panel.minColumns : panel.columns < panel.maxColumns
        opacity: enabled ? 1 : 0.42
        pointerHovered: sizePointer.containsMouse
        Accessible.role: Accessible.Button
        Accessible.name: sizeStep > 0 ? qsTr("Larger emoji") : qsTr("Smaller emoji")
        Accessible.onPressAction: panel.resizeEmojiTiles(sizeStep)

        Text {
            anchors.centerIn: parent
            text: sizeButton.sizeStep > 0 ? "+" : "−"
            color: sizeButton.contentColor
            font.pixelSize: 18
            font.weight: Font.DemiBold
        }

        MouseArea {
            id: sizePointer
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: panel.resizeEmojiTiles(sizeButton.sizeStep)
        }
    }

    function updateResults() {
        picker.filter(search.text)
        grid.currentIndex = grid.count > 0 ? 0 : -1
        grid.positionViewAtBeginning()
    }

    function moveCursor(offset: int) {
        if (grid.count === 0)
            return
        if (Math.abs(offset) === columns)
            grid.currentIndex = Math.max(0, Math.min(grid.count - 1, grid.currentIndex + offset))
        else
            grid.currentIndex = (grid.currentIndex + offset + grid.count) % grid.count
        grid.positionViewAtIndex(grid.currentIndex, GridView.Contain)
    }

    function resizeEmojiTiles(step: int) {
        const next = Math.max(minColumns, Math.min(maxColumns, columns - step))
        if (next === columns)
            return
        grid.cancelFlick()
        picker.gridColumns = next
        grid.forceLayout()
        if (grid.currentIndex >= 0)
            grid.positionViewAtIndex(grid.currentIndex, GridView.Contain)
    }

    function pickerCopy(event: KeyEvent): bool {
        return event.key === Qt.Key_C && event.modifiers === Qt.ControlModifier
    }

    Connections {
        target: panel.picker
        function onOpening() {
            toneMenu.visible = false
            grid.hoveredCell = null
            search.clear()
            panel.updateResults()
            search.forceActiveFocus()
        }
    }

    Rectangle {
        id: logo
        x: 18
        y: 14
        width: 46
        height: width
        radius: 9
        color: panel.themeColors.raised
        border.color: Qt.alpha(panel.themeColors.outline, 0.45)

        Image {
            anchors.fill: parent
            anchors.margins: 3
            source: "qrc:/data/ember-plus-plus.png"
            sourceSize: Qt.size(Math.ceil(width * Screen.devicePixelRatio),
                                Math.ceil(height * Screen.devicePixelRatio))
            fillMode: Image.PreserveAspectFit
        }
    }

    Rectangle {
        id: searchField
        readonly property bool showHover: searchPointer.hovered && !search.activeFocus
        anchors.left: logo.right
        anchors.leftMargin: 10
        anchors.right: toneButton.left
        anchors.rightMargin: 10
        anchors.verticalCenter: logo.verticalCenter
        height: 42
        radius: 17
        color: showHover ? Qt.alpha(panel.themeColors.hover, 0.77) : Qt.alpha(panel.themeColors.surface, 0.66)
        border.width: search.activeFocus ? 2 : 1
        border.color: search.activeFocus ? panel.themeColors.secondary : Qt.alpha(panel.themeColors.outline, 0.32)

        HoverHandler { id: searchPointer }

        Text {
            anchors.left: search.left
            anchors.right: search.right
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Search emoji")
            visible: search.text.length === 0 && !search.inputMethodComposing
            color: searchField.showHover ? panel.themeColors.onHover : panel.themeColors.muted
            elide: Text.ElideRight
            font.pixelSize: 15
        }

        TextInput {
            id: search
            objectName: "search"
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: clearButton.visible ? clearButton.width + 14 : 12
            verticalAlignment: TextInput.AlignVCenter
            color: searchField.showHover ? panel.themeColors.onHover : panel.themeColors.text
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
                    if (!event.isAutoRepeat)
                        toneMenu.open()
                } else if (event.modifiers === Qt.NoModifier &&
                           (event.key === Qt.Key_Left || event.key === Qt.Key_Right ||
                            event.key === Qt.Key_Up || event.key === Qt.Key_Down)) {
                    switch (event.key) {
                    case Qt.Key_Left: panel.moveCursor(-1); break
                    case Qt.Key_Right: panel.moveCursor(1); break
                    case Qt.Key_Up: panel.moveCursor(-panel.columns); break
                    case Qt.Key_Down: panel.moveCursor(panel.columns); break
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

        GlassButton {
            id: clearButton
            anchors.right: parent.right
            anchors.rightMargin: 7
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(clearLabel.implicitWidth + 16, searchField.width / 2)
            height: 26
            radius: 9
            visible: panel.picker.selectionCount > 0
            pointerHovered: clearPointer.containsMouse
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Clear %n queued emoji", "", panel.picker.selectionCount)
            Accessible.onPressAction: panel.picker.clearSelection()

            Text {
                id: clearLabel
                anchors.centerIn: parent
                scale: clearPointer.pressed ? 0.96 : 1
                width: clearButton.width - 16
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                text: qsTr("%1 queued ×").arg(panel.picker.selectionCount)
                color: clearButton.contentColor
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

    GlassButton {
        id: toneButton
        anchors.right: parent.right
        anchors.rightMargin: 18
        anchors.verticalCenter: logo.verticalCenter
        width: 58
        height: searchField.height
        radius: 17
        pointerHovered: toneButtonPointer.containsMouse && !toneMenu.visible
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Skin tone: %1").arg(panel.toneNames[panel.picker.tone])
        Accessible.onPressAction: toneMenu.open()

        ToneDot {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            color: panel.toneColors[panel.picker.tone]
            border.color: Qt.alpha(toneButton.contentColor, 0.45)
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: 11
            anchors.verticalCenter: parent.verticalCenter
            text: toneMenu.visible ? "▴" : "▾"
            color: toneButton.contentColor
            font.pixelSize: 16
        }

        MouseArea {
            id: toneButtonPointer
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: toneMenu.open()
        }
    }

    MouseArea {
        anchors.fill: parent
        visible: toneMenu.visible
        z: 2
        onClicked: toneMenu.dismiss()
        onWheel: wheel => { wheel.accepted = true }
    }

    Rectangle {
        id: toneMenu
        property int cursorIndex: 0
        readonly property int padding: 8
        anchors.top: toneButton.bottom
        anchors.topMargin: 6
        anchors.right: toneButton.right
        width: toneOptions.implicitWidth + 2 * padding
        height: toneOptions.implicitHeight + 2 * padding
        radius: 16
        color: panel.themeColors.surface
        border.color: panel.themeColors.outline
        visible: false
        z: 3
        Accessible.role: Accessible.PopupMenu
        Accessible.name: qsTr("Skin tone")

        function open() {
            cursorIndex = panel.picker.tone
            visible = true
            forceActiveFocus()
        }

        function dismiss() {
            visible = false
            search.forceActiveFocus()
        }

        function select(index: int) {
            panel.picker.tone = index
            dismiss()
        }

        Keys.onPressed: event => {
            const count = panel.toneColors.length
            switch (event.key) {
            case Qt.Key_Left: cursorIndex = (cursorIndex - 1 + count) % count; break
            case Qt.Key_Right: cursorIndex = (cursorIndex + 1) % count; break
            case Qt.Key_Up: cursorIndex = (cursorIndex - toneOptions.columns + count) % count; break
            case Qt.Key_Down: cursorIndex = (cursorIndex + toneOptions.columns) % count; break
            case Qt.Key_Escape: dismiss(); break
            case Qt.Key_F2:
                if (!event.isAutoRepeat)
                    dismiss()
                break
            default:
                return
            }
            event.accepted = true
        }
        Keys.onReleased: event => {
            if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter && event.key !== Qt.Key_Space)
                return
            event.accepted = true
            if (!event.isAutoRepeat)
                select(cursorIndex)
        }

        Grid {
            id: toneOptions
            anchors.fill: parent
            anchors.margins: toneMenu.padding
            columns: 3
            spacing: 5

            Repeater {
                model: panel.toneColors

                GlassButton {
                    id: option
                    required property int index
                    required property string modelData
                    width: 58
                    height: 48
                    radius: 12
                    idleOpacity: 0.30
                    chosen: panel.picker.tone === index
                    cursorHere: toneMenu.activeFocus && toneMenu.cursorIndex === index
                    pointerHovered: optionPointer.containsMouse
                    Accessible.role: Accessible.MenuItem
                    Accessible.name: panel.toneNames[index]
                    Accessible.checkable: true
                    Accessible.checked: chosen
                    Accessible.onPressAction: toneMenu.select(index)

                    ToneDot {
                        anchors.centerIn: parent
                        width: 30
                        color: option.modelData
                        border.color: Qt.alpha(option.contentColor, 0.45)
                    }

                    MouseArea {
                        id: optionPointer
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: toneMenu.select(option.index)
                    }
                }
            }
        }
    }

    GridView {
        id: grid
        property EmojiCell hoveredCell: null
        readonly property real tileScale: cellWidth / 55
        objectName: "emojiGrid"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 71
        anchors.bottom: footerBar.top
        anchors.bottomMargin: 4
        width: panel.columns * cellWidth
        cellWidth: Math.floor((panel.width - 40) / panel.columns)
        cellHeight: Math.round(52 * tileScale)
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
            readonly property bool cursorHere: GridView.isCurrentItem && search.activeFocus
            property bool zoomed: false
            width: grid.cellWidth
            height: grid.cellHeight
            z: face.showHover && zoomed ? 1 : 0
            Accessible.role: Accessible.Button
            Accessible.name: emojiName
            Accessible.onPressAction: panel.picker.choose(index, false)
            GridView.onPooled: clearHover()

            function clearHover() {
                if (grid.hoveredCell === cell)
                    grid.hoveredCell = null
                hoverDelay.stop()
                zoomed = false
            }

            GlassButton {
                id: face
                // The software renderer does not antialias scaled rounded corners, so resize the tile.
                property real zoom: pointer.pressed ? 0.96 : showHover && cell.zoomed ? 1.07 : 1
                anchors.fill: parent
                anchors.margins: Math.round(3 * grid.tileScale - cell.width * (zoom - 1) / 2)
                radius: Math.round(16 * grid.tileScale)
                cursorHere: cell.cursorHere
                chosen: panel.selectionGlyphs.includes(cell.glyph)
                pointerHovered: pointer.containsMouse
                Behavior on zoom {
                    NumberAnimation { duration: 70; easing.type: Easing.OutQuad }
                }

                Text {
                    anchors.centerIn: parent
                    scale: face.zoom
                    text: cell.glyph
                    font.family: "Noto Color Emoji"
                    font.pixelSize: Math.round(27 * grid.tileScale)
                    renderType: Text.NativeRendering
                    color: face.contentColor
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
                onEntered: {
                    grid.hoveredCell = cell
                    hoverDelay.start()
                }
                onExited: cell.clearHover()
                onPositionChanged: {
                    if (containsMouse && grid.hoveredCell !== cell)
                        grid.hoveredCell = cell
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

    Item {
        id: footerBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 18
        anchors.rightMargin: 18
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 8
        height: 26

        EmojiSizeButton {
            id: smallerButton
            anchors.left: parent.left
            sizeStep: -1
        }

        EmojiSizeButton {
            id: largerButton
            anchors.right: parent.right
            sizeStep: 1
        }

        Row {
            id: captions
            readonly property string currentName: (grid.currentItem as EmojiCell)?.emojiName ?? ""
            readonly property string hoveredName: toneMenu.visible ? "" : (grid.hoveredCell?.emojiName ?? "")
            readonly property bool showBoth: currentName !== "" && hoveredName !== "" && hoveredName !== currentName
            readonly property real availableWidth: footerBar.width - smallerButton.width - largerButton.width - 2 * spacing
            readonly property real namesWidth: availableWidth - separator.implicitWidth - 2 * spacing
            anchors.centerIn: parent
            spacing: 8

            Text {
                id: currentLabel
                width: Math.min(implicitWidth, captions.showBoth
                                ? captions.namesWidth - Math.min(hoveredLabel.implicitWidth, captions.namesWidth / 2)
                                : captions.availableWidth)
                text: captions.currentName || captions.hoveredName
                elide: Text.ElideRight
                font.pixelSize: 13
                color: panel.themeColors.text
            }

            Text {
                id: separator
                visible: captions.showBoth
                text: "·"
                font.pixelSize: 13
                color: panel.themeColors.muted
            }

            Text {
                id: hoveredLabel
                visible: captions.showBoth
                width: visible ? Math.min(implicitWidth, captions.namesWidth - currentLabel.width) : 0
                text: captions.hoveredName
                elide: Text.ElideRight
                font.pixelSize: 13
                color: panel.themeColors.muted
            }
        }
    }
}
