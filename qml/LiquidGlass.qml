pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: pane
    required property color surface
    required property color primary
    required property color secondary
    required property color tertiary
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
            readonly property color primaryColor: pane.primary
            readonly property color secondaryColor: pane.secondary
            readonly property color tertiaryColor: pane.tertiary

            fragmentShader: "qrc:/shaders/liquid-glass.frag.qsb"
        }
    }

    Component {
        id: fallback

        Rectangle {
            radius: pane.radius
            border.color: Qt.alpha(pane.primary, 0.76)
            gradient: Gradient {
                GradientStop {
                    position: 0
                    color: Qt.alpha(Qt.tint(pane.surface, Qt.alpha(pane.primary, 0.30)), 0.59)
                }
                GradientStop {
                    position: 0.55
                    color: Qt.alpha(Qt.tint(pane.surface, Qt.alpha(pane.secondary, 0.17)), 0.49)
                }
                GradientStop {
                    position: 1
                    color: Qt.alpha(Qt.tint(pane.surface, Qt.alpha(pane.tertiary, 0.30)), 0.57)
                }
            }
        }
    }
}
