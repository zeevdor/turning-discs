# Turning Discs

An analog watchface for the Pebble Round 2 (`gabbro`, 260 x 260). The hour dial and the date disc travel around the face with the minute hand, so the layout changes through the hour while the dials stay upright.

| Normal | Light on |
| --- | --- |
| ![Normal view](screenshots/normal.png) | ![Detailed view](screenshots/light_on.png) |

## What it shows

- **Large hand:** minutes, read against the marks on the edge. The blue ring is 12 o'clock.
- **Gray ring:** hours, with 3, 6, 9 and 12.
- **Small disc:** weekday, day and month. The 20 dots around it are the battery, 5% each.
- **While the light is on:** a seconds arc, battery percentage, today's steps and the time in 24 hour format.

## Privacy

The watchface reads today's step count from Pebble Health and shows it on the watch. It has no phone or network code, and it does not store or send anything. If Health is off, it shows `--` instead of the steps.

## Build

Needs the [Pebble SDK](https://developer.repebble.com/). Built and tested with SDK 4.44, in the emulator.

```
pebble build
pebble install --emulator gabbro
```

## Font

The date uses Quicksand, Copyright 2019 The Quicksand Project Authors, under the SIL Open Font License 1.1. See [resources/fonts/OFL.txt](resources/fonts/OFL.txt).
