// proximity_owl.ino
// ---------------------------------------------------------------------------
// "Proximity Owl" idle mode for the BSides Leeds 2026 badge.
//
// The badge has two 9-LED clusters that look exactly like a pair of owl eyes.
// This mode turns them into a living owl: it dozes with a dim amber glow,
// then wakes up, brightens and turns to look toward whichever side your hand
// approaches from, and flares bright when you actually touch a pad.
//
// It senses your hand *before* you touch by reading each pad's PTC capacitance
// delta. The delta climbs as a finger nears the pad, well below the threshold
// the firmware uses to register a "touch", so we get a smooth proximity ramp
// for free.
//
// This is a drop-in for the official firmware. Arduino compiles every .ino in
// a sketch folder together, so copy this file next to firmware.ino and wire it
// into runAnimationMode() with a single case (see PROXIMITY_OWL.md). It reuses
// the firmware's existing globals and the PTC acquisition that loop() already
// drives in the background:
//   - tinyNeoPixel ledStrip
//   - cap_sensor_t  touchButtons[NUM_TOUCH_BUTTONS]
//   - NUM_LEDS, LEDS_PER_EYE, NUM_TOUCH_BUTTONS
// ---------------------------------------------------------------------------

// --- Tunables ---------------------------------------------------------------
// Raw PTC deltas are noisy near zero and saturate around the touch threshold
// (the firmware sets the touch threshold to 80). Anything at/above the ceiling
// is treated as "you're touching me".
static const int16_t OWL_DELTA_FLOOR   = 15;   // ignore sensor noise below this
static const int16_t OWL_DELTA_CEIL    = 80;   // delta that counts as a touch
static const uint8_t OWL_SLEEP_GLOW    = 10;   // eye brightness while dozing
static const uint8_t OWL_BLINK_AWAKE   = 45;   // steps between blinks, awake
static const uint8_t OWL_BLINK_ASLEEP  = 130;  // steps between blinks, dozing
static const uint8_t OWL_BLINK_LENGTH  = 2;    // steps an eye stays shut
static const uint8_t OWL_LOOK_HYST     = 12;   // delta gap before owl turns head
static const uint8_t OWL_FRAME_MS      = 30;   // animation frame interval (ms)
static const uint8_t OWL_PUPIL_INDEX   = LEDS_PER_EYE / 2; // centre LED of an eye

// Touch pads 0..2 sit on the left of the badge, 3..5 on the right.
static const uint8_t OWL_LEFT_PADS     = 3;    // pads [0, OWL_LEFT_PADS)

// --- Helpers ----------------------------------------------------------------

// Per-pad capacitance delta, clamped to >= 0. Provided by the PTC library that
// the firmware already runs; higher means something conductive is closer.
static int16_t owlPadDelta(uint8_t pad)
{
  const int16_t delta = ptc_get_node_delta(&touchButtons[pad]);
  return delta < 0 ? 0 : delta;
}

// Scale an 8-bit channel by an 8-bit factor (0..255), staying in integer math
// because the ATtiny has no FPU.
static uint8_t owlScale(uint8_t value, uint8_t factor)
{
  return (uint16_t)value * factor / 255;
}

// Paint every LED of one eye (0 = left, 1 = right) a single colour, with a
// darker pupil in the middle so it still reads as an eye rather than a blob.
static void owlPaintEye(uint8_t eye, uint8_t r, uint8_t g, uint8_t b, bool shut)
{
  const uint8_t base = eye * LEDS_PER_EYE;
  for (uint8_t j = 0; j < LEDS_PER_EYE; ++j) {
    if (shut) {
      ledStrip.setPixelColor(base + j, 0, 0, 0);
    } else if (j == OWL_PUPIL_INDEX) {
      // Pupil: a dark centre, with a faint glint once the owl is wide awake.
      const uint8_t glint = (r > 180) ? 30 : 0;
      ledStrip.setPixelColor(base + j, glint, glint, glint);
    } else {
      ledStrip.setPixelColor(base + j, r, g, b);
    }
  }
}

// --- Main entry point -------------------------------------------------------
// Call once per animation tick from runAnimationMode(). Returns the number of
// milliseconds to wait before the next tick, matching the firmware's animation
// contract (return 0 to advance to the next mode; this mode always returns a
// positive interval so the owl is the badge's resting face until it sleeps).
int runProximityOwl(uint16_t step)
{
  // 1. Measure proximity: strongest pad overall, and which side leads.
  int16_t maxDelta  = 0;
  int16_t leftSum   = 0;
  int16_t rightSum  = 0;
  for (uint8_t pad = 0; pad < NUM_TOUCH_BUTTONS; ++pad) {
    const int16_t delta = owlPadDelta(pad);
    if (delta > maxDelta) {
      maxDelta = delta;
    }
    if (pad < OWL_LEFT_PADS) {
      leftSum += delta;
    } else {
      rightSum += delta;
    }
  }

  // 2. Map the strongest delta onto a 0..255 "awakeness" ramp.
  int16_t over = maxDelta - OWL_DELTA_FLOOR;
  if (over < 0) {
    over = 0;
  }
  const uint16_t span = OWL_DELTA_CEIL - OWL_DELTA_FLOOR;
  const uint8_t awake = (over >= (int16_t)span) ? 255 : (uint16_t)over * 255 / span;

  // 3. Colour: sleepy ember -> warm, wide-awake amber-white.
  const uint8_t r = OWL_SLEEP_GLOW + (uint16_t)(255 - OWL_SLEEP_GLOW) * awake / 255;
  const uint8_t g = OWL_SLEEP_GLOW / 3 + (uint16_t)150 * awake / 255;
  const uint8_t b = (uint16_t)35 * awake / 255;

  // 4. Look toward the approaching hand by dimming the far eye a little, so the
  //    owl appears to turn its head to face you.
  uint8_t leftBright  = 255;
  uint8_t rightBright = 255;
  if (leftSum > rightSum + OWL_LOOK_HYST) {
    rightBright = 170;           // something on the left: look left
  } else if (rightSum > leftSum + OWL_LOOK_HYST) {
    leftBright = 170;            // something on the right: look right
  }

  // 5. Blink. Owls blink more often when alert; both eyes shut together.
  const uint8_t blinkPeriod = (awake > 40) ? OWL_BLINK_AWAKE : OWL_BLINK_ASLEEP;
  const bool blinking = (step % blinkPeriod) < OWL_BLINK_LENGTH;

  // 6. Render both eyes.
  owlPaintEye(0, owlScale(r, leftBright),  owlScale(g, leftBright),  owlScale(b, leftBright),  blinking);
  owlPaintEye(1, owlScale(r, rightBright), owlScale(g, rightBright), owlScale(b, rightBright), blinking);
  ledStrip.show();

  return OWL_FRAME_MS;
}
