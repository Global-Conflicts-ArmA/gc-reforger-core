# GC Core changelog

## Performance update — [GC Visible Tourniquets 1.0.1](https://reforger.armaplatform.com/workshop/6B3312C82A32E5CC-GCVisibleTourniquets)

- **Limping.** Removed the `OnApplyControls` override and both foot bone reads. Only characters with a leg tourniquet listen for left and right footfalls. A wrapped leg slows its own step, and the step penalty clears after 150 ms.
- **Movement speed.** Skipped redundant `SetSpeedLimit` calls and stopped applying footfall adjustments to remote proxies. Removing the last tourniquet preserves injury penalties.
- **Uniform fit.** Replaced 250 ms pose checks with events for life state, stance, weapon changes and entering or leaving compartments.
- **Equipment and timestamps.** Combined repeated equipment notifications into one fit check. Replicated application times update only the affected CAT.
- **CAT visuals.** Resting straps pause spring simulation and wake on footsteps. Timestamp digits hide beyond 16 m and return inside 12 m. A 500 ms client check still handles camera distance and movement without footsteps.

Core loads the [standalone addon](https://github.com/reznov-tech/GC-Visible-Tourniquets/blob/ac182c1f3b12bb819ee545c0efb503e7f4d179dd/CHANGELOG.md) as a dependency. The performance changes run in that addon.
