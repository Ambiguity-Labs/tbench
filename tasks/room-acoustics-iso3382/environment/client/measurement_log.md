# Lecture Hall B2.14 — commissioning measurement, position S1/R3

Measured by: field technician (handover to analysis team)

## Chain
- Source: omnidirectional dodecahedron loudspeaker, centre of the lectern, 1.5 m height.
- Receiver: class-1 free-field measurement microphone, row 3 seat 7, 1.2 m height.
  Laser-measured source–receiver distance: 3.43 m.
- Interface: USB audio interface, 48 kHz / 32-bit float, playback and capture on the same
  word clock. **No loop-back channel was recorded**, so the converter round-trip latency is
  not known separately.
- Excitation: exponential sine sweep 40 Hz – 20 kHz, 6.0 s, 20 ms raised-cosine fades,
  played once (no averaging). Capture started on the same sample as playback and ran for 10 s.

## Files
- `sweep.wav`    — the exact digital excitation that was sent to the amplifier.
- `recording.wav` — the microphone capture (same sample clock, same start sample).

## Site notes
- HVAC could not be switched off (building management). Expect broadband, low-frequency-
  weighted background noise.
- The dodecahedron's amplifier was driven fairly hot; the loudspeaker is known to produce
  audible 2nd/3rd harmonic distortion at this level.
- Room unoccupied, doors closed, seats upholstered.
