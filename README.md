# Retroscope

An unofficial Pebble watchface inspired by the [Xeric Retroscope Jump
Hour Retrograde](https://www.xeric.com/collections/retroscope-jump-hour-retrograde-watches).

Builds for the five rectangular platforms: **emery** (Pebble Time 2, 200×228,
colour), **basalt** (Pebble Time, 144×168, colour), and **aplite**, **diorite**
and **flint** (144×168, black and white). The round platforms — chalk and
gabbro — are not supported; the dial is built on a vertical axis with the
capsule running nearly the full height, and it does not survive a circle.

> Not affiliated with, endorsed by, or produced by Xeric Watches. "Xeric" and
> "Retroscope" are their trademarks, used here only to identify the watch this
> face imitates. No Xeric logo or artwork is reproduced — the watchface ships no
> image or font resources at all, and every element is drawn from primitives at
> runtime. See [NOTICE](NOTICE).

The hour does not sweep: it sits in a round port near the bottom of the dial and
steps to the next number on the hour. The minute hand crosses a 240 degree
track from `00` at the lower left to `60` at the lower right, then flies back.
The Xeric mark is not reproduced; the space it occupies on the real dial holds a
complication instead.

## Layout

Geometry is written in 200×228 units — exactly Emery — and scaled by the tighter
axis in `dial_layout`, so the numbers below are readable directly in `dial.c`.

The whole dial hangs off **two centres on the vertical axis**: an upper one at
y=96 and a lower one at y=165. Everything curved is a stadium or a circle about
one of them, which is why the face reads as one nested set of shapes.

| Element | |
| --- | --- |
| Capsule outline | stadiums of radius 46 and 39 spanning both centres |
| Guilloche | the same stadiums every 3 units inside the capsule |
| Minute track | stadiums of radius 57 and 70 about the upper centre |
| Jump hour aperture | circles of radius 27 and 15 about the lower centre |
| Hand pivot | (100, 111) — 15 below the upper centre |
| Hand | 73 long, 21 of counterweight, 5 wide |

Every one of those is **1.1× the size measured off the product photographs.**
The real dial is square and this screen is not, so drawn true to scale it left a
15 pixel letterbox top and bottom, plus a strip either side of the `10` and `50`
labels. One uniform 1.1 absorbs both, putting `30` three pixels off the top edge
the way it sits at the top of the real dial. Because it is uniform, every circle
stays a circle and every internal proportion is untouched.

**The pivot is not the centre of the track.** It sits 15 units below the point
the track is struck from, so the distance out to the ticks changes as the hand
sweeps — 57 at the flanks, 72 at the top. Each tick's two endpoints are found
once in `dial_layout` by intersecting that minute's ray with the two stadiums,
and cached; only colours change between redraws.

**Text is nudged up by an eighth of its line height.** Pebble draws from the top
of a box sized to the font's line height, and a digit's ink sits low in that box,
so centring the box leaves the digits low — most visibly the hour in its
aperture. There is no API for cap metrics, so the correction is measured off the
emulator.

## The 144×168 screens

Geometry scales itself — the dial draws at 0.72 and every proportion holds — but
three things do not scale on their own:

- **Type.** Font sizes are fixed rungs, so the small screens drop one: the scale
  numerals go 24 → 18, the jump hour 28 → 18, and the complication ladder starts
  at 18 rather than 24. The trigger is the computed scale, not a hardcoded width.
- **Stroke widths.** `graphics_context_set_stroke_width` honours only *odd*
  widths — an even value is stored but drawn a pixel narrower. Scaling the
  fifth-minute ticks from 3 gives 2, which would silently draw as 1 and make
  them indistinguishable from the minute ticks, so scaled widths are rounded up
  to the next odd number.
- **Guilloche pitch.** Scaling 3 gives 2, at which the nested outlines alias into
  a flat block instead of reading as texture. The spacing opens back up to 3
  rather than scaling down.

## Black and white

Aplite, diorite and flint are 1-bit. There is no mid tone, so the palette is
collapsed in `colorway_resolve`: each colourway becomes two tones, dark-on-light
or light-on-dark, chosen by the luminance of its own dial. A dark colourway like
Black Orange or Navy stays dark; Silver and Mint Ruby stay light.

The guilloche is **omitted** on those platforms rather than drawn — it only
exists as a mid tone against the dial, and at full contrast it is stripes.

Aplite additionally has no health sensor, so Steps and Heart Rate read `--`
there. Diorite and flint have health and behave as Emery does.

The hand's length is fixed while that distance is not, so the tip overshoots the
ticks at the sides and only just enters them at the top. The real hand does the
same thing, and it is the clearest sign that the scale is a stadium and not an
arc.

Nothing is drawn at the screen border. The dial bleeds to the edge so the face
sits flush with the watch's own bezel instead of inside a painted one.

## Complications

Three slots, each of which can show Time, Date, Battery, Steps, Heart Rate,
Weather or nothing.

- **Above the hand** — where the maker's mark sits on the real dial, inside the
  capsule. It is the one slot the hand sweeps over, so it is drawn last and the
  hand passes behind it.
- **Bottom left** and **bottom right** — outside the capsule, in the two corners
  the real dial leaves empty. The hand cannot reach them: at 0 and 60 minutes
  the tip only comes down as far as y=146.

Each reading is set in the largest system font that fits its slot, so `72%`
fills its space as fully as `Wed 24`. The bottom two start one rung down — at 28
the text box reaches the shoulder of the capsule.

- **Steps** abbreviate above 999, so 7240 reads as `7.2k`.
- **Heart Rate** only samples while it is on screen, once a minute.
- **Weather** is the one reading the watch cannot source itself. The phone
  fetches it from [Open-Meteo](https://open-meteo.com), which needs no API key
  or account, and pushes the temperature over AppMessage. Shows `--` until the
  first reading arrives.

  **Location** is a free text field. Left blank it follows the phone and needs
  location access. Otherwise name a place — `Portland, Maine` — and Open-Meteo's
  geocoder, which is on the same no-account terms, turns it into coordinates.
  US ZIP codes work too: the geocoder indexes them, so `04101` resolves to
  Portland. Other countries' postal codes mostly do not — Canadian and UK ones
  return nothing or a stray landmark. A bare `43.66,-70.26` is taken as
  coordinates directly, for anywhere the geocoder does not know.

  The lookup is cached against the exact text that produced it, so a fixed
  location costs one geocoding request ever rather than one every refresh, and
  editing the field invalidates the cache by itself. If a place cannot be found
  nothing is sent, so the complication keeps its last reading instead of quietly
  showing the weather somewhere else; the reason is in the phone's JS console.

  The location never reaches the watch. Resolving it is the phone's job, and the
  watch only wants the number that comes out.

The jump hour follows the watch's own 12/24 hour setting: `1`–`12`, or `00`–`23`.

## Colourways

Eight dials from the real range, listed alphabetically here, in the settings
page and in `colorways.c`: Black Orange, Caution Yellow, Mint Ruby, Navy,
Racing Green, Red, Silver and Slate Blue. Silver is the default.

**Silver Blue and Silver Black are one dial.** Compared side by side the faces
are identical down to the orange hand; only the strap differs, and a watchface
has no strap. They are offered once, as Silver.

**Gray Yellow and Vintage Mint are not offered.** Each is an existing dial with
one colour swapped. Gray Yellow is Silver — same grey face, same black numerals
and ticks — with a yellow hand in place of the orange one. Vintage Mint is Mint
Ruby — same pale green face, same dark green numerals and capsule — with the
ruby minute ticks and hand in orange. On a 200 pixel dial that is not a
different watch, so both are left out.

Three of the eight — Navy, Black Orange and Mint Ruby — give the fifth-minute
ticks a different colour from the minute ticks, and the capsule's outer line
follows the majors where that happens. The other five draw the whole scale in
one colour.

Every channel is 00/55/AA/FF, exactly the Pebble 64-colour gamut, so
`GColorFromHEX` maps them without dithering. Emery is colour e-paper and renders
considerably more muted than an LCD — pure white reads as light grey. Contrast
relationships hold, so legibility is unaffected, but do not expect the
saturation the hex values suggest.

## Files

| File | |
| --- | --- |
| `src/c/main.c` | Lifecycle, settings, health, AppMessage |
| `src/c/dial.c` | All drawing |
| `src/c/colorways.c` | The eight palettes |
| `src/c/widgets.c` | Complication text |
| `src/pkjs/config.js` | Clay settings page |
| `src/pkjs/index.js` | Weather fetch |

CloudPebble keeps the platform list, message keys, capabilities and the
`@rebble/clay` dependency in its Settings and Dependencies panes rather than in
a file, so those must be changed there.
