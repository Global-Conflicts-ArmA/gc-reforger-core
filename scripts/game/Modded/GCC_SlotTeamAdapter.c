//! Optional adapter instantiated by GC Lobby. CSI owns the palette and live player data.
class GCC_SlotTeamAdapter : Managed
{
	//------------------------------------------------------------------------------------------------
	static ScriptComponent GetLobby()
	{
		BaseGameMode mode = GetGame().GetGameMode();
		typename modeType = "GC_LobbyGameMode".ToType();
		typename lobbyType = "GC_LobbyManager".ToType();
		if (!mode || !modeType || !mode.IsInherited(modeType) || !lobbyType)
			return null;

		return ScriptComponent.Cast(mode.FindComponent(lobbyType));
	}

	//------------------------------------------------------------------------------------------------
	int GetTeamTint(int team)
	{
		return CSI_UIHelper.ConvertColorTeamToColor(team).PackToInt();
	}

	//------------------------------------------------------------------------------------------------
	bool ApplyTeam(int playerId, int team)
	{
		if (!Replication.IsServer() || team < CSI_EColorTeam.NONE || team > CSI_EColorTeam.YELLOW)
			return false;

		CSI_RplBroadcastManager broadcast = CSI_RplBroadcastManager.GetInstance();
		CSI_PlayerDataManager players = CSI_PlayerDataManager.GetInstance();
		if (!broadcast || !players || !players.GetPlayerData(playerId))
			return false;

		broadcast.UpdatePlayerColorTeam(playerId, team);
		return true;
	}
}

//! CSI allows team leaders to open another player's settings. Only the color controls
//! follow Lobby's narrower squad-leader policy. Keep the remaining controls intact.
modded class CSI_PlayerSettings
{
	//------------------------------------------------------------------------------------------------
	override protected void UpdateLeaderActions()
	{
		super.UpdateLeaderActions();

		ScriptComponent lobby = GCC_SlotTeamAdapter.GetLobby();
		if (!lobby)
			return;

		bool allowed;
		GetGame().GetScriptModule().Call(lobby, "CanSetPlayerTeam", false, allowed, SCR_PlayerController.GetLocalPlayerId(), m_iPlayerID);
		array<string> names = {"Red", "Blue", "Yellow", "Green", "None"};
		foreach (string name : names)
		{
			Widget button = GetRootWidget().FindAnyWidget(name);
			if (button)
				button.SetEnabled(allowed);
		}
	}
}

//! CSI's stock server RPC accepts a target ID without checking the requesting controller.
modded class CSI_RplToAuthorityManager
{
	//------------------------------------------------------------------------------------------------
	override protected void RpcAsk_UpdatePlayerColorTeam(PlayerId playerID, CSI_EColorTeam colorTeam)
	{
		ScriptComponent lobby = GCC_SlotTeamAdapter.GetLobby();
		if (lobby)
		{
			PlayerController requester = PlayerController.Cast(GetOwner());
			if (!requester)
				return;

			bool accepted;
			GetGame().GetScriptModule().Call(lobby, "TrySetPlayerTeam", false, accepted, requester.GetPlayerId(), playerID, colorTeam);
			if (!accepted)
				return;
		}

		super.RpcAsk_UpdatePlayerColorTeam(playerID, colorTeam);
	}
}
