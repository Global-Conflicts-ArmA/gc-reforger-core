modded class CSI_HUDSystem
{
	protected typename m_GCC_RosterType = "GC_SquadHudRosterComponent".ToType();
	protected SCR_AIGroup m_GCC_LastGroup;
	protected ref array<int> m_aGCC_GroupRows;
	protected ref array<int> m_aGCC_RowBuffer = {};

	array<int> GCC_GetGroupRows()
	{
		return m_aGCC_GroupRows;
	}

	// CSI refreshes membership twice a second. Keep the retained list private to the HUD rows.
	override protected void UpdateLocalGroup()
	{
		super.UpdateLocalGroup();
		if (!m_GCC_RosterType)
			return;

		SCR_AIGroup group = m_GroupsManagerComponent.GetPlayerGroup(SCR_PlayerController.GetLocalPlayerId());
		GCC_RefreshGroupRows(group, GetLocalGroupPlayerIds());
	}

	protected void GCC_RefreshGroupRows(SCR_AIGroup group, array<int> live)
	{
		if (!group || group != m_GCC_LastGroup || !m_aGCC_GroupRows)
		{
			m_GCC_LastGroup = group;
			m_aGCC_GroupRows = live;
			return;
		}
		if (m_aGCC_GroupRows == live)
			return;

		BaseGameMode mode = GetGame().GetGameMode();
		ScriptComponent roster;
		if (mode)
			roster = ScriptComponent.Cast(mode.FindComponent(m_GCC_RosterType));
		m_aGCC_RowBuffer.Clear();
		bool hasRetained;
		foreach (int index, int id : m_aGCC_GroupRows)
		{
			if (!roster || live.Contains(id))
				continue;
			SCR_AIGroup current = m_GroupsManagerComponent.GetPlayerGroup(id);
			if (current && current != group)
				continue;
			bool retain;
			GetGame().GetScriptModule().Call(roster, "RetainMember", false, retain, group, id);
			if (!retain)
				continue;

			if (!hasRetained)
			{
				m_aGCC_RowBuffer.Copy(live);
				hasRetained = true;
			}
			m_aGCC_RowBuffer.InsertAt(id, Math.Min(index, m_aGCC_RowBuffer.Count()));
		}

		if (!hasRetained)
			m_aGCC_GroupRows = live;
		else if (!SCR_ArrayHelperT<int>.AreEqual(m_aGCC_RowBuffer, m_aGCC_GroupRows))
		{
			m_aGCC_GroupRows = {};
			m_aGCC_GroupRows.Copy(m_aGCC_RowBuffer);
		}
	}
}

