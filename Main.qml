import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    visible: true  // 必须加这个，否则窗口是隐形的！
    width: 1280
    height: 720
    title: "简易监控系统"

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ============ 左侧边栏 ============
        Rectangle {
            color: "#252526" // 加个深色底色，区分边界

            // 在 Layout 里，必须用 Layout 专属的宽高属性
            Layout.preferredWidth: 200
            Layout.fillHeight: true // 让侧边栏一气贯通到底部

            // 用 Column 让按钮从上到下排队
            Column {
                anchors.fill: parent
                anchors.margins: 15
                spacing: 15 // 按钮之间的间距

                Button {
                    text: "首页 (Modbus)"
                    width: parent.width // 让按钮撑满 Column 的宽度
                    onClicked: myLayout.currentIndex = 0 // 核心联动！
                }
                Button {
                    text: "视频监控"
                    width: parent.width
                    onClicked: myLayout.currentIndex = 1
                }
                Button {
                    text: "系统设置"
                    width: parent.width
                    onClicked: myLayout.currentIndex = 2
                }
            }
        }

        // ============ 右侧 ============
        StackLayout {
            id: myLayout
            currentIndex: 0
            Layout.fillWidth: true
            Layout.fillHeight: true

            //按需加载,比直接包含pages更快,更节省内存
            Loader { source: "pages/HomePage.qml" }   // 索引 0
            Loader { source: "pages/VideoPage.qml" }  // 索引 1
            Loader { source: "pages/ConfigPage.qml" } // 索引 2
        }
    }
}
