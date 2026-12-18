modded class BCC_BoltAnimationComponent
{
	// Two widgets per round. Bound the HUD work even if a magazine reports
	// an invalid capacity other than Chungus Core's unresolved value of 65535.
	protected static const int GCC_MAX_HUD_ROUNDS = 128;

	//------------------------------------------------------------------------------------------------
	//! UpdateHud checks this before hiding the stock indicator or building the round column.
	override bool IsCustomHudEnabled()
	{
		if (!super.IsCustomHudEnabled())
			return false;

		int capacity = GetInternalMagCapacity();
		return capacity > 0 && capacity <= GCC_MAX_HUD_ROUNDS;
	}
}
