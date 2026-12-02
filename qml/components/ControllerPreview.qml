import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

ColumnLayout {
    id: root
    property bool lightbarEnabled: true
    property int red: 0
    property int green: 112
    property int blue: 255
    property int brightness: 220
    property int playerLedBrightness: 0
    property var playerLedBits: [false, false, true, false, false]
    property string highlightTrigger: "" // "" | "left" | "right" | "both"
    property var activeButtons: ({})
    property double leftX: 0.0
    property double leftY: 0.0
    property double rightX: 0.0
    property double rightY: 0.0
    property double l2Progress: 0.0
    property double r2Progress: 0.0
    property string caption: qsTr("Prévia local (desejado — não confirmado pelo hardware)")

    spacing: 8

    onLightbarEnabledChanged: canvas.requestPaint()
    onRedChanged: canvas.requestPaint()
    onGreenChanged: canvas.requestPaint()
    onBlueChanged: canvas.requestPaint()
    onBrightnessChanged: canvas.requestPaint()
    onPlayerLedBrightnessChanged: canvas.requestPaint()
    onPlayerLedBitsChanged: canvas.requestPaint()
    onHighlightTriggerChanged: canvas.requestPaint()
    onActiveButtonsChanged: canvas.requestPaint()
    onLeftXChanged: canvas.requestPaint()
    onLeftYChanged: canvas.requestPaint()
    onRightXChanged: canvas.requestPaint()
    onRightYChanged: canvas.requestPaint()
    onL2ProgressChanged: canvas.requestPaint()
    onR2ProgressChanged: canvas.requestPaint()

    Connections {
        target: Theme
        function onDarkChanged() { canvas.requestPaint() }
        function onHighContrastChanged() { canvas.requestPaint() }
    }

    Item {
        Layout.fillWidth: true
        Layout.preferredHeight: 220

        Canvas {
            id: canvas
            anchors.centerIn: parent
            width: Math.min(parent.width, 380)
            height: Math.min(parent.height, 220)

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                // Original, resolution-independent vector construction based on the
                // front-view proportions of the standard midnight-black DualSense.
                // No photo, texture bitmap or remote asset is embedded.
                const sc = Math.min(width / 420, height / 282)
                ctx.translate((width - 420 * sc) / 2, (height - 282 * sc) / 2)
                ctx.scale(sc, sc)
                const btn = root.activeButtons || {}
                const accent = Theme.accent.toString()
                const tau = Math.PI * 2
                function linear(x1, y1, x2, y2, stops) {
                    const g = ctx.createLinearGradient(x1, y1, x2, y2)
                    for (let i = 0; i < stops.length; ++i) g.addColorStop(stops[i][0], stops[i][1])
                    return g
                }
                function radial(x, y, r, stops) {
                    const g = ctx.createRadialGradient(x - r * .25, y - r * .25, 1, x, y, r)
                    for (let i = 0; i < stops.length; ++i) g.addColorStop(stops[i][0], stops[i][1])
                    return g
                }
                function finish(fill, stroke, line) {
                    if (fill) { ctx.fillStyle = fill; ctx.fill() }
                    if (stroke) { ctx.strokeStyle = stroke; ctx.lineWidth = line || 1; ctx.stroke() }
                }
                function ellipse(x, y, rx, ry, fill, stroke, line) {
                    ctx.save()
                    ctx.translate(x,y); ctx.scale(rx,ry)
                    ctx.beginPath(); ctx.arc(0,0,1,0,tau)
                    if (fill) { ctx.fillStyle = fill; ctx.fill() }
                    ctx.restore()
                    // Stroke circles in unscaled coordinates for crisp outlines.
                    if (stroke) {
                        ctx.save(); ctx.translate(x,y); ctx.scale(1,ry/rx)
                        ctx.beginPath(); ctx.arc(0,0,rx,0,tau)
                        ctx.strokeStyle=stroke;ctx.lineWidth=line||1;ctx.stroke();ctx.restore()
                    }
                }
                function pill(x,y,w,h,r,fill,stroke,line) {
                    ctx.beginPath();ctx.roundedRect(x,y,w,h,r,r);finish(fill,stroke,line)
                }
                function polygon(points,fill,stroke,line) {
                    ctx.beginPath();ctx.moveTo(points[0][0],points[0][1])
                    for(let i=1;i<points.length;++i)ctx.lineTo(points[i][0],points[i][1])
                    ctx.closePath();finish(fill,stroke,line)
                }
                function line(points,color,weight) {
                    ctx.beginPath();ctx.moveTo(points[0][0],points[0][1])
                    for(let i=1;i<points.length;++i)ctx.lineTo(points[i][0],points[i][1])
                    ctx.strokeStyle=color;ctx.lineWidth=weight;ctx.lineCap="round";ctx.lineJoin="round";ctx.stroke()
                }
                // Subtle contact shadow, also legible on a light theme.
                ellipse(76,265,45,9,Theme.dark?"rgba(0,0,0,.28)":"rgba(0,0,0,.10)")
                ellipse(344,265,45,9,Theme.dark?"rgba(0,0,0,.28)":"rgba(0,0,0,.10)")
                // Separate L2/R2 caps visible above the shoulder shoulders.
                function shoulder(right) {
                    ctx.save()
                    if(right){ctx.translate(420,0);ctx.scale(-1,1)}
                    const selected = root.highlightTrigger === "both" || root.highlightTrigger === (right?"right":"left")
                    const pressed = right?root.r2Progress:root.l2Progress
                    ctx.beginPath();ctx.moveTo(51,32);ctx.lineTo(53,19)
                    ctx.bezierCurveTo(64,10,91,5,103,9);ctx.lineTo(107,30);ctx.closePath()
                    finish(linear(0,8,0,36,[[0,"#454b51"],[.22,"#20252b"],[1,"#090b0e"]]), selected||pressed>.02?accent:"#0b0d10",selected?2:1.2)
                    line([[57,19],[74,13],[98,11]],"#62696e",1.2)
                    if(pressed>.02)pill(56,23,Math.max(2,47*pressed),4,2,accent)
                    ctx.restore()
                }
                shoulder(false);shoulder(true)
                // Symmetrical, elongated tapered grips and high, broad shoulders.
                ctx.beginPath()
                ctx.moveTo(119,19);ctx.bezierCurveTo(154,14,177,13,210,14)
                ctx.bezierCurveTo(243,13,266,14,301,19)
                ctx.bezierCurveTo(326,21,347,26,363,30)
                ctx.bezierCurveTo(382,57,397,103,407,149)
                ctx.bezierCurveTo(419,205,410,247,389,262)
                ctx.bezierCurveTo(378,270,361,269,350,264)
                ctx.bezierCurveTo(337,247,326,217,313,195)
                ctx.bezierCurveTo(304,180,292,178,276,180)
                ctx.bezierCurveTo(251,183,169,183,144,180)
                ctx.bezierCurveTo(128,178,116,180,107,195)
                ctx.bezierCurveTo(94,217,83,247,70,264)
                ctx.bezierCurveTo(59,269,42,270,31,262)
                ctx.bezierCurveTo(10,247,1,205,13,149)
                ctx.bezierCurveTo(23,103,38,57,57,30)
                ctx.bezierCurveTo(73,26,94,21,119,19);ctx.closePath()
                finish(linear(0,18,0,268,[[0,"#45494e"],[.15,"#2b2e33"],[.52,"#17191d"],[1,"#07090c"]]),Theme.dark?"#59616b":"#090b0e",1.3)
                // Distinct matte central lower chassis, following the grip seams.
                ctx.beginPath();ctx.moveTo(130,27);ctx.lineTo(290,27)
                ctx.bezierCurveTo(287,72,286,94,301,118)
                ctx.bezierCurveTo(326,159,344,212,362,265)
                ctx.lineTo(350,264);ctx.bezierCurveTo(337,247,326,217,313,195)
                ctx.bezierCurveTo(304,180,292,178,276,180)
                ctx.bezierCurveTo(251,183,169,183,144,180)
                ctx.bezierCurveTo(128,178,116,180,107,195)
                ctx.bezierCurveTo(94,217,83,247,70,264)
                ctx.lineTo(58,265);ctx.bezierCurveTo(76,212,94,159,119,118)
                ctx.bezierCurveTo(134,94,133,72,130,27);ctx.closePath()
                finish(linear(0,85,0,266,[[0,"#10151c"],[.48,"#252e38"],[1,"#111820"]]),"#101318",1.2)
                // Left and right shoulder seams, subtle rim lighting.
                for(let i=0;i<2;++i){
                    ctx.save();if(i){ctx.translate(420,0);ctx.scale(-1,1)}
                    ctx.beginPath();ctx.moveTo(59,31);ctx.bezierCurveTo(38,69,22,125,17,166)
                    ctx.bezierCurveTo(12,208,20,238,35,252)
                    ctx.strokeStyle="rgba(160,169,180,.16)";ctx.lineWidth=2;ctx.stroke()
                    if(i?btn.r1:btn.l1)line([[60,29],[102,20],[124,20]],accent,3)
                    ctx.restore()
                }
                // Realistic broad trapezoidal touch surface with rounded lower corners.
                ctx.beginPath();ctx.moveTo(133,19);ctx.bezierCurveTo(169,12,251,12,287,19)
                ctx.bezierCurveTo(299,20,296,33,294,47);ctx.lineTo(284,99)
                ctx.bezierCurveTo(282,112,273,119,260,119);ctx.lineTo(160,119)
                ctx.bezierCurveTo(147,119,138,112,136,99);ctx.lineTo(126,47)
                ctx.bezierCurveTo(124,33,121,20,133,19);ctx.closePath()
                finish(btn.touchpadClick?"#243e61":linear(0,17,0,119,[[0,"#40454b"],[.12,"#292d31"],[1,"#1a1e22"]]),btn.touchpadClick?accent:"#0c0f13",1.5)
                // Light rails follow the sides of the touchpad. The user-selected
                // color is represented without substituting zero channels.
                const level = root.lightbarEnabled ? Math.max(0,Math.min(1,root.brightness/255)) : 0
                const rr=Math.round(root.red*level), gg=Math.round(root.green*level), bb=Math.round(root.blue*level)
                const lit = level>0 && rr+gg+bb>0
                const light = lit ? "rgb("+rr+","+gg+","+bb+")" : "#333840"
                for(let i=0;i<2;++i){
                    ctx.save();if(i){ctx.translate(420,0);ctx.scale(-1,1)}
                    ctx.beginPath();ctx.moveTo(126,24);ctx.bezierCurveTo(121,29,125,43,128,57)
                    ctx.lineTo(136,99);ctx.bezierCurveTo(138,110,145,116,153,118)
                    ctx.strokeStyle=lit?"rgba("+rr+","+gg+","+bb+",.26)":"#181d23";ctx.lineWidth=7;ctx.stroke()
                    ctx.strokeStyle=light;ctx.lineWidth=3.4;ctx.stroke()
                    ctx.restore()
                }
                // Thin five-position white player indicator immediately below pad.
                const bits=root.playerLedBits||[]
                const ledScale=[1,.62,.30][Math.max(0,Math.min(2,root.playerLedBrightness))]
                for(let i=0;i<5;++i){
                    pill(193+i*7,123,5,2.6,1.3,bits[i]?"rgba(244,244,255,"+ledScale+")":"#343a42")
                }
                // Speaker perforations: two rows, not the player indicators.
                for(let row=0;row<2;++row){
                    const count=row===0?5:4
                    for(let i=0;i<count;++i)ellipse(210+(i-(count-1)/2)*7,132+row*6,2.2,2.2,"#080b0f")
                }
                // Create and Options keys flanking the touchpad.
                function smallKey(right,active){
                    ctx.save();if(right){ctx.translate(420,0);ctx.scale(-1,1)}
                    ctx.translate(115,45);ctx.rotate(-.17)
                    pill(-5,-10,10,19,5,active?accent:linear(0,-10,0,10,[[0,"#3f4449"],[1,"#181c20"]]),active?accent:"#0a0d10",1)
                    if(right){
                        for(let i=0;i<3;++i)line([[-3,-16+i*2.5],[3,-16+i*2.5]],"#8d959e",.8)
                    }else{
                        line([[0,-16],[0,-20]],"#8d959e",.8);line([[-3,-16],[-5,-19]],"#8d959e",.8);line([[3,-16],[5,-19]],"#8d959e",.8)
                    }
                    ctx.restore()
                }
                smallKey(false,!!btn.create);smallKey(true,!!btn.options)
                // Four independent sculpted directional keys.
                function dpad(angle,active){
                    ctx.save();ctx.translate(85,91);ctx.rotate(angle)
                    ctx.beginPath();ctx.moveTo(-10,-30);ctx.quadraticCurveTo(0,-34,10,-30)
                    ctx.quadraticCurveTo(13,-23,10,-14);ctx.lineTo(0,-5);ctx.lineTo(-10,-14)
                    ctx.quadraticCurveTo(-13,-23,-10,-30);ctx.closePath()
                    finish(active?accent:linear(0,-32,0,-6,[[0,"#454a50"],[.2,"#202328"],[1,"#111417"]]),"#06080a",1.5)
                    polygon([[-3,-22],[0,-26],[3,-22]],active?"#fff":"#a8adb3")
                    ctx.restore()
                }
                dpad(0,!!btn.dpadUp);dpad(Math.PI/2,!!btn.dpadRight);dpad(Math.PI,!!btn.dpadDown);dpad(-Math.PI/2,!!btn.dpadLeft)
                // Face buttons with authentic triangle, circle, cross and square legends.
                function face(x,y,symbol,active){
                    ctx.beginPath();ctx.arc(x,y,13.1,0,tau)
                    finish(active?accent:radial(x,y,13.1,[[0,"#383c42"],[.65,"#202327"],[1,"#080b0e"]]),"#080a0d",1.2)
                    ctx.beginPath();ctx.arc(x,y,10.3,0,tau);finish(null,active?"#a8d0ff":"#565b61",.75)
                    const ink=active?"#fff":"#aeb3b9"
                    if(symbol==="triangle")polygon([[x,y-7],[x-7,y+6],[x+7,y+6]],null,ink,1.5)
                    if(symbol==="circle"){ctx.beginPath();ctx.arc(x,y,7.2,0,tau);finish(null,ink,1.5)}
                    if(symbol==="cross"){line([[x-6,y-6],[x+6,y+6]],ink,1.6);line([[x-6,y+6],[x+6,y-6]],ink,1.6)}
                    if(symbol==="square")polygon([[x-6,y-6],[x+6,y-6],[x+6,y+6],[x-6,y+6]],null,ink,1.5)
                }
                face(335,62,"triangle",!!btn.north);face(365,91,"circle",!!btn.east)
                face(335,120,"cross",!!btn.south);face(305,91,"square",!!btn.west)
                // Twin thumbsticks, concave caps and finely ribbed outer rims.
                function stick(x,y,dx,dy,active){
                    ctx.beginPath();ctx.arc(x,y,28,0,tau);finish(radial(x,y,28,[[0,"#252e38"],[.68,"#171e26"],[1,"#0c1117"]]),"#0e131a",1.1)
                    const ox=x+Math.max(-1,Math.min(1,dx))*4,oy=y+Math.max(-1,Math.min(1,dy))*4
                    ctx.beginPath();ctx.arc(ox,oy,23,0,tau);finish(active?"#315987":radial(ox,oy,23,[[0,"#424b56"],[.67,"#333b47"],[1,"#10151b"]]),active?accent:"#090d12",1.3)
                    for(let i=0;i<48;++i){
                        const a=i*tau/48;line([[ox+20*Math.cos(a),oy+20*Math.sin(a)],[ox+22*Math.cos(a),oy+22*Math.sin(a)]],"rgba(140,153,170,.24)",.6)
                    }
                    ctx.beginPath();ctx.arc(ox,oy,17.5,0,tau);finish(radial(ox,oy,17.5,[[0,"#252c35"],[.78,"#303946"],[1,"#414a56"]]),"#29313b",.7)
                }
                stick(145,154,root.leftX,root.leftY,!!btn.l3);stick(275,154,root.rightX,root.rightY,!!btn.r3)
                // Sculpted center PS/home key, microphone mute key and icon.
                ellipse(210,151,14,10,btn.ps?accent:"#141a21","#080b0e",1)
                // Small geometric PS mark drawn as paths, not a raster/logo asset.
                ctx.beginPath();ctx.moveTo(208,141);ctx.lineTo(208,157);ctx.lineTo(211,158);ctx.lineTo(211,146)
                ctx.bezierCurveTo(215,146,215,150,213,151);ctx.lineTo(216,152);ctx.bezierCurveTo(220,149,217,144,208,141);ctx.closePath()
                finish(btn.ps?"#fff":"#59626d","#090c11",.55)
                ctx.beginPath();ctx.moveTo(207,151);ctx.bezierCurveTo(197,151,195,156,201,157);ctx.lineTo(208,157);ctx.lineTo(208,155);ctx.lineTo(204,155)
                ctx.bezierCurveTo(200,155,203,153,207,153);ctx.closePath();finish(btn.ps?"#fff":"#59626d")
                ctx.beginPath();ctx.moveTo(212,155);ctx.bezierCurveTo(219,153,222,155,217,157);ctx.lineTo(211,159);ctx.lineTo(211,157);ctx.lineTo(216,156);ctx.closePath();finish(btn.ps?"#fff":"#59626d")
                pill(200,169,20,5.5,3,btn.mute?"#e6a14f":"#303944","#0a0d12",.8)
                line([[208,177],[212,177]],"#65717e",.7)
                line([[210,177],[210,180]],"#65717e",.7)
                if(Theme.highContrast){ctx.beginPath();ctx.arc(210,151,14,0,tau);finish(null,accent,.7)}

            }
        }
    }

    Label {
        Layout.alignment: Qt.AlignHCenter
        text: root.caption
        font.pixelSize: Theme.fontSmall
        color: Theme.textMuted
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}
