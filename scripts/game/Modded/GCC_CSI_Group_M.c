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
	override void Update()
	{
		if (!m_wGrid || !m_HUDSystem || !m_SettingsManager)
			return;

		array<int> rows = m_HUDSystem.GCC_GetGroupRows();
		if (!rows || rows == m_HUDSystem.GetLocalGroupPlayerIds())
		{
			super.Update();
			return;
		}
		if (m_aStoredGroupPlayerIDs == rows)
			return;

		m_aStoredGroupPlayerIDs = rows;
		int count;
		if (rows.Count() > 1 && m_SettingsManager.GetSettingBool(CSI_GameSettings.GROUP_VISIBLE))
			count = Math.Min(rows.Count(), MAX_PLAYER_ROWS);
		SetPlayerRowCount(count);
		foreach (int i, CSI_Player row : m_aPlayerRows)
		{
			if (row)
				row.PlayerUpdate(rows[i]);
		}
	}
}
