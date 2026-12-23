# Plectrumreis

An interactive guitar course in the browser, with a Dutch interface. It covers picking technique, speed, scales and modes in eight levels, with extra attention to the picking hand.

![A plectrum on the strings of a guitar neck](hero.jpg)

## What's inside

- **Reis**: eight levels with three exercises each. Playable tabs show every down- and upstroke, with tempo control, speed ladders, bursts and call-and-response.
- **Stemmen**: a chromatic tuner styled as a 19-inch rack unit, with an LED meter, strobe bars, six tunings, reference tones and an adjustable A (430-450 Hz).
- **Vandaag**: a 10, 20 or 40 minute practice plan with a timer.
- **Modi**: all seven modes and four other scales on the fretboard, with a jam band to improvise over.
- **Plectrum**: an animation of pick slanting, a string-change explorer and a timing meter.
- **Spelen**: a note-finding game, a mode ear-training quiz and jam dice.

## Run it

There is no build step and nothing to install. Serve the folder and open the address it prints:

```sh
python3 -m http.server 8000
```

Then go to <http://localhost:8000>. The microphone features need `localhost` or HTTPS.

## Good to know

- Guitar, bass and drums are real recordings, played through amp, cabinet and room simulations built with the Web Audio API. There are four guitar tones: clean, crunch, lead and acoustic.
- Outside claude.ai, progress is stored in the browser's local storage, so it stays on one device.
- Fonts load from Google Fonts. Without a connection the page uses system fonts.

## Images

The guitar images come from a small path tracer in `tools/render.c`. Run `tools/render.sh` to render them again. `metal.jpg`, the brushed metal of the tuner, is a generated noise texture.

## Sound credits

The files in `sound/` are edited from these free CC0 sample libraries:

- Electric guitar: [Emilyguitar](https://github.com/sfzinstruments/karoryfer.emilyguitar) by Karoryfer Samples
- Acoustic guitar: [Shinyguitar](https://github.com/sfzinstruments/karoryfer.shinyguitar) by Karoryfer Samples
- Bass: [Growlybass](https://github.com/sfzinstruments/karoryfer.growlybass) by Karoryfer Samples
- Drums: [Virtuosity Drums](https://github.com/sfzinstruments/virtuosity_drums)
