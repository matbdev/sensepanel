import QtQuick
import QtQuick.Shapes
import "../theme"

Item {
    id: root
    property string name: "overview"
    property color color: Theme.text
    property int size: 20

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    function svgPathFor(iconName) {
        switch (iconName) {
        case "overview":
            return "M 3 12 A 9 9 0 0 1 21 12 M 7 12 A 5 5 0 0 1 17 12 M 12 12 L 12 12.1 M 4 18 L 20 18"
        case "lighting":
            return "M 12 3 A 5 5 0 0 1 16 11 L 15 15 L 9 15 L 8 11 A 5 5 0 0 1 12 3 Z M 9.5 18 L 14.5 18 M 10.5 21 L 13.5 21"
        case "triggers":
            return "M 5 17 L 5 9 C 5 6 7 5 10 5 L 15 5 L 15 11 L 11 11 L 11 17 Z M 15 8 L 19 8 M 15 14 L 19 17"
        case "audio":
            return "M 5 9 L 9 9 L 14 5 L 14 19 L 9 15 L 5 15 Z M 17 9 C 19 10.5 19 13.5 17 15 M 19.5 6.5 C 22.5 9.5 22.5 14.5 19.5 17.5"
        case "haptics":
            return "M 8 5 L 16 5 L 16 19 L 8 19 Z M 4 8 L 4 16 M 20 8 L 20 16 M 2 10 L 2 14 M 22 10 L 22 14"
        case "input":
            return "M 5 8 L 19 8 L 21 16 C 21 18 19 19 17 18 L 15 15 L 9 15 L 7 18 C 5 19 3 18 3 16 Z M 7 11 L 10 11 M 8.5 9.5 L 8.5 12.5 M 15.5 10.5 L 15.6 10.5 M 17.5 12 L 17.6 12"
        case "profiles":
            return "M 5 4 L 15 4 L 19 8 L 19 20 L 5 20 Z M 15 4 L 15 8 L 19 8 M 8 12 L 16 12 M 8 16 L 13 16"
        case "diagnostics":
            return "M 3 12 L 7 12 L 10 5 L 14 19 L 17 12 L 21 12"
        case "settings":
            return "M 12 8 A 4 4 0 1 0 12 16 A 4 4 0 1 0 12 8 Z M 12 3 L 12 5 M 12 19 L 12 21 M 3 12 L 5 12 M 19 12 L 21 12 M 5.6 5.6 L 7 7 M 17 17 L 18.4 18.4 M 18.4 5.6 L 17 7 M 7 17 L 5.6 18.4"
        case "refresh":
            return "M 20 12 A 8 8 0 1 1 17.5 6.2 M 20 4 L 20 9 L 15 9"
        case "theme":
            return "M 12 3 A 9 9 0 1 0 21 12 A 7 7 0 0 1 12 3 Z"
        case "bluetooth":
            return "M 7 7 L 17 17 L 12 21 L 12 3 L 17 7 L 7 17"
        case "usb":
            return "M 12 3 L 12 18 M 9 6 L 12 3 L 15 6 M 12 14 L 7 11 L 7 9 M 12 13 L 17 10 L 17 8 M 10 19 A 2 2 0 1 0 14 19"
        case "battery":
            return "M 3 7 L 18 7 L 18 17 L 3 17 Z M 21 10 L 21 14"
        case "bolt":
            return "M 13 2 L 5 13 L 11 13 L 10 22 L 19 11 L 13 11 Z"
        case "warning":
            return "M 12 3 L 21 19 L 3 19 Z M 12 9 L 12 13 M 12 16 L 12 16.5"
        case "check":
            return "M 5 12 L 10 17 L 19 7"
        case "power":
            return "M 12 3 L 12 12 M 7.5 6.5 A 7 7 0 1 0 16.5 6.5"
        case "info":
            return "M 12 3 A 9 9 0 1 0 12 21 A 9 9 0 1 0 12 3 Z M 12 11 L 12 16 M 12 8 L 12 8.2"
        default:
            return "M 5 12 L 19 12"
        }
    }

    Shape {
        anchors.fill: parent
        vendorExtensionsEnabled: false
        layer.enabled: true
        layer.samples: 4

        ShapePath {
            fillColor: "transparent"
            strokeColor: root.color
            strokeWidth: 1.8
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            scale: Qt.size(root.width / 24.0, root.height / 24.0)

            PathSvg {
                path: root.svgPathFor(root.name)
            }
        }
    }
}
