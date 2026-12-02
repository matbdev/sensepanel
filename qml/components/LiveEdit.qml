import QtQuick

QtObject {
    id: root
    required property var controller
    property int interval: 180
    property var pendingAction: null
    property string targetId: ""
    property var targetEpoch: null
    property bool targetDemo: false
    readonly property bool pending: timer.running
    readonly property bool writable: !!controller.selectedDevice.canWrite && !controller.cliReadOnlyFallback && !controller.profileApplyRunning
    signal dispatched()

    function cancel() {
        timer.stop()
        pendingAction = null
    }
    function matchesTarget() {
        return writable && targetId !== "" && controller.selectedDeviceId === targetId
                && controller.selectedDevice.connectionEpoch === targetEpoch && controller.demoMode === targetDemo
    }
    function schedule(action) {
        cancel()
        if (!writable || !controller.hasSelectedDevice) return
        targetId = controller.selectedDeviceId
        targetEpoch = controller.selectedDevice.connectionEpoch
        targetDemo = controller.demoMode
        pendingAction = action
        timer.restart()
    }
    function flush() {
        if (!timer.running) return
        timer.stop()
        const action = pendingAction
        pendingAction = null
        if (action && matchesTarget()) {
            action()
            dispatched()
        }
    }
    onWritableChanged: { if (!writable) cancel() }
    property Timer timer: Timer {
        interval: root.interval
        repeat: false
        onTriggered: {
            const action = root.pendingAction
            root.pendingAction = null
            if (action && root.matchesTarget()) {
                action()
                root.dispatched()
            }
        }
    }
    property Connections targetWatcher: Connections {
        target: root.controller
        function onSelectedDeviceChanged() { if (root.pending && !root.matchesTarget()) root.cancel() }
        function onDemoModeChanged() { root.cancel() }
    }
}
