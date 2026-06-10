import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: mainWindow
    visible: true
    width: 1280
    height: 720
    title: "简易监控系统"

    // 当前选中页索引
    property int currentPage: 0

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ============ 左侧边栏 ============
        Rectangle {
            color: "#1a1d23"
            Layout.preferredWidth: 200
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

                // ---------- Logo / 标题 ----------
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 56
                    color: "transparent"

                    Text {
                        text: "🌿 环境监控"
                        color: "#d6e2f0"
                        font.pixelSize: 16
                        font.bold: true
                        anchors.centerIn: parent
                    }
                }

                // ---------- 分割线 ----------
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: "#333842"
                    Layout.bottomMargin: 6
                }

                // ---------- 导航按钮 ----------
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    // 首页
                    NavButton {
                        id: btnHome
                        iconText: "📊"
                        label: "实时监控"
                        isActive: mainWindow.currentPage === 0
                        onClicked: mainWindow.currentPage = 0
                    }

                    // 视频
                    NavButton {
                        id: btnVideo
                        iconText: "📹"
                        label: "视频监控"
                        isActive: mainWindow.currentPage === 1
                        onClicked: mainWindow.currentPage = 1
                    }

                    // 设置
                    NavButton {
                        id: btnConfig
                        iconText: "⚙️"
                        label: "系统设置"
                        isActive: mainWindow.currentPage === 2
                        onClicked: mainWindow.currentPage = 2
                    }
                }

                Item { Layout.fillHeight: true }  // 弹簧，把按钮往上挤

                // ---------- 底部状态 ----------
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 40
                    color: "#1e2230"
                    radius: 8

                    Row {
                        spacing: 8
                        anchors.centerIn: parent

                        Rectangle {
                            width: 8
                            height: 8
                            radius: 4
                            color: backend.isConnected ? "#34d399" : "#f87171"
                            anchors.verticalCenter: parent.verticalCenter
                        }

                        Text {
                            text: backend.isConnected ? "已连接" : "未连接"
                            color: "#a9bbcf"
                            font.pixelSize: 12
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                }
            }
        }

        // ============ 右侧内容区 ============
        StackLayout {
            id: myLayout
            currentIndex: mainWindow.currentPage
            Layout.fillWidth: true
            Layout.fillHeight: true

            Loader { source: "pages/HomePage.qml" }
            Loader { source: "pages/VideoPage.qml" }
            Loader { source: "pages/ConfigPage.qml" }
        }
    }

    // ============ 导航按钮组件 ============
    component NavButton: Rectangle {
        id: btn
        property string iconText: ""
        property string label: ""
        property bool isActive: false

        signal clicked()

        Layout.fillWidth: true
        Layout.preferredHeight: 44
        radius: 8
        color: {
            if (isActive) return "#1e3a5f"
            if (mouseArea.containsMouse) return "#2a3040"
            return "transparent"
        }

        Behavior on color { ColorAnimation { duration: 150 } }

        Row {
            spacing: 10
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 12

            Text {
                text: iconText
                font.pixelSize: 18
                anchors.verticalCenter: parent.verticalCenter
            }

            Text {
                text: label
                color: isActive ? "#60a5fa" : "#cdd9eb"
                font.pixelSize: 14
                font.bold: isActive
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        // 选中时的左侧指示条
        Rectangle {
            visible: isActive
            width: 3
            height: parent.height * 0.6
            radius: 2
            color: "#60a5fa"
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 0
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            hoverEnabled: true
            onClicked: btn.clicked()
        }
    }
}
