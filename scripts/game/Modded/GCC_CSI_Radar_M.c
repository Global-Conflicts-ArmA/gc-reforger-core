modded class CSI_Radar
{
	protected static const float GCC_CONTACT_CHECK_SECONDS = 0.1;
	protected Widget m_GCC_Ring;
	protected CSI_Group m_GCC_Group;
	protected ref array<int> m_aGCC_Contacts = {};
	protected float m_fGCC_MaxOpacity;
	protected float m_fGCC_CheckIn;

	void GCC_BindRing(Widget ring, CSI_Group group = null)
	{
		m_GCC_Ring = ring;
		m_GCC_Group = group;
		m_fGCC_MaxOpacity = 0;
		m_fGCC_CheckIn = 0;
		if (ring)
		{
			AnimateWidget.StopAnimation(ring, WidgetAnimationOpacity);
			ring.SetOpacity(0);
		}
	}

	override void Update(float timeSlice)
	{
		super.Update(timeSlice);
		if (!m_GCC_Ring && !m_GCC_Group)
			return;

		m_fGCC_CheckIn -= timeSlice;
		if (m_fGCC_CheckIn > 0)
			return;
		m_fGCC_CheckIn = GCC_CONTACT_CHECK_SECONDS;
		GCC_UpdateRing();
	}

	protected void GCC_UpdateRing()
	{
		float maxOpacity;
		m_aGCC_Contacts.Clear();
		if (!m_mRadarIcons.IsEmpty())
		{
			int localId = SCR_PlayerController.GetLocalPlayerId();
			foreach (int id, CSI_Icon icon : m_mRadarIcons)
			{
				if (id == localId || !icon)
					continue;
				Widget contact = icon.GetRootWidget();
				if (!contact || !contact.IsVisibleInHierarchy())
					continue;
				float opacity = contact.GetOpacity();
				if (opacity <= 0)
					continue;
				m_aGCC_Contacts.Insert(id);
				maxOpacity = Math.Max(maxOpacity, opacity);
			}
		}
		if (m_GCC_Group)
		{
			m_GCC_Group.GCC_SetContacts(m_aGCC_Contacts);
			m_GCC_Group.GCC_FollowContacts(m_mRadarIcons);
		}
		if (!m_GCC_Ring || maxOpacity == m_fGCC_MaxOpacity)
			return;
		if ((maxOpacity > 0 && maxOpacity < 1) || (m_fGCC_MaxOpacity > 0 && m_fGCC_MaxOpacity < 1))
			GCC_CSI_HudFade.FollowContact(m_GCC_Ring, maxOpacity);
		else
			GCC_CSI_HudFade.To(m_GCC_Ring, maxOpacity);
		m_fGCC_MaxOpacity = maxOpacity;
	}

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
