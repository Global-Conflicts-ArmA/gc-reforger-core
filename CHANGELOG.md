# GC Core changelog

## Related addon updates

### [GC Visible Tourniquets 1.0.1](https://reforger.armaplatform.com/workshop/6B3312C82A32E5CC-GCVisibleTourniquets)

The standalone addon now uses left and right footfall events for limping.
It no longer samples either foot bone or runs limp calculations on every
control update. One wrapped leg slows its own step. Two wrapped legs slow
both steps. Removing the last wrap clears the tourniquet penalty while
preserving injury effects.

- Reduced speed-limit writes and skipped footfall adjustments on remote proxies.
- Replaced 250 ms pose polling with life-state, stance, weapon and compartment events.
- Combined repeated equipment notifications and limited timestamp updates to the affected CAT.
- Paused spring simulation for resting straps. CAT digits hide beyond 16 m and return within 12 m.

These changes ship in the [standalone addon](https://github.com/reznov-tech/GC-Visible-Tourniquets/blob/ac182c1f3b12bb819ee545c0efb503e7f4d179dd/CHANGELOG.md).
This entry leaves Core's scripts and dependencies unchanged.
