var Clay = require('@rebble/clay');
var clayConfig = require('./config');

var clay = new Clay(clayConfig);

// The phone fetches weather and pushes the temperature over AppMessage.
// Open-Meteo and its geocoder need no API key or account.
var WEATHER_URL = 'https://api.open-meteo.com/v1/forecast';
var GEOCODE_URL = 'https://geocoding-api.open-meteo.com/v1/search';
var REFRESH_MS = 30 * 60 * 1000;
var LOCATION_OPTIONS = { timeout: 15000, maximumAge: 10 * 60 * 1000 };
var GEOCODE_CACHE = 'retroscope-geocode';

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

function chosenPlace() {
    var s = settings();
    return (s && s.WeatherLocation ? String(s.WeatherLocation) : '').trim();
}

// A pair of numbers is used directly, bypassing the geocoder.
function parseCoordinates(place) {
    var m = place.match(/^\s*(-?\d+(?:\.\d+)?)\s*[, ]\s*(-?\d+(?:\.\d+)?)\s*$/);
    if (!m)
        return null;
    var lat = parseFloat(m[1]);
    var lon = parseFloat(m[2]);
    if (lat < -90 || lat > 90 || lon < -180 || lon > 180)
        return null;
    return { lat: lat, lon: lon };
}

// Cached against the exact text that produced it, so editing the setting
// invalidates the entry.
function cachedPlace(place) {
    try {
        var raw = localStorage.getItem(GEOCODE_CACHE);
        if (!raw)
            return null;
        var hit = JSON.parse(raw);
        return hit && hit.place === place ? hit : null;
    } catch (e) {
        return null;
    }
}

function rememberPlace(place, lat, lon) {
    try {
        localStorage.setItem(GEOCODE_CACHE,
            JSON.stringify({ place: place, lat: lat, lon: lon }));
    } catch (e) {
        console.log('retroscope: could not cache the location lookup');
    }
}

function resolvePlace(place, done) {
    var literal = parseCoordinates(place);
    if (literal) {
        done(literal.lat, literal.lon);
        return;
    }

    var hit = cachedPlace(place);
    if (hit) {
        done(hit.lat, hit.lon);
        return;
    }

    var xhr = new XMLHttpRequest();
    xhr.onload = function () {
        try {
            var data = JSON.parse(xhr.responseText);
            if (!data.results || !data.results.length) {
                // Send nothing; the complication keeps its last reading.
                console.log('retroscope: no place found for "' + place + '"');
                return;
            }
            var found = data.results[0];
            rememberPlace(place, found.latitude, found.longitude);
            done(found.latitude, found.longitude);
        } catch (e) {
            console.log('retroscope: unreadable geocoding response');
        }
    };
    xhr.onerror = function () { console.log('retroscope: geocoding request failed'); };
    xhr.open('GET', GEOCODE_URL + '?count=1&format=json&name=' + encodeURIComponent(place));
    xhr.send();
}

function sendTemperature(value) {
    Pebble.sendAppMessage({ WeatherTemp: Math.round(value) },
        function () { },
        function (e) { console.log('retroscope: weather send failed - ' + e.error.message); });
}

function readTemperature(lat, lon) {
    var url = WEATHER_URL +
        '?latitude=' + lat.toFixed(3) +
        '&longitude=' + lon.toFixed(3) +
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
}

function fetchWeather() {
    if (!weatherWanted())
        return;

    var place = chosenPlace();
    if (place) {
        resolvePlace(place, readTemperature);
        return;
    }

    navigator.geolocation.getCurrentPosition(function (pos) {
        readTemperature(pos.coords.latitude, pos.coords.longitude);
    }, function (err) {
        console.log('retroscope: location unavailable - ' + err.message);
    }, LOCATION_OPTIONS);
}

Pebble.addEventListener('ready', function () {
    fetchWeather();
    setInterval(fetchWeather, REFRESH_MS);
});

// Settings may have changed the units, location, or enabled weather at all.
Pebble.addEventListener('webviewclosed', function () {
    setTimeout(fetchWeather, 1000);
});
