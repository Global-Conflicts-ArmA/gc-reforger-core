# GC Core Dev

Shared systems, presentation and mod-pack behavior for Global Conflicts.
Core is not the full mod collection. It loads without GC Units, GC Missions,
GC Lobby, terrain packs, vehicle packs, or Realistic Combat Drones.

GC Core owns GC's customizations of third-party addon behavior and UI, including
CSI and ACE. GC Lobby owns its game-mode phases, role claims and spectator
bodies. When a customization needs Lobby state, Core reads that state when
Lobby is present and implements the third-party behavior here.

## ACE unconscious screen effect

GC Core updates Reforger's existing unconscious overlay using ACE Medical
Circulation Dev, included in ACE All in One Dev. It changes the local player's
vision, game effects (SFX) and incoming voice chat without changing medical
state or wake-up timing.
Load only one copy of the effect. Leave the standalone Unconscious Audio test
addon disabled when using this build.

- On incapacitation, vision cuts to black and both SFX and incoming voice
  chat drop to zero immediately.
  The first blackout lasts 1.25 seconds. Vision and sound then fade in together
  over 10 seconds.
- The view stays open for 1.5 seconds before fading to black over 10 seconds.
  Each later blackout lasts 0.5–2.5 seconds at normal pressure (1.5 seconds
  on average), followed by another 10-second opening.
- As mean arterial pressure falls from ACE's normal value to its critical
  threshold, up to 3 seconds are added. Each later blackout is capped at
  3.5 seconds. Both channels stay silent throughout every full blackout.
- Peak gain on each channel is 65% of its prior level times the square of the
  remaining blood fraction, with a 15% floor on that peak. At 80% blood,
  the peak is 41.6%. The game's low-pass filter muffles incoming voices and
  effects throughout unconsciousness, even at peak volume.
- As blood volume falls, brief dips break up incoming speech and SFX together.
  The dips deepen below 30% gain. With the view open, audio varies between
  31.2% and 41.6% at 80% blood, and between 1.5% and 15% at 40% blood.
  The 15% floor applies to the peak before these dips.
- Waking restores the previous effects and voice levels independently.
  The effect leaves microphone transmission and music volume unchanged.

### Breathing, heartbeat and vision

While unconscious, colour starts draining below 80 mmHg diastolic and reaches grayscale at 60 mmHg. The original blood-loss effect can desaturate the view sooner. Breathing is silent during every full blackout. It fades in with vision over 10 seconds and speeds up from 11 to 30 breaths per minute as diastolic pressure falls from 80 to 35 mmHg.

If blood falls below 35% during a fade or while the view is open, regular breathing continues until full black. The effect checks blood volume throughout the blackout. If it is still below 35% when vision starts returning, the supplied SOUNDLAB recording fades in with the picture. Recovery to 35% or higher cancels a pending change or blends back to regular breathing over 1.6 seconds. The heartbeat follows ACE heart rate, with a stronger screen pulse at lower rates and a heavier beat below 60 bpm. Cardiac arrest silences both sounds. No simulated vitals or test display are included.

## Optional GC Suppression integration

With GC Suppression builds that define `GC_SUPPRESSION_ENABLE_API`, Core
restricts suppression in GC Lobby to a living player controlling a playable
character during GAME. Core checks the current phase and possession when
suppression runs. It never changes the client's explicit `SetEnabled` choice.
Outside GC Lobby the original switch applies, with spectator exclusion for
Playable Selector when present. Older Suppression builds retain their own behavior.

## Direct requirements

Alongside Arma Reforger, Core requires:

- **ACE All in One Dev** (`65AD7BE594439A52`), the official collection of ACE Dev
  modules. It includes ACE Core Dev and ACE Medical Core Dev
  (`6586079789278413`), along with pointing, captives, overheating and the other
  ACE systems.
- **ACE Wirecutters Dev** (`6A6B47EE931B1A21`) and **ACE Medical AI Dev**
  (`6A1AF6DD9938A580`) supplement All in One Dev 1.5.44.
- **CSI**, for GC's HUD customizations, including the compass, squad roster and radar.

Equipment, weapon, mortar, vehicle and unit overrides now belong to GC Units.
Worlds, mission headers and terrain-specific data belong to GC Missions.
Moved resources retain their GUIDs, so saved references continue to identify them
when the owning addon is loaded. Update all three Dev checkouts together.

Use GC Workshop to load/download the full collection. Workshop dependencies are
updated through the game's native dependency actions; Core runs no updater.
This branch uses the Dev identity `623555110E2B2CA1`; published release packages
are separate and are not changed by editing this checkout.
