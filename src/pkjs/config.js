// Clay settings page. Not affiliated with or endorsed by Xeric Watches;
// colorway names identify the models each dial is drawn from. See NOTICE.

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
                description: "Used when a complication is set to Weather. Readings come from Open-Meteo, which needs no account.",
                options: [
                    { label: "Fahrenheit", value: "f" },
                    { label: "Celsius", value: "c" }
                ]
            },
            {
                type: "input",
                messageKey: "WeatherLocation",
                defaultValue: "",
                label: "Weather Location",
                description: "Leave blank to use the phone's location. Otherwise enter a place name like Portland, Maine, a US ZIP code, or coordinates as 43.66,-70.26.",
                attributes: {
                    placeholder: "Phone location",
                    maxlength: 64
                }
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
