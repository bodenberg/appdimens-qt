import QtQuick 2.12
import AppDimens 1.0

Item {
    id: slider
    property real from: 0
    property real to: 1
    property real value: 0
    width: parent ? parent.width : 100
    height: AppDimens.asdp(28)
    Rectangle { anchors.verticalCenter: parent.verticalCenter; width: parent.width; height: AppDimens.asdp(3); radius: height / 2; color: "#d1d5db" }
    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: AppDimens.asdp(16); height: width; radius: width / 2; color: "#1d4ed8"
        x: (slider.value - slider.from) / (slider.to - slider.from) * (slider.width - width)
    }
    MouseArea {
        anchors.fill: parent
        preventStealing: true
        function move(x) { slider.value = slider.from + Math.max(0, Math.min(1, x / width)) * (slider.to - slider.from) }
        onPressed: function(mouse) { move(mouse.x) }
        onPositionChanged: function(mouse) { move(mouse.x) }
    }
}
