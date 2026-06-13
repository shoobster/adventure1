# BSides Leeds 2026 Badge — Proximity Owl fork

A fork of the [BSides Leeds 2026 badge firmware](https://github.com/punk-security/bsides-leeds-2026-badge)
that adds a **Proximity Owl** mode. The badge's two 9-LED clusters become an
owl's eyes that doze with a dim amber glow, wake and brighten as your hand
approaches the touch pads, turn the head toward the approaching side, blink, and
flare bright on an actual touch — using the PTC capacitance *delta* for
pre-touch proximity sensing, with no extra hardware.

`firmware.ino` here is the upstream firmware with the owl added; the same logic
also lives as a standalone drop-in module in [`../proximity_owl/`](../proximity_owl/).

## What changed vs. upstream

- Added `proximityOwl()` and its helpers (`owlPadDelta`, `owlScale`,
  `owlPaintEye`) just above `runAnimationMode()`.
- Added `case 11: return proximityOwl(step);` to `runAnimationMode()`.
- Set the wake animation mode in `loop()` to `11` so the badge boots as the owl.
  The owl yields to the normal animation rotation after dozing alone for a while
  (`OWL_YIELD_STEPS`), and holds attention while someone is near.

All tunables are the `OWL_*` constants at the top of the owl section.

## Build / verification status

This fork has been **compiled for the ATtiny814 target** with megaTinyCore
2.6.11, against the genuine `tinyNeoPixel_Static` (2.0.8) and bundled `PTC`
(1.1.0) libraries. Every translation unit — including the owl — compiles
cleanly (verified objects are `elf32-avr`, `architecture avr:103` / avrxmega3).

> Note: the environment this was verified in only had network access to GitHub,
> so the final **link** to a `.hex` could not be completed there — that step
> needs Microchip's ATtiny Device Family Pack (`crtattiny814.o` /
> `libattiny814.a`), which ships with the normal megaTinyCore toolchain. On any
> machine with a standard megaTinyCore install the link is automatic; the
> commands below produce the flashable binary.

## Build it yourself

With the Arduino IDE: install **megaTinyCore** (Boards Manager URL
`http://drazzy.com/package_drazzy.com_index.json`), select
*ATtiny3224/1624/1614/…/814/…*, set Chip = **ATtiny814**, open `firmware.ino`,
and Verify.

With `arduino-cli`:

```sh
arduino-cli config add board_manager.additional_urls \
  http://drazzy.com/package_drazzy.com_index.json
arduino-cli core update-index
arduino-cli core install megaTinyCore:megaavr
# folder must match the sketch name: put firmware.ino in a folder called firmware/
arduino-cli compile -b megaTinyCore:megaavr:atxy4:chip=814 firmware
```

This yields `firmware.ino.hex`. The badge's bootloader is flashed over UPDI; at
the event you can also submit your fork to be flashed onto your badge — see the
upstream badge repo's README.

## Tuning the owl

| Constant | Meaning |
| --- | --- |
| `OWL_DELTA_FLOOR` | Deltas below this are noise; owl stays asleep. Raise if it twitches when no one's near. |
| `OWL_DELTA_CEIL` | Delta that counts as fully awake / a touch (upstream touch threshold is 80). Lower for more sensitivity to distant hands. |
| `OWL_SLEEP_GLOW` | Resting eye brightness while dozing (0 = eyes off when idle). |
| `OWL_BLINK_AWAKE` / `OWL_BLINK_ASLEEP` | Steps between blinks when alert vs. dozing. |
| `OWL_BLINK_LENGTH` | Frames an eye stays shut per blink. |
| `OWL_LOOK_HYST` | Delta gap before the owl turns its head (prevents jitter). |
| `OWL_FRAME_MS` | Animation frame interval. |
| `OWL_PUPIL_INDEX` | Which LED in each 9-LED eye is the dark pupil (default = middle). |
| `OWL_YIELD_STEPS` | How long the owl dozes alone before handing back to the animation rotation. |
