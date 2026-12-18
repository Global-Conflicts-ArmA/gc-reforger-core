# GC Core Dev

Shared systems, presentation and mod-pack behavior for Global Conflicts.
Core is not the full mod collection. It loads without GC Units, GC Missions,
GC Lobby, terrain packs, vehicle packs, or Realistic Combat Drones.

GC Core owns GC's customizations of third-party addon behavior and UI, including
CSI and ACE. GC Lobby owns its game-mode phases, role claims and spectator
bodies. When a customization needs Lobby state, Core reads that state when
Lobby is present and implements the third-party behavior here.

## Direct requirements

Alongside Arma Reforger, Core requires:

- **ACE All in One Dev** (`65AD7BE594439A52`), the official collection of ACE Dev
  modules. It includes ACE Core Dev and ACE Medical Core Dev
  (`6586079789278413`), along with pointing, captives, overheating and the other
  ACE systems. We use this single umbrella requirement rather than maintaining
  individual ACE dependency entries across GC projects.
- **CSI**, for GC's HUD customizations, including the compass, squad roster and radar.

ACE's collection owns the exact module list; GC inherits its Dev dependencies.
This intentionally loads the full ACE Dev suite, including modules beyond the
specific ACE features Core modifies.

Equipment, weapon, mortar, vehicle and unit overrides now belong to GC Units.
Worlds, mission headers and terrain-specific data belong to GC Missions.
Moved resources retain their GUIDs, so saved references continue to identify them
when the owning addon is loaded. Update all three Dev checkouts together.

Use GC Workshop to load/download the full collection. Workshop dependencies are
updated through the game's native dependency actions; Core runs no updater.
This branch uses the Dev identity `623555110E2B2CA1`; published release packages
are separate and are not changed by editing this checkout.

## Optional Chungus Core compatibility

Package [Global Conflicts Chungus Compatibility Dev](integrations/ChungusCore/addon.gproj)
as a separate addon. Include it in the server mod list for missions using
Chungus Core (`66D6340C1D565C98`). It depends on GC Core Dev and Chungus Core.
Leave it out of missions without Chungus Core. Loading GC Core alone does
not activate the fix.

The companion skips the custom bolt-action HUD when magazine capacity is
outside 1–128 rounds. This prevents the unresolved value of 65,535 from
creating two widgets per round. Ammo counts and reload logic are unchanged.
