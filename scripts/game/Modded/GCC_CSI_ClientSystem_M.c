modded class CSI_ClientSystem
{
	protected typename m_GCC_RosterType = "GC_SquadHudRosterComponent".ToType();
	protected typename m_GCC_SpectatorType = "GC_LobbySpectatorBodyComponent".ToType();

	// CSI derives the published role icon and rank from the local character's gear and components.
	// Keep the soldier's last values until the player controls a living soldier again.
	override protected void UpdateAllLocalPlayerValues()
	{
		if (m_GCC_RosterType && m_GCC_SpectatorType)
		{
			IEntity body = SCR_PlayerController.GetLocalMainEntity();
			if (body && (body.FindComponent(m_GCC_SpectatorType) || (ChimeraCharacter.Cast(body) && !SCR_AIDamageHandling.IsAlive(body))))
			{
				BaseGameMode mode = GetGame().GetGameMode();
				if (mode && mode.FindComponent(m_GCC_RosterType))
					return;
			}
		}
		super.UpdateAllLocalPlayerValues();
	}
}
