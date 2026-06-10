import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    color: "#eaf3ff"   // 跟参考项目一样的浅蓝色背景

    property int leftFontSize: 13
    property color primaryColor: "#2196F3"
    property color accentGreen: "#4CAF50"
    property color accentRed: "#F44336"
    property color inputBg: "#ffffff"

    ColumnLayout {
        anchors.centerIn: parent
        width: parent.width * 0.56
        spacing: 20

        // ================== 标题 ==================
        Text {
            text: "⚙️ 系统配置"
            color: "#333"
            font.pixelSize: 22
            font.bold: true
            Layout.alignment: Qt.AlignHCenter
        }

        // ================== 网络配置卡片 ==================
        Frame {
            Layout.fillWidth: true
            padding: 12
            background: Rectangle {
                color: Qt.lighter(primaryColor, 1.6)
                border.color: primaryColor
                border.width: 1
                radius: 12
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                // ---------- 标题栏 ----------
                Rectangle {
                    Layout.fillWidth: true
                    height: 36
                    radius: 8
                    color: primaryColor
                    border.color: Qt.darker(primaryColor, 1.2)

                    Text {
                        text: "🌐 网络配置"
                        color: "white"
                        font.pixelSize: 16
                        font.bold: true
                        anchors.centerIn: parent
                    }
                }

                // ---------- IP 地址 ----------
                ColumnLayout {
                    spacing: 4
                    Layout.fillWidth: true

                    Text {
                        text: "IP 地址"
                        color: "#333"
                        font.pixelSize: 13
                    }

                    TextField {
                        id: ipField
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        font.pixelSize: 14
                        color: "#000"
                        text: backend.ipAddress
                        background: Rectangle {
                            color: inputBg
                            border.color: primaryColor
                            border.width: 1
                            radius: 8
                        }
                    }
                }

                // ---------- 端口 ----------
                ColumnLayout {
                    spacing: 4
                    Layout.fillWidth: true

                    Text {
                        text: "端口"
                        color: "#333"
                        font.pixelSize: 13
                    }

                    TextField {
                        id: portField
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        font.pixelSize: 14
                        color: "#000"
                        text: backend.port
                        validator: IntValidator { bottom: 1; top: 65535 }
                        background: Rectangle {
                            color: inputBg
                            border.color: primaryColor
                            border.width: 1
                            radius: 8
                        }
                    }
                }

                // ---------- 连接按钮 ----------
                Rectangle {
                    Layout.preferredWidth: 92
                    Layout.preferredHeight: 36
                    Layout.alignment: Qt.AlignRight
                    Layout.topMargin: 6
                    radius: 8
                    color: primaryColor
                    border.color: Qt.darker(primaryColor, 1.3)

                    Text {
                        text: "重新连接"
                        color: "white"
                        font.pixelSize: 13
                        font.bold: true
                        anchors.centerIn: parent
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            backend.reconnectWithParams(ipField.text, parseInt(portField.text))
                        }
                    }
                }
            }
        }

        // ================== 底部提示 ==================
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 60
            radius: 12
            color: "#d0e6ff"
            border.color: "#a3cfff"
            border.width: 1
            opacity: 0.6

            Text {
                text: "修改 IP 和端口后点击「重新连接」即可生效\n新配置通过指数退避机制自动重连"
                color: "#3b6ea0"
                font.pixelSize: 12
                font.italic: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                anchors.centerIn: parent
            }
        }
    }
}
