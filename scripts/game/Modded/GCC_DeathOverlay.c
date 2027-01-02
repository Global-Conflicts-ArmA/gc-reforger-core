modded class SCR_PlayerController
{
	private Widget m_wGCCDeathOverlay;
	private int m_iGCCPausedAudio;
	private vector m_aGCCDeathView[4];
	private SCR_ManualCamera m_GCCDeathCamera;
	private static const float GCC_DEATH_VIEW_DISTANCE = 8;
	private static const float GCC_VEHICLE_VIEW_DISTANCE = 5;
	private static const int GCC_MESSAGE_FADE_MS = 750;
	private static const int GCC_MESSAGE_HOLD_MS = 1000;

	//------------------------------------------------------------------------------------------------
	void GCC_NotifyDeath(vector deathPosition, float deathYaw, bool inVehicle)
	{
		if (this == GetGame().GetPlayerController())
			GCC_ShowDeathOverlay(deathPosition, deathYaw, inVehicle);
		else
			Rpc(GCC_RpcDo_ShowDeathOverlay, deathPosition, deathYaw, inVehicle);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GCC_RpcDo_ShowDeathOverlay(vector deathPosition, float deathYaw, bool inVehicle)
	{
		GCC_ShowDeathOverlay(deathPosition, deathYaw, inVehicle);
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the overlay on the controller through spectator possession.
	protected void GCC_ShowDeathOverlay(vector deathPosition, float deathYaw, bool inVehicle)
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

		// Measure along the sight line so the death point stays centered at any heading.
		Math3D.AnglesToMatrix(Vector(deathYaw, -45, 0), m_aGCCDeathView);
		float distance = GCC_DEATH_VIEW_DISTANCE;
		if (inVehicle)
			distance = GCC_VEHICLE_VIEW_DISTANCE;

		m_aGCCDeathView[3] = deathPosition - m_aGCCDeathView[2] * distance;
		GetGame().GetCallqueue().CallLater(GCC_SetupDeathView, 50, true);
		GetGame().GetCallqueue().CallLater(GCC_ShowDeathMessage, 1500);
	}

	//------------------------------------------------------------------------------------------------
	//! Lobby creates its camera asynchronously and may also request an initial jump.
	//! Keep Lobby optional for Core and never take over restricted teammate views.
	protected void GCC_SetupDeathView()
	{
		if (!m_wGCCDeathOverlay || this != GetGame().GetPlayerController())
		{
			GetGame().GetCallqueue().Remove(GCC_SetupDeathView);
			return;
		}

		CameraManager manager = GetGame().GetCameraManager();
		if (!manager)
			return;

		SCR_ManualCamera camera = SCR_ManualCamera.Cast(manager.CurrentCamera());
		if (!camera || camera.GetParent())
			return;

		if (camera != m_GCCDeathCamera)
		{
			if (camera.Type().ToString() != "GC_SpectatorManualCamera")
				return;

			bool restricted;
			ScriptModule scripts = GetGame().GetScriptModule();
			if (!scripts.Call(camera, "IsTeamView", false, restricted) || restricted)
			{
				GetGame().GetCallqueue().Remove(GCC_SetupDeathView);
				return;
			}

			m_GCCDeathCamera = camera;
			if (Type().ToString() == "GC_LobbyPlayerController")
				scripts.Call(this, "GC_CancelSpectatorPlayerJump", false, null);
		}

		camera.SetWorldTransform(m_aGCCDeathView);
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
	protected void GCC_ResumeDeathAudio(bool keepVoicePaused = false)
	{
		if (!m_iGCCPausedAudio)
			return;

		int channels = m_iGCCPausedAudio;
		if (keepVoicePaused)
			channels &= ~(1 << AudioSystem.VoiceChat);

		if (channels)
		{
			AudioSystem.Resume(channels);
			m_iGCCPausedAudio &= ~channels;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GCC_FadeDeathOverlay()
	{
		if (!m_wGCCDeathOverlay)
		{
			GCC_ResumeDeathAudio();
			return;
		}

		// Restore the environment first. Incoming speech waits until the view is clear.
		GCC_ResumeDeathAudio(true);
		AnimateWidget.Opacity(m_wGCCDeathOverlay, 0, 1);
		GetGame().GetCallqueue().CallLater(GCC_RemoveDeathOverlay, 1000);
	}

	//------------------------------------------------------------------------------------------------
	protected void GCC_RemoveDeathOverlay()
	{
		if (GetGame())
			GetGame().GetCallqueue().Remove(GCC_SetupDeathView);

		m_GCCDeathCamera = null;
		if (m_wGCCDeathOverlay)
			m_wGCCDeathOverlay.RemoveFromHierarchy();

		m_wGCCDeathOverlay = null;
		if (GetGame())
			GCC_ResumeDeathAudio();
	}

	//------------------------------------------------------------------------------------------------
	void ~SCR_PlayerController()
	{
		if (!m_wGCCDeathOverlay && !m_iGCCPausedAudio)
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
