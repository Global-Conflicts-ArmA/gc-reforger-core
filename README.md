# GC Core Dev

Shared systems, presentation and mod-pack behavior for Global Conflicts.
Core is not the full mod collection. It loads without GC Units, GC Missions,
GC Lobby, terrain packs, vehicle packs, or Realistic Combat Drones.

GC Core owns GC's customizations of third-party addon behavior and UI, including
CSI and ACE. GC Lobby owns its game-mode phases, role claims and spectator
bodies. When a customization needs Lobby state, Core reads that state when
Lobby is present and implements the third-party behavior here.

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
- [**GC Visible Tourniquets**](https://reforger.armaplatform.com/workshop/6B3312C82A32E5CC-GCVisibleTourniquets)
  (`6B3312C82A32E5CC`) shows applied tourniquets on arms and thighs, records the
  application time on CATs and slows movement while a leg tourniquet is fitted.

Equipment, weapon, mortar, vehicle and unit overrides now belong to GC Units.
Worlds, mission headers and terrain-specific data belong to GC Missions.
Moved resources retain their GUIDs, so saved references continue to identify them
when the owning addon is loaded. Update all three Dev checkouts together.

Use GC Workshop to load/download the full collection. Workshop dependencies are
updated through the game's native dependency actions; Core runs no updater.
This branch uses the Dev identity `623555110E2B2CA1`; published release packages
are separate and are not changed by editing this checkout.
