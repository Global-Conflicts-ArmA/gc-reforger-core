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
  3.5 seconds. Both channels stay silent during ordinary full blackouts.
- The first two openings cap game effects and incoming voice at 15% of their previous levels.
- From the third opening, peak gain on each channel is 65% of its prior level times the square of the
  remaining blood fraction, with a 15% floor on that peak. At 80% blood,
  the peak is 41.6%. The game's low-pass filter muffles incoming voices and
  effects throughout unconsciousness, even at peak volume.
- As blood volume falls, brief dips break up incoming speech and SFX together.
  The dips deepen below 30% gain. From the third opening, audio varies between
  31.2% and 41.6% at 80% blood, and between 1.5% and 15% at 40% blood.
  The 15% floor applies to the peak before these dips.
- Waking restores the previous effects and voice levels independently.
  The effect leaves microphone transmission and music volume unchanged.

### Breathing, heartbeat and vision

While unconscious, colour starts draining below 80 mmHg diastolic and reaches grayscale at 60 mmHg. The original blood-loss effect can desaturate the view sooner. Breathing is silent during every full blackout. Regular breathing fades in over three seconds as the view opens and speeds up from 11 to 30 breaths per minute as diastolic pressure falls from 80 to 35 mmHg.

Regular breathing and the critical recording follow the opening and closing of the vision cone, use a three-second attack and release with 65% gain and stay muffled through a 650 Hz low-pass filter for the entire cycle. The heartbeat stays muffled and gets stronger as blood volume or heart rate falls. While the patient is unconscious, the bleeding overlay keeps its visuals and skips its separate 3.5-second heartbeat. The normal injury sound remains available while awake. Game effects and incoming voice keep their own filter and gain settings.

The first opening uses stock Reforger breathing. At or below 35% blood, the next full blackout stops that sample before the supplied SOUNDLAB recording takes over. Above 35%, the next blackout restores regular breathing. The automatic exertion sound shares the local dialogue channel, which is muted while unconscious to prevent duplicate breathing. This also silences other dialogue on that channel until recovery.

The local player hears faint ringing after explosive or fragmentation damage immediately precedes incapacitation. The server uses a 300 ms window to associate the hit with the knockdown. This includes grenades, artillery and other sources of those damage types. Both ringing events play at 70% of their original level before channel gain. The first tone fades in for 10 seconds, holds for 1.5 seconds and fades out over 10 seconds. The second uses a sample with a peak 13 dB lower, peaks after 3 seconds and ends 10.75 seconds into the second opening. Full blackouts silence the tone. Recovery, death and cardiac arrest cancel it.

Cardiac arrest immediately stops both breathing sources, the pulse and ringing. Vision fades to black over 0.35 seconds from its current position. Effects and incoming voice are silent until CPR or a return of circulation.

During ACE CPR, the usual cone of vision fades in and out with muffled hearing as the patient looks toward the rescuer. A sound and a subtle visual pulse follow each detected downward hand movement, with a 110 BPM fallback when animation data is unavailable. Both breathing sources stay silent throughout arrest and CPR. After ACE leaves arrest and resuscitation with a positive heart rate, normal breathing and the pulse fade in over three seconds. The beat weakens as blood volume and heart rate recover and stops on waking. If CPR ends during arrest, the view returns to black and the compression cue stops. ACE controls circulation and recovery. These effects do not change vital signs or schedule CPR.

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
- **Buddy Carry and Litter** (`6BC1A77E0D2F4C10`) adds two-person carries and a
  litter for casualties. It builds on ACE Carrying Dev and ACE Core Dev, which
  All in One Dev already includes.
- **CSI**, for GC's HUD customizations, including the compass, squad roster and radar.

Equipment, weapon, mortar, vehicle and unit overrides now belong to GC Units.
Worlds, mission headers and terrain-specific data belong to GC Missions.
Moved resources retain their GUIDs, so saved references continue to identify them
when the owning addon is loaded. Update all three Dev checkouts together.

Use GC Workshop to load/download the full collection. Workshop dependencies are
updated through the game's native dependency actions; Core runs no updater.
This branch uses the Dev identity `623555110E2B2CA1`; published release packages
are separate and are not changed by editing this checkout.
