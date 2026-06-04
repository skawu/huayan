pragma ComponentBehavior: Bound

import QtQuick

/*!
    \qmltype TagDataSimulator
    \brief Scene-driven tag data simulator for demos.

    Pure QML tag simulator — NO C++ backend dependency.
    Drives tag values via Timer with configurable interval (default 500ms).
    Each tag is configured with: tagName, currentValue, min, max, maxStep, trend.

    Trends:
      - up:        values drift upward over time
      - down:      values drift downward over time
      - random:    unbiased random walk
      - oscillate: sinusoidal oscillation with random perturbation

    Boundary bounce: when value hits min or max, trend auto-reverses for
    up/down trends; random/oscillate clamp naturally.

    Usage:
        \code
        TagDataSimulator {
            id: simulator
            interval: 500
            // uses default 34 pre-configured tags
        }
        // Bind to individual values:
        Text { text: simulator.values["water_flow_in"].toFixed(1) }
        \endcode

    Pre-configured tags:
      - Water-plant (19 tags): pH 7.0±0.5, flow 50±20, pressure 0.4±0.1
      - Mining (15 tags): output 75±15, wind speed 12±5, gas 0.8±0.3
*/
Item {
    id: root

    /* ----- Public Properties ----- */

    /*! Timer interval in milliseconds (default: 500). */
    property int interval: 500

    /*! Custom tag config array. If empty, uses defaults.
        Each entry: { tagName, currentValue, min, max, maxStep, trend } */
    property var tags: []

    /*! Exposed values object — keyed by tagName.
        Other QML components bind to simulator.values["tagName"]. */
    readonly property var values: _values

    /*! Running state. Set false to pause simulation. */
    property bool running: true

    /* ----- Internal State ----- */
    property var _values: ({})
    property var _trends: ({})
    property var _phases: ({})

    /* ----- Default Tag Configuration ----- */

    property var defaultTags: [
        // ═══════════ Water-plant Tags (19) ═══════════

        // Flow & Pressure
        {tagName: "water_flow_in",       currentValue: 520.0,  min: 400,   max: 650,   maxStep: 15,  trend: "oscillate"},
        {tagName: "water_flow_out",      currentValue: 498.0,  min: 380,   max: 620,   maxStep: 14,  trend: "oscillate"},
        {tagName: "pipe_pressure",       currentValue: 0.45,   min: 0.20,  max: 0.60,  maxStep: 0.03,trend: "oscillate"},
        {tagName: "inflow_pressure",     currentValue: 0.38,   min: 0.25,  max: 0.50,  maxStep: 0.02,trend: "random"},

        // Water Quality
        {tagName: "ph_value",            currentValue: 7.2,    min: 6.5,   max: 8.0,   maxStep: 0.3, trend: "random"},
        {tagName: "chlorine_level",      currentValue: 0.5,    min: 0.20,  max: 1.0,   maxStep: 0.05,trend: "random"},
        {tagName: "turbidity",           currentValue: 0.8,    min: 0.10,  max: 2.0,   maxStep: 0.1, trend: "down"},
        {tagName: "outflow_turbidity",   currentValue: 0.30,   min: 0.05,  max: 0.80,  maxStep: 0.05,trend: "down"},

        // Tank & Level
        {tagName: "tank_level",          currentValue: 72.5,   min: 40,    max: 95,    maxStep: 3,   trend: "oscillate"},
        {tagName: "filter_level",        currentValue: 68.3,   min: 40,    max: 90,    maxStep: 3,   trend: "oscillate"},
        {tagName: "sludge_level",        currentValue: 45.0,   min: 20,    max: 70,    maxStep: 2,   trend: "oscillate"},

        // Temperature
        {tagName: "water_temperature",   currentValue: 18.6,   min: 10,    max: 30,    maxStep: 0.5, trend: "random"},

        // Chemical Dosing
        {tagName: "dosing_amount",       currentValue: 2.8,    min: 2.0,   max: 4.0,   maxStep: 0.2, trend: "random"},
        {tagName: "dosing_pump_pressure",currentValue: 0.32,   min: 0.20,  max: 0.45,  maxStep: 0.02,trend: "oscillate"},

        // Equipment & Energy
        {tagName: "equipment_uptime",    currentValue: 96.5,   min: 90,    max: 100,   maxStep: 0.5, trend: "oscillate"},
        {tagName: "power_consumption",   currentValue: 385.2,  min: 350,   max: 420,   maxStep: 5,   trend: "random"},
        {tagName: "running_hours",       currentValue: 156.0,  min: 150,   max: 165,   maxStep: 1,   trend: "up"},

        // Flow Total
        {tagName: "water_flow_total",    currentValue: 12580,  min: 12000, max: 13000, maxStep: 50,  trend: "up"},

        // Alarm Count
        {tagName: "alarm_count",         currentValue: 2,      min: 0,     max: 10,    maxStep: 1,   trend: "random"},

        // ═══════════ Mining Tags (15) ═══════════

        // Production
        {tagName: "coal_output",         currentValue: 8500,   min: 7000,  max: 9500,  maxStep: 200, trend: "oscillate"},
        {tagName: "coal_flow",           currentValue: 1200,   min: 900,   max: 1500,  maxStep: 40,  trend: "oscillate"},
        {tagName: "equipment_rate",      currentValue: 91.2,   min: 85,    max: 98,    maxStep: 1,   trend: "oscillate"},

        // Belt Conveyor
        {tagName: "belt_speed",          currentValue: 3.2,    min: 2.5,   max: 4.0,   maxStep: 0.15,trend: "random"},
        {tagName: "belt_tension",        currentValue: 28.0,   min: 20,    max: 35,    maxStep: 1.5, trend: "oscillate"},
        {tagName: "motor_current",       currentValue: 185.0,  min: 150,   max: 220,   maxStep: 8,   trend: "oscillate"},

        // Ventilation
        {tagName: "gas_concentration",   currentValue: 0.28,   min: 0.10,  max: 0.60,  maxStep: 0.03,trend: "random"},
        {tagName: "air_volume",          currentValue: 4200,   min: 3800,  max: 4600,  maxStep: 80,  trend: "oscillate"},
        {tagName: "fan_speed",           currentValue: 980,    min: 900,   max: 1050,  maxStep: 20,  trend: "random"},
        {tagName: "pressure_main",       currentValue: 1.85,   min: 1.50,  max: 2.20,  maxStep: 0.08,trend: "oscillate"},

        // Environment
        {tagName: "temp_main",           currentValue: 26.5,   min: 20,    max: 35,    maxStep: 1,   trend: "random"},
        {tagName: "coal_seam_temp",      currentValue: 32.0,   min: 25,    max: 40,    maxStep: 1,   trend: "random"},
        {tagName: "dust_concentration",  currentValue: 3.5,    min: 1.0,   max: 8.0,   maxStep: 0.4, trend: "down"},

        // Vibration
        {tagName: "vibration_main",      currentValue: 3.2,    min: 1.0,   max: 5.0,   maxStep: 0.3, trend: "random"},
        {tagName: "conveyor_load",        currentValue: 72.0,   min: 50,    max: 95,    maxStep: 3,   trend: "oscillate"}
    ]

    /* ----- Timer ----- */

    Timer {
        id: simTimer
        interval: root.interval
        running: root.running
        repeat: true
        onTriggered: root.updateValues()
    }

    /* ----- Core Logic ----- */

    /*!
        Compute a trend factor multiplier for a given trend direction.
        Used to bias the random walk.
    */
    function trendFactor(trend) {
        switch (trend) {
        case "up":      return 1.0
        case "down":    return -1.0
        case "random":  return 0.0
        case "oscillate":return Math.sin(_phases[trend] || 0) * 0.5
        default:        return 0.0
        }
    }

    /*!
        Advance the internal oscillation phase for the oscillate trend.
    */
    function advancePhase(tag) {
        var key = tag.tagName + "_phase"
        _phases[key] = (_phases[key] || 0) + 0.15
    }

    /*!
        Update all tag values using random walk with trend bias.
    */
    function updateValues() {
        var activeTags = tags.length > 0 ? tags : defaultTags
        var len = activeTags.length

        for (var i = 0; i < len; i++) {
            var tag = activeTags[i]
            var name = tag.tagName

            // Read current value from our state store
            var cur = _values[name]
            if (cur === undefined)
                cur = tag.currentValue

            var minVal = tag.min
            var maxVal = tag.max
            var step   = tag.maxStep
            var trend  = tag.trend || "random"

            // Advance phase for oscillate
            if (trend === "oscillate")
                advancePhase(tag)

            // Compute trend bias factor
            var tf = trendFactor(trend)

            // Random walk: newValue = currentValue + (random - 0.5) * maxStep * trendFactor
            var r = Math.random() - 0.5
            var delta = r * step * (1.0 + tf)

            // Apply a small persistence toward the mean for oscillate/random
            if (trend === "oscillate" || trend === "random") {
                var mid = (minVal + maxVal) / 2
                var pull = (mid - cur) * 0.01
                delta += pull
            }

            var newVal = cur + delta

            // Clamp to [min, max]
            if (newVal < minVal) {
                newVal = minVal
                // Reverse trend on boundary bounce for directional trends
                if (_trends[name + "_dir"] === undefined)
                    _trends[name + "_dir"] = 1
                _trends[name + "_dir"] = -(_trends[name + "_dir"] || 1)
            } else if (newVal > maxVal) {
                newVal = maxVal
                if (_trends[name + "_dir"] === undefined)
                    _trends[name + "_dir"] = -1
                _trends[name + "_dir"] = -(_trends[name + "_dir"] || -1)
            }

            // Store updated value
            _values[name] = newVal
        }

        // Emit change notification (values is readonly, but its contents change)
        _valuesChanged()
    }

    /*!
        Initialize state from the tag configuration.
    */
    function initialize() {
        var activeTags = tags.length > 0 ? tags : defaultTags
        var len = activeTags.length

        for (var i = 0; i < len; i++) {
            var tag = activeTags[i]
            _values[tag.tagName] = tag.currentValue
            _trends[tag.tagName + "_dir"] = 1
        }

        _valuesChanged()
    }

    Component.onCompleted: {
        initialize()
    }
}
