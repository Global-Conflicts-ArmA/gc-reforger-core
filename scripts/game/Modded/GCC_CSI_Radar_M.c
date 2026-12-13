modded class CSI_Radar
{
	// Core also loads without Lobby. Resolve its opt-in types once per HUD.
	protected typename m_GCC_SpectatorBody = "GC_LobbySpectatorBodyComponent".ToType();
	protected typename m_GCC_LobbyMode = "GC_LobbyGameMode".ToType();

	// CSI draws squad members directly from their controlled entities, independently of HUD tags.
	override protected CSI_Icon GetOrCreateRadarIcon(PlayerId playerID)
	{
		if (m_GCC_SpectatorBody && m_GCC_LobbyMode)
		{
			IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerID);
			if (body && body.FindComponent(m_GCC_SpectatorBody) && GetGame().GetGameMode()
				&& GetGame().GetGameMode().IsInherited(m_GCC_LobbyMode))
			{
				RemoveRadarIcon(playerID);
				return null;
			}
		}

		return super.GetOrCreateRadarIcon(playerID);
	}
}
