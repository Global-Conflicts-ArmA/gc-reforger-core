//! Optional adapter instantiated by GC Lobby. CSI owns the palette and live player data.
class GCC_SlotTeamAdapter : Managed
{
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
