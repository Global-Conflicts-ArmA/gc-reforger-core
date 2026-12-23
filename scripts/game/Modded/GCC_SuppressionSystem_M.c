#ifdef GC_SUPPRESSION_ENABLE_API
modded class GC_SuppressionSystem
{
	//------------------------------------------------------------------------------------------------
	//! Query current possession at the point of use. State and body replicate independently.
	override bool IsSuppressionEnabled()
	{
		if (!super.IsSuppressionEnabled())
			return false;

#ifdef LOBBY2
		if (GC_LobbyGameMode.GetGameMode())
		{
			GC_LobbyManager manager = GC_LobbyManager.GetManager();
			if (!manager || manager.GetLobbyPhase() != SCR_EGameModeState.GAME)
				return false;

			GC_LobbyPlayerController player = GC_LobbyPlayerController.Cast(GetGame().GetPlayerController());
			return player && player.GetPlayingCharacter() != null;
		}
#endif

#ifdef PS_LOBBY
		PlayerController controller = GetGame().GetPlayerController();
		if (controller)
		{
			PS_PlayableControllerComponent playable = PS_PlayableControllerComponent.Cast(controller.FindComponent(PS_PlayableControllerComponent));
			if (playable && playable.IsSpectating())
				return false;
		}
#endif

		return true;
	}
}
#endif
