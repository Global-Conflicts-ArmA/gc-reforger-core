//! ACE checks body distance inside this container, with no visibility policy invoker.
//! The briefing menu can reopen during play, so only the live mode state opts in.
modded class ACE_Finger_MapUIPointerContainer
{
	protected ACE_Finger_MapPointer m_GCC_HeldBriefingPointer;

	//------------------------------------------------------------------------------------------------
	protected bool GCC_IsLobbyBriefing()
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		return mode && typename.EnumToString(SCR_EGameModeState, mode.GetState()) == "BRIEFING"
			&& GCC_SlotTeamAdapter.GetLobby();
	}

	//------------------------------------------------------------------------------------------------
	override protected bool ShouldPointerBeVisible(ACE_Finger_MapPointer ptr)
	{
		if (!GCC_IsLobbyBriefing())
			return super.ShouldPointerBeVisible(ptr);

		SCR_FactionManager factions = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		int viewerId = SCR_PlayerController.GetLocalPlayerId();
		if (!factions || viewerId <= 0 || !ptr || ptr.GetOwnerPlayerID() <= 0)
			return false;

		Faction viewer = factions.GetPlayerFaction(viewerId);
		return viewer && viewer == factions.GetPlayerFaction(ptr.GetOwnerPlayerID());
	}

	//------------------------------------------------------------------------------------------------
	override protected void PointerOnAction(float value, EActionTrigger reason)
	{
		super.PointerOnAction(value, reason);
		if (GCC_IsLobbyBriefing())
			m_GCC_HeldBriefingPointer = ACE_Finger_MapPointer.GetLocalInstance();
	}

	//------------------------------------------------------------------------------------------------
	override protected void PointerOffAction(float value, EActionTrigger reason)
	{
		m_GCC_HeldBriefingPointer = null;
		super.PointerOffAction(value, reason);
	}

	//------------------------------------------------------------------------------------------------
	//! ACE removes its release listener on close. Finish a held press before losing it,
	//! even when the server has not echoed the initial toggle yet.
	protected void GCC_EndBriefingPress()
	{
		if (m_GCC_HeldBriefingPointer && m_GCC_HeldBriefingPointer == ACE_Finger_MapPointer.GetLocalInstance())
			super.PointerOffAction(0, EActionTrigger.UP);

		m_GCC_HeldBriefingPointer = null;
	}

	//------------------------------------------------------------------------------------------------
	override void Update(float timeSlice)
	{
		if (m_GCC_HeldBriefingPointer && !GCC_IsLobbyBriefing())
			GCC_EndBriefingPress();

		super.Update(timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnMapClose(MapConfiguration config)
	{
		GCC_EndBriefingPress();
		super.OnMapClose(config);
	}
}
