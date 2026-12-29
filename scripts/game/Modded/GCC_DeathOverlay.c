modded class SCR_PlayerController
{
	private Widget m_wGCCDeathOverlay;
	private static const int GCC_MESSAGE_FADE_MS = 750;
	private static const int GCC_MESSAGE_HOLD_MS = 1000;

	//------------------------------------------------------------------------------------------------
	void GCC_NotifyDeath()
	{
		if (this == GetGame().GetPlayerController())
			GCC_ShowDeathOverlay();
		else
			Rpc(GCC_RpcDo_ShowDeathOverlay);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GCC_RpcDo_ShowDeathOverlay()
	{
		GCC_ShowDeathOverlay();
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the overlay on the controller through spectator possession.
	protected void GCC_ShowDeathOverlay()
	{
		if (m_wGCCDeathOverlay || this != GetGame().GetPlayerController())
			return;

		m_wGCCDeathOverlay = GetGame().GetWorkspace().CreateWidgets("{35771B7F4ED14ECA}UI/layouts/HUD/GCC_DeathOverlay.layout");
		if (m_wGCCDeathOverlay)
			GetGame().GetCallqueue().CallLater(GCC_ShowDeathMessage, 1500);
	}

	//------------------------------------------------------------------------------------------------
	protected void GCC_ShowDeathMessage()
	{
		if (!m_wGCCDeathOverlay)
			return;

		Widget message = m_wGCCDeathOverlay.FindAnyWidget("DeathMessage");
		if (message)
		{
			message.SetOpacity(0);
			message.SetVisible(true);
			AnimateWidget.Opacity(message, 1, 1000.0 / GCC_MESSAGE_FADE_MS);
		}

		GetGame().GetCallqueue().CallLater(GCC_FadeDeathOverlay, GCC_MESSAGE_FADE_MS + GCC_MESSAGE_HOLD_MS);
	}

	//------------------------------------------------------------------------------------------------
	protected void GCC_FadeDeathOverlay()
	{
		if (!m_wGCCDeathOverlay)
			return;

		AnimateWidget.Opacity(m_wGCCDeathOverlay, 0, 1);
		GetGame().GetCallqueue().CallLater(GCC_RemoveDeathOverlay, 1000);
	}

	//------------------------------------------------------------------------------------------------
	protected void GCC_RemoveDeathOverlay()
	{
		if (m_wGCCDeathOverlay)
			m_wGCCDeathOverlay.RemoveFromHierarchy();

		m_wGCCDeathOverlay = null;
	}

	//------------------------------------------------------------------------------------------------
	void ~SCR_PlayerController()
	{
		if (!m_wGCCDeathOverlay)
			return;

		if (GetGame())
		{
			GetGame().GetCallqueue().Remove(GCC_ShowDeathMessage);
			GetGame().GetCallqueue().Remove(GCC_FadeDeathOverlay);
			GetGame().GetCallqueue().Remove(GCC_RemoveDeathOverlay);
		}

		GCC_RemoveDeathOverlay();
	}
}
