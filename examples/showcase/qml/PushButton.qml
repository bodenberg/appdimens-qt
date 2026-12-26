import QtQuick 2.12
import AppDimens 1.0

Rectangle {
    property alias text: label.text
    signal clicked()
    width: label.implicitWidth + AppDimens.asdp(24)
    height: AppDimens.asdp(32)
    radius: AppDimens.asdp(8)
    color: mouse.pressed ? "#1e3a8a" : "#1d4ed8"
    Text { id: label; anchors.centerIn: parent; color: "white"; font.pixelSize: AppDimens.assp(13) }
    MouseArea { id: mouse; anchors.fill: parent; onClicked: parent.clicked() }
}
