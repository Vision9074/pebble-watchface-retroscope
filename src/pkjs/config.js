// Settings page for Retroscope, an unofficial watchface inspired by the Xeric
// Retroscope Jump Hour Retrograde. Not affiliated with or endorsed by Xeric
// Watches; the colourway names identify the models each dial is drawn from.
// Watchface by vision9074. See NOTICE.

var WIDGET_OPTIONS = [
    { label: "Time", value: "time" },
    { label: "Date", value: "date" },
    { label: "Battery", value: "battery" },
    { label: "Steps", value: "steps" },
    { label: "Heart Rate", value: "heart" },
    { label: "Weather", value: "weather" },
    { label: "Nothing", value: "none" }
];

module.exports = [
    {
        type: "heading",
        defaultValue: "Retroscope"
    },
    {
        type: "text",
        defaultValue: "Pick a dial from the Xeric Retroscope Jump Hour range."
    },
    {
        type: "section",
        items: [
            {
                type: "select",
                messageKey: "Colorway",
                defaultValue: "silver",
                label: "Colorway",
                description: "Silver covers both Silver Blue and Silver Black — the same dial, sold on two straps.",
                options: [
                    { label: "Black Orange", value: "blackorange" },
                    { label: "Caution Yellow", value: "caution" },
                    { label: "Mint Ruby", value: "mintruby" },
                    { label: "Navy", value: "navy" },
                    { label: "Racing Green", value: "racing" },
                    { label: "Red", value: "red" },
                    { label: "Silver", value: "silver" },
                    { label: "Slate Blue", value: "slate" }
                ]
            }
        ]
    },
    {
        type: "section",
        items: [
            {
                type: "heading",
                defaultValue: "Complications"
            },
            {
                type: "text",
                defaultValue: "Three readings, in the places the real dial leaves empty: where its maker's mark sits, and the two bottom corners."
            },
            {
                type: "select",
                messageKey: "TopWidget",
                defaultValue: "battery",
                label: "Above the Hand",
                options: WIDGET_OPTIONS
            },
            {
                type: "select",
                messageKey: "LeftWidget",
                defaultValue: "date",
                label: "Bottom Left",
                options: WIDGET_OPTIONS
            },
            {
                type: "select",
                messageKey: "RightWidget",
                defaultValue: "steps",
                label: "Bottom Right",
                options: WIDGET_OPTIONS
            },
            {
                type: "select",
                messageKey: "DateFormat",
                defaultValue: "wd_d",
                label: "Date Format",
                description: "Used when a complication is set to Date. Only formats that fit a slot are offered.",
                options: [
                    { label: "Tue 4", value: "wd_d" },
                    { label: "Tue 04", value: "wd_dd" },
                    { label: "Aug 4", value: "mon_d" },
                    { label: "4 Aug", value: "d_mon" },
                    { label: "8/4", value: "md" },
                    { label: "4/8", value: "dm" },
                    { label: "08-04", value: "mmdd" },
                    { label: "Tue", value: "wd" }
                ]
            },
            {
                type: "select",
                messageKey: "TempUnits",
                defaultValue: "f",
                label: "Temperature",
                description: "Used when a complication is set to Weather. Readings come from Open-Meteo and need location access.",
                options: [
                    { label: "Fahrenheit", value: "f" },
                    { label: "Celsius", value: "c" }
                ]
            }
        ]
    },
    {
        type: "submit",
        defaultValue: "Save Settings"
    },
    {
        type: "text",
        defaultValue: "An unofficial homage, not affiliated with or endorsed by Xeric Watches. \"Xeric\" and \"Retroscope\" are their trademarks, used here only to identify the watch this face is inspired by."
    }
];