modded class CSI_Group
{
	protected ref array<int> m_aGCC_Contacts = {};
	protected ref array<int> m_aGCC_Wanted = {};
	protected ref map<int, CSI_Player> m_mGCC_Rows = new map<int, CSI_Player>();
	protected ref set<int> m_sGCC_FadingOut = new set<int>();
	protected bool m_bGCC_Full;
	protected ref map<int, float> m_mGCC_Partial = new map<int, float>();

	void GCC_FollowContacts(map<int, CSI_Icon> icons)
	{
		if (m_bGCC_Full)
			return;
		foreach (int id : m_aGCC_Contacts)
		{
			CSI_Player row = m_mGCC_Rows.Get(id);
			CSI_Icon icon = icons.Get(id);
			if (!row || !icon)
				continue;
			float opacity = icon.GetRootWidget().GetOpacity();
			float previous;
			bool partial = m_mGCC_Partial.Find(id, previous);
			if ((opacity == 1 && !partial) || (partial && previous == opacity))
				continue;
			GCC_CSI_HudFade.FollowContact(row.GetRootWidget(), opacity);
			if (opacity == 1)
				m_mGCC_Partial.Remove(id);
			else
				m_mGCC_Partial.Set(id, opacity);
		}
	}

	void GCC_SetContacts(array<int> contacts)
	{
		if (SCR_ArrayHelperT<int>.AreEqual(contacts, m_aGCC_Contacts))
			return;
		m_aGCC_Contacts.Copy(contacts);
		if (!m_bGCC_Full)
			OnSettingsUpdate();
		Update();
	}

	void GCC_SetFull(bool full)
	{
		if (m_bGCC_Full == full)
			return;
		m_bGCC_Full = full;
		if (full)
		{
			foreach (int id, float opacity : m_mGCC_Partial)
			{
				CSI_Player row = m_mGCC_Rows.Get(id);
				if (row)
					GCC_CSI_HudFade.To(row.GetRootWidget(), 1);
			}
			m_mGCC_Partial.Clear();
		}
		OnSettingsUpdate();
		Update();
	}

	override void Update()
	{
		if (!m_wGrid || !m_HUDSystem || !m_SettingsManager)
			return;
		array<int> members = m_HUDSystem.GCC_GetGroupRows();
		if (!members)
			members = m_HUDSystem.GetLocalGroupPlayerIds();
		if (m_aStoredGroupPlayerIDs == members)
			return;

		m_aStoredGroupPlayerIDs = members;
		m_aGCC_Wanted.Clear();
		if (!m_SettingsManager.GetSettingBool(CSI_GameSettings.GROUP_VISIBLE))
		{
			foreach (CSI_Player existing : m_aPlayerRows)
				AnimateWidget.StopAnimation(existing.GetRootWidget(), WidgetAnimationOpacity);
			SetPlayerRowCount(0);
			m_mGCC_Partial.Clear();
			m_mGCC_Rows.Clear();
			m_sGCC_FadingOut.Clear();
			return;
		}

		foreach (int id : members)
		{
			if (!m_bGCC_Full && !m_aGCC_Contacts.Contains(id))
				continue;
			m_aGCC_Wanted.Insert(id);
			if (m_aGCC_Wanted.Count() == MAX_PLAYER_ROWS)
				break;
		}

		foreach (int id : m_aGCC_Wanted)
		{
			CSI_Player row = m_mGCC_Rows.Get(id);
			if (!row)
			{
				row = CreatePlayerRow();
				if (!row)
					continue;
				row.PlayerUpdate(id);
				m_mGCC_Rows.Set(id, row);
				row.GetRootWidget().SetOpacity(0);
			}
			else if (!m_sGCC_FadingOut.Contains(id))
				continue;
			m_sGCC_FadingOut.RemoveItem(id);
			if (m_bGCC_Full)
				GCC_CSI_HudFade.To(row.GetRootWidget(), 1);
			else
				GCC_CSI_HudFade.FollowContact(row.GetRootWidget(), 1);
		}

		// Keep departing rows in their current cells until their opacity reaches zero.
		for (int i = m_aPlayerRows.Count() - 1; i >= 0; i--)
		{
			CSI_Player row = m_aPlayerRows[i];
			int id = row.GCC_GetMemberId();
			if (m_aGCC_Wanted.Contains(id) || m_sGCC_FadingOut.Contains(id))
				continue;
			m_mGCC_Partial.Remove(id);
			m_sGCC_FadingOut.Insert(id);
			WidgetAnimationOpacity fade = GCC_CSI_HudFade.To(row.GetRootWidget(), 0);
			if (fade)
				fade.GetOnCompleted().Insert(GCC_OnRowHidden);
			else
				GCC_RemoveRow(row);
		}
		GCC_LayoutRows();
	}

	protected void GCC_OnRowHidden(WidgetAnimationBase animation)
	{
		Widget widget = animation.GetWidget();
		if (!widget)
			return;
		CSI_Player row = CSI_Player.Cast(widget.FindHandler(CSI_Player));
		if (row && m_sGCC_FadingOut.Contains(row.GCC_GetMemberId()))
		{
			GCC_RemoveRow(row);
			GCC_LayoutRows();
		}
	}

	protected void GCC_RemoveRow(CSI_Player row)
	{
		int id = row.GCC_GetMemberId();
		m_sGCC_FadingOut.RemoveItem(id);
		m_mGCC_Rows.Remove(id);
		m_mGCC_Partial.Remove(id);
		m_aPlayerRows.RemoveItemOrdered(row);
		row.GetRootWidget().RemoveFromHierarchy();
	}

	protected void GCC_LayoutRows()
	{
		if (!m_sGCC_FadingOut.IsEmpty())
			return;
		int index;
		foreach (int id : m_aGCC_Wanted)
		{
			CSI_Player row = m_mGCC_Rows.Get(id);
			if (!row)
				continue;
			GridSlot.SetRow(row.GetRootWidget(), index % GRID_ROWS);
			GridSlot.SetColumn(row.GetRootWidget(), index / GRID_ROWS);
			index++;
		}
	}

	override void HandlerDeattached(Widget w)
	{
		foreach (CSI_Player row : m_aPlayerRows)
			AnimateWidget.StopAnimation(row.GetRootWidget(), WidgetAnimationOpacity);
		m_mGCC_Partial.Clear();
		m_mGCC_Rows.Clear();
		m_sGCC_FadingOut.Clear();
		super.HandlerDeattached(w);
	}
}

modded class CSI_Player
{
	int GCC_GetMemberId()
	{
		return m_iPlayerId;
	}
}
