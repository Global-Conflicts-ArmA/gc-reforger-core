modded class SCR_VonDisplay
{
	override void OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)
	{
		if(!frequency)
			return;
		
		super.OnReceive(playerId, isSenderEditor, receiver, frequency, quality);
	}
	
	//------------------------------------------------------------------------------------------------
	override protected bool UpdateTransmission(TransmissionData data, BaseTransceiver radioTransceiver, int frequency, bool IsReceiving)
	{
		bool result = super.UpdateTransmission(data, radioTransceiver, frequency, IsReceiving);

		// Additional speakers share a count widget without individual speaker labels.
		if (!result || data.m_bIsAdditional || !data.m_Widgets)
			return result;

		if (data.m_Widgets.m_wRole)
			data.m_Widgets.m_wRole.SetVisible(false);

		if (data.m_Widgets.m_wSquadLeaderIcon)
			data.m_Widgets.m_wSquadLeaderIcon.SetVisible(false);

		SCR_EditorManagerEntity editorManager = SCR_EditorManagerEntity.GetInstance();
		if (data.m_Widgets.m_wName && (!editorManager || !editorManager.IsOpened()))
			data.m_Widgets.m_wName.SetVisible(false);

		return result;
	}
}
