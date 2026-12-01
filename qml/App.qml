import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: root
    width: 1180
    height: 780
    minimumWidth: 850
    minimumHeight: 580
    visible: true
    title: qsTr("SensePanel")
    color: "#171A20"

    Label {
        anchors.centerIn: parent
        text: qsTr("SensePanel foundation")
        color: "#F4F4F1"
    }
}
