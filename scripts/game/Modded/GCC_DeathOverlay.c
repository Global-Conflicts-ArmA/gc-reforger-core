modded class SCR_PlayerController
{
	private Widget m_wGCCDeathOverlay;
	private int m_iGCCPausedAudio;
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
		if (m_iGCCPausedAudio || m_wGCCDeathOverlay || this != GetGame().GetPlayerController())
			return;

		m_wGCCDeathOverlay = GetGame().GetWorkspace().CreateWidgets("{35771B7F4ED14ECA}UI/layouts/HUD/GCC_DeathOverlay.layout");
		if (!m_wGCCDeathOverlay)
			return;

		// Pause the local mix without overwriting the player's volume settings.
		m_iGCCPausedAudio = (1 << AudioSystem.SFX) | (1 << AudioSystem.Music) | (1 << AudioSystem.VoiceChat)
			| (1 << AudioSystem.Dialog) | (1 << AudioSystem.UI);
		AudioSystem.Pause(m_iGCCPausedAudio);
		GetGame().GetCallqueue().CallLater(GCC_ShowDeathMessage, 1500);
	}

	//------------------------------------------------------------------------------------------------
	protected void GCC_ShowDeathMessage()
	{
		if (!m_wGCCDeathOverlay)
		{
			GCC_ResumeDeathAudio();
			return;
		}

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
	protected void GCC_ResumeDeathAudio()
	{
		if (!m_iGCCPausedAudio)
			return;

		AudioSystem.Resume(m_iGCCPausedAudio);
		m_iGCCPausedAudio = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void GCC_FadeDeathOverlay()
	{
		GCC_ResumeDeathAudio();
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
		if (!m_wGCCDeathOverlay && !m_iGCCPausedAudio)
			return;

		if (GetGame())
		{
			GCC_ResumeDeathAudio();
			GetGame().GetCallqueue().Remove(GCC_ShowDeathMessage);
			GetGame().GetCallqueue().Remove(GCC_FadeDeathOverlay);
			GetGame().GetCallqueue().Remove(GCC_RemoveDeathOverlay);
		}

		GCC_RemoveDeathOverlay();
	}
}
