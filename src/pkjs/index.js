var Clay = require('@rebble/clay');
var clayConfig = require('./config');

var clay = new Clay(clayConfig);

// Weather is the one complication the watch cannot source itself, so the phone
// fetches it and pushes the temperature over AppMessage. Open-Meteo is used
// because it needs no API key or account - the watchface stays installable by
// anyone without them having to sign up for anything.
var WEATHER_URL = 'https://api.open-meteo.com/v1/forecast';
var REFRESH_MS = 30 * 60 * 1000;
var LOCATION_OPTIONS = { timeout: 15000, maximumAge: 10 * 60 * 1000 };

function settings() {
    try {
        var stored = localStorage.getItem('clay-settings');
        return stored ? JSON.parse(stored) : null;
    } catch (e) {
        console.log('retroscope: could not read stored settings');
        return null;
    }
}

function temperatureUnit() {
    var s = settings();
    return (s && s.TempUnits === 'c') ? 'celsius' : 'fahrenheit';
}

function weatherWanted() {
    var s = settings();
    if (!s)
        return false;
    return s.TopWidget === 'weather' || s.LeftWidget === 'weather' ||
        s.RightWidget === 'weather';
}

function sendTemperature(value) {
    Pebble.sendAppMessage({ WeatherTemp: Math.round(value) },
        function () { },
        function (e) { console.log('retroscope: weather send failed - ' + e.error.message); });
}

function fetchWeather() {
    if (!weatherWanted())
        return;

    navigator.geolocation.getCurrentPosition(function (pos) {
        var url = WEATHER_URL +
            '?latitude=' + pos.coords.latitude.toFixed(3) +
            '&longitude=' + pos.coords.longitude.toFixed(3) +
            '&current=temperature_2m' +
            '&temperature_unit=' + temperatureUnit();

        var xhr = new XMLHttpRequest();
        xhr.onload = function () {
            try {
                var data = JSON.parse(xhr.responseText);
                sendTemperature(data.current.temperature_2m);
            } catch (e) {
                console.log('retroscope: unreadable weather response');
            }
        };
        xhr.onerror = function () { console.log('retroscope: weather request failed'); };
        xhr.open('GET', url);
        xhr.send();
    }, function (err) {
        console.log('retroscope: location unavailable - ' + err.message);
    }, LOCATION_OPTIONS);
}

Pebble.addEventListener('ready', function () {
    fetchWeather();
    setInterval(fetchWeather, REFRESH_MS);
});

// A new complication choice may have just turned weather on, and the units may
// have changed, so refresh as soon as settings are saved.
Pebble.addEventListener('webviewclosed', function () {
    setTimeout(fetchWeather, 1000);
});
