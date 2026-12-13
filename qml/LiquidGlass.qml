pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: pane
    required property color surface
    required property color raised
    required property color outline
    required property color tint
    required property color tintContainer
    property real radius: 28
    property real dispersion: 3.2

    Loader {
        anchors.fill: parent
        sourceComponent: pane.GraphicsInfo.api === GraphicsInfo.Software ? fallback : lens
    }

    Component {
        id: lens

        ShaderEffect {
            readonly property real cornerRadius: pane.radius
            readonly property real dispersion: pane.dispersion
            readonly property real pixelSize: 1 / Math.max(1, pane.Screen.devicePixelRatio)
            readonly property vector2d panelSize: Qt.vector2d(width, height)
            readonly property color surfaceColor: pane.surface
            readonly property color raisedColor: pane.raised
            readonly property color tintColor: pane.tint
            readonly property color tintContainerColor: pane.tintContainer

            fragmentShader: "qrc:/shaders/liquid-glass.frag.qsb"
        }
    }

    Component {
        id: fallback

        Rectangle {
            radius: pane.radius
            border.color: Qt.alpha(pane.outline, 0.76)
            gradient: Gradient {
                GradientStop {
                    position: 0
                    color: Qt.alpha(Qt.tint(pane.surface, Qt.alpha(pane.tint, 0.30)), 0.59)
                }
                GradientStop {
                    position: 0.55
                    color: Qt.alpha(Qt.tint(pane.surface, Qt.alpha(pane.raised, 0.17)), 0.49)
                }
                GradientStop {
                    position: 1
                    color: Qt.alpha(Qt.tint(pane.surface, Qt.alpha(pane.tintContainer, 0.45)), 0.57)
                }
            }
        }
    }
}
