//! Resolve the active optional Lobby without a project dependency.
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

//! Reserve a separate range for additional CSI presets. The four stock teams
//! retain their native accessibility palettes and wire values.
modded enum CSI_EColorTeam
{
	GCC_WHITE = 1000,
	GCC_AMBER = 1001,
	GCC_ORANGE = 1002,
	GCC_CYAN = 1006,
	GCC_PINK = 1007,
	GCC_PURPLE = 1008,
	GCC_GRAY = 1009,
	GCC_LIGHT_YELLOW = 1011,
	GCC_LIME = 1012,
	GCC_LIGHT_GREEN = 1013,
	GCC_TEAL = 1014,
	GCC_LIGHT_BLUE = 1015,
	GCC_LAVENDER = 1016,
	GCC_LIGHT_RED = 1017,
	GCC_LIGHT_PINK = 1018,
	GCC_BROWN = 1019
}

//! CSI has no per-team palette provider. Roster, radar and tags all call this resolver.
modded class CSI_ColorPresets
{
	static override Color GetColorTeamColor(CSI_EColorTeam colorTeam, int teamSet, int noTeamPreset, int opacity = 255)
	{
		if (colorTeam >= CSI_EColorTeam.GCC_WHITE && colorTeam <= CSI_EColorTeam.GCC_BROWN && GCC_SlotTeamAdapter.GetLobby())
		{
			Color tint = GetColor(colorTeam - 1000);
			tint.SetA(opacity / 255.0);
			return tint;
		}

		return super.GetColorTeamColor(colorTeam, teamSet, noTeamPreset, opacity);
	}
}
