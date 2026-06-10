import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtCharts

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

                        property bool hasInitialized: false

                        Connections {
                            target: backend
                            function onIlluminationChanged() {
                                if (!lightSlider.hasInitialized) {
                                    lightSlider.value = backend.illumination
                                    lightSlider.hasInitialized = true
                                }
                            }
                        }

                        onPressedChanged: {
                            if (!pressed) {
                                backend.progressbar = Math.round(value)
                            }
                        }
                    }
                }
            }
        }

        // ================= 右半边面板（折线图） =================
        Rectangle {
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: "#111827"
            radius: 10

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 10

                // ---------- 图表 1：环境监控（温度 / 湿度 / 光照） ----------
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: parent.height * 0.5
                    color: "#1a2232"
                    radius: 8
                    border.color: "#32405a"
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 2

                        // 标题 + 图例
                        Row {
                            spacing: 12
                            width: parent.width
                            Text {
                                text: "📊 环境监控"
                                color: "#d6e2f0"
                                font.pixelSize: 13
                                font.bold: true
                            }
                            Row { spacing: 3; Rectangle { width: 8; height: 8; radius: 4; color: "#f87171"; anchors.verticalCenter: parent.verticalCenter } Text { text: "温度"; color: "#cdd9eb"; font.pixelSize: 10 } }
                            Row { spacing: 3; Rectangle { width: 8; height: 8; radius: 4; color: "#60a5fa"; anchors.verticalCenter: parent.verticalCenter } Text { text: "湿度"; color: "#cdd9eb"; font.pixelSize: 10 } }
                            Row { spacing: 3; Rectangle { width: 8; height: 8; radius: 4; color: "#facc15"; anchors.verticalCenter: parent.verticalCenter } Text { text: "光强÷10"; color: "#cdd9eb"; font.pixelSize: 10 } }
                        }

                        ChartView {
                            id: chartEnv
                            anchors.left: parent.left
                            anchors.right: parent.right
                            height: parent.height - 26
                            antialiasing: true
                            backgroundColor: "transparent"
                            legend.visible: false
                            plotAreaColor: "#12202b"

                            DateTimeAxis {
                                id: xEnv
                                format: "hh:mm:ss"
                                labelsColor: "#a9bbcf"
                                gridVisible: false
                                lineVisible: false
                                labelsFont.pixelSize: 9
                            }
                            ValueAxis {
                                id: yEnv
                                min: 0
                                max: 100
                                labelsColor: "#a9bbcf"
                                gridLineColor: "#2b3b4a"
                                labelsFont.pixelSize: 9
                            }

                            LineSeries { id: tempLine;  axisX: xEnv; axisY: yEnv; color: "#f87171"; width: 2; pointsVisible: true }
                            LineSeries { id: humLine;   axisX: xEnv; axisY: yEnv; color: "#60a5fa"; width: 2; pointsVisible: true }
                            LineSeries { id: lightLine; axisX: xEnv; axisY: yEnv; color: "#facc15"; width: 2; pointsVisible: true }
                        }
                    }
                }

                // ---------- 图表 2：土壤/气体监控（土壤湿度 / 有害气体 / 雨滴） ----------
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: parent.height * 0.5
                    color: "#1a2232"
                    radius: 8
                    border.color: "#32405a"
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 2

                        // 标题 + 图例
                        Row {
                            spacing: 12
                            width: parent.width
                            Text {
                                text: "📊 土壤 / 气体监控"
                                color: "#d6e2f0"
                                font.pixelSize: 13
                                font.bold: true
                            }
                            Row { spacing: 3; Rectangle { width: 8; height: 8; radius: 4; color: "#34d399"; anchors.verticalCenter: parent.verticalCenter } Text { text: "土壤湿度"; color: "#cdd9eb"; font.pixelSize: 10 } }
                            Row { spacing: 3; Rectangle { width: 8; height: 8; radius: 4; color: "#fb7185"; anchors.verticalCenter: parent.verticalCenter } Text { text: "有害气体"; color: "#cdd9eb"; font.pixelSize: 10 } }
                            Row { spacing: 3; Rectangle { width: 8; height: 8; radius: 4; color: "#93c5fd"; anchors.verticalCenter: parent.verticalCenter } Text { text: "雨滴";   color: "#cdd9eb"; font.pixelSize: 10 } }
                        }

                        ChartView {
                            id: chartSoil
                            anchors.left: parent.left
                            anchors.right: parent.right
                            height: parent.height - 26
                            antialiasing: true
                            backgroundColor: "transparent"
                            legend.visible: false
                            plotAreaColor: "#12202b"

                            DateTimeAxis {
                                id: xSoil
                                format: "hh:mm:ss"
                                labelsColor: "#a9bbcf"
                                gridVisible: false
                                lineVisible: false
                                labelsFont.pixelSize: 9
                            }
                            ValueAxis {
                                id: ySoil
                                min: 0
                                max: 100
                                labelsColor: "#a9bbcf"
                                gridLineColor: "#2b3b4a"
                                labelsFont.pixelSize: 9
                            }

                            LineSeries { id: soilLine;  axisX: xSoil; axisY: ySoil; color: "#34d399"; width: 2; pointsVisible: true }
                            LineSeries { id: gasLine;   axisX: xSoil; axisY: ySoil; color: "#fb7185"; width: 2; pointsVisible: true }
                            LineSeries { id: rainLine;  axisX: xSoil; axisY: ySoil; color: "#93c5fd"; width: 2; pointsVisible: true }
                        }
                    }
                }
            }
        }

        // 接收 C++ 推送的图表数据点，分发到六条折线
        Connections {
            target: backend
            function onChartPointReady(name, value, timestamp) {
                console.log("chartPointReady:", name, value, new Date(timestamp))
                var isEnv = (name === "温度" || name === "湿度" || name === "光照")
                var isSoil = (name === "土壤湿度" || name === "有害气体" || name === "雨滴")

                if (name === "温度") {
                    tempLine.append(timestamp, value)
                    if (tempLine.count > 50) tempLine.remove(0)
                } else if (name === "湿度") {
                    humLine.append(timestamp, value)
                    if (humLine.count > 50) humLine.remove(0)
                } else if (name === "光照") {
                    lightLine.append(timestamp, value / 10)
                    if (lightLine.count > 50) lightLine.remove(0)
                } else if (name === "土壤湿度") {
                    soilLine.append(timestamp, value)
                    if (soilLine.count > 50) soilLine.remove(0)
                } else if (name === "有害气体") {
                    gasLine.append(timestamp, value)
                    if (gasLine.count > 50) gasLine.remove(0)
                } else if (name === "雨滴") {
                    rainLine.append(timestamp, value)
                    if (rainLine.count > 50) rainLine.remove(0)
                }

                // 动态调整 X 轴范围：以最新时间戳为右边界，向左推 3 分钟窗口
                if (isEnv) {
                    xEnv.max = new Date(timestamp)
                    xEnv.min = new Date(timestamp - 180000)
                }
                if (isSoil) {
                    xSoil.max = new Date(timestamp)
                    xSoil.min = new Date(timestamp - 180000)
                }
            }
        }
    }
}
