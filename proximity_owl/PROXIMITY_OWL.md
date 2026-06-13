# Proximity Owl 🦉

A drop-in idle mode for the [BSides Leeds 2026 badge](https://github.com/punk-security/bsides-leeds-2026-badge).

The badge's two 9-LED clusters are a perfect pair of owl eyes. This mode turns
them into a living owl that reacts to people walking past:

- **Dozing** — when no one's near, the eyes sit at a dim amber glow and blink slowly.
- **Waking** — as a hand approaches the touch pads, the eyes brighten and warm up
  toward a wide-awake amber-white, and blink more often.
- **Looking** — the owl turns its head toward whichever side your hand approaches
  from (the far eye dims slightly so it reads as a head-turn).
- **Spotted you** — touching a pad flares the eyes to full brightness with a glint
  in the pupil.

It does this **without any extra hardware**. The capacitive touch pads report a
PTC *delta* (how much the measured capacitance has shifted), and that delta rises
as a finger nears the pad — long before it crosses the firmware's touch
threshold. Reading the delta gives a smooth proximity ramp for free.

## Files

- `proximity_owl.ino` — the owl logic, written against the firmware's existing
  globals (`ledStrip`, `touchButtons`, `NUM_LEDS`, `LEDS_PER_EYE`,
  `NUM_TOUCH_BUTTONS`) and PTC acquisition. No new libraries.

## How to add it to the badge

Arduino compiles every `.ino` file in a sketch folder together, so this is two
small steps.

1. **Copy** `proximity_owl.ino` into the badge sketch folder, next to
   `firmware.ino`.

2. **Wire it into the animation loop.** In `firmware.ino`, find
   `runAnimationMode(uint8_t mode, uint16_t step)` (called from `loop()`), and
   add a case for the owl. For example, if the existing modes are 0–5:

   ```cpp
   int runAnimationMode(uint8_t mode, uint16_t step)
   {
     switch (mode) {
       // ... existing cases 0..5 ...
       case 6: return runProximityOwl(step);
       default: return 0;   // 0 advances to the next mode
     }
   }
   ```

   To make the owl the badge's **default resting face**, set the initial mode in
   `loop()` to the owl's case:

   ```cpp
   uint8_t animationMode = 6;   // start on the proximity owl
   ```

   `runProximityOwl()` always returns a positive frame interval, so it never
   auto-advances — the owl stays up until the badge's normal `WAKE_TIMEOUT_MS`
   puts it to sleep. If you'd rather it take a turn in the rotation, have it
   return `0` after a fixed number of steps.

That's it. Build and flash (or submit your fork to be flashed at the event) as
described in the badge repo's README.

## Tuning

All knobs live at the top of `proximity_owl.ino`:

| Constant | Meaning |
| --- | --- |
| `OWL_DELTA_FLOOR` | Deltas below this are treated as noise (owl stays asleep). Raise it if the owl twitches when no one's near. |
| `OWL_DELTA_CEIL` | Delta that counts as fully awake / a touch. The firmware's touch threshold is 80, so 80 is a good default. Lower it to make the owl more sensitive to distant hands. |
| `OWL_SLEEP_GLOW` | Resting brightness of the dozing eyes (0 = eyes fully off when idle). |
| `OWL_BLINK_AWAKE` / `OWL_BLINK_ASLEEP` | Steps between blinks when alert vs. dozing. |
| `OWL_BLINK_LENGTH` | How many frames an eye stays shut per blink. |
| `OWL_LOOK_HYST` | How much stronger one side must be before the owl turns its head (prevents jitter). |
| `OWL_FRAME_MS` | Animation frame interval. |
| `OWL_PUPIL_INDEX` | Which LED in each 9-LED eye is the pupil. Defaults to the middle (index 4); change it to match how your eye cluster is wired so the dark pupil lands dead-centre. |

## Notes

- **PTC delta API.** This uses `ptc_get_node_delta(&touchButtons[pad])` from the
  same `ptc.h` the firmware already includes — confirmed present in the `PTC`
  library bundled with megaTinyCore (`int16_t ptc_get_node_delta(cap_sensor_t*)`),
  so no extra dependency is needed. If a stripped PTC build lacked it, the
  fallback is to lower `ptc_node_set_thresholds()` for a coarse near-touch
  "proximity".
- **Eye geometry.** The owl reads well on any 9-LED layout because brightness,
  colour, blink and head-turn don't depend on exact LED positions. Only the dark
  pupil (`OWL_PUPIL_INDEX`) assumes the centre LED — adjust that one constant if
  your cluster is wired differently.
- **Power.** The eyes only reach full brightness while a hand is right on the
  badge, so most of the time the owl draws very little current.
