import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    color: "#111827" // 整体背景

    function getSensorValue(sensorName){
        if(sensorName === "温度") return backend.temperature.toFixed(1);
        if(sensorName === "湿度") return backend.humidity.toFixed(1);
        if(sensorName === "光照") return backend.illumination.toFixed(1);
        if(sensorName === "土壤湿度") return backend.soilhumidity.toFixed(1);
        if(sensorName === "有害气体") return backend.gas.toFixed(1);
        if(sensorName === "雨滴") return backend.raindrop.toFixed(1);
        return 0.0;
    }

    // 整个大屏幕分为左右两半
    RowLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 20

        // ================= 左半边面板 =================
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: parent.width * 0.55 // 占据 55% 的宽度
            color: "#1a2232" // 区分一下底色
            radius: 10

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 20

                // 1. 顶部植物图片 (占位)
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 300 // 给图片留出固定高度
                    color: "#22303f"
                    radius: 8
                    Label { text: "这里放植物图片"; color: "#555"; anchors.centerIn: parent }
                }

                // 2. 中间的九宫格
                GridLayout {
                    Layout.alignment: Qt.AlignHCenter
                    columns: 3
                    rowSpacing: 30
                    columnSpacing: 50

                    Repeater {
                        model: [
                            { name: "温度", unit: "℃", icon: "🌡️" },
                            { name: "湿度", unit: "%",  icon: "💧" },
                            { name: "光照", unit: "lx", icon: "☀️" },
                            { name: "土壤湿度", unit: "%", icon: "🌱" },
                            { name: "有害气体", unit: "%", icon: "☢️" },
                            { name: "雨滴", unit: "%",  icon: "🌧️" }
                        ]
                        delegate: Column {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 8
                            Text {
                                text: modelData.icon;
                                font.pixelSize: 32;
                                anchors.horizontalCenter: parent.horizontalCenter
                            }

                            Label {
                                text: modelData.name + ":" + getSensorValue(modelData.name) + " " + modelData.unit
                                color: "#cdd9eb"
                                font.pixelSize: 16
                                anchors.horizontalCenter: parent.horizontalCenter
                            }

                        }
                    }
                }

                Item { Layout.fillHeight: true } // 弹簧：把下面的控制条往下挤

                // 3. 底部的光强控制条
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 15
                    Label { text: "光强控制"; color: "#a9bbcf"; font.pixelSize: 16 }

                    Slider {
                        id: lightSlider
                        Layout.fillWidth: true
                        from: 0
                        to: 100

                        // 1. 定义一个标志位，记录是否已经完成过初始同步
                        property bool hasInitialized: false

                        // 2. 监听后台真实光照数据的变化
                        Connections {
                            target: backend
                            function onIlluminationChanged() {
                                // 只有在还没初始化过的时候，才把底层的数据赋给滑块
                                if (!lightSlider.hasInitialized) {
                                    lightSlider.value = backend.illumination
                                    lightSlider.hasInitialized = true // 标记为已初始化，以后再也不管了！
                                    //console.log("✅ 滑块初次加载，已对齐当前光照强度: ", backend.illumination)
                                }
                            }
                        }

                        // 3. 🚨 绝对防抖下发机制（坚决抵制 onMoved！）
                        onPressedChanged: {
                            if (!pressed) {
                                // 用户松开鼠标的那一瞬间，才会发送唯一的一条指令！
                                backend.progressbar = Math.round(value)
                                //console.log("📝 触发光强控制下发:", Math.round(value))
                            }
                        }
                    }
                }
            }
        }

        // ================= 右半边面板 (留给折线图) =================
        Rectangle {
            Layout.fillHeight: true
            Layout.fillWidth: true // 占据剩下 45% 的宽度
            color: "#1a2232"
            radius: 10

            Label {
                text: "📈 这里是预留给折线图的位置\n（等 C++ 数据通了再画）"
                color: "#555"
                font.pixelSize: 18
                horizontalAlignment: Text.AlignHCenter
                anchors.centerIn: parent
            }
        }
    }
}
