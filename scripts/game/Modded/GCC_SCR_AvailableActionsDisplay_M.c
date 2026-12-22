modded class SCR_AvailableActionContext
{
	// Keep the native conditions, inactive-action reset and HUD fade.
	void GCC_StartHintWindow()
	{
		// Match individual HUD prompts because other hints share their bindings.
		if (m_sTag == "INSPECT_CURRENTLY_HELD_ITEM" ||
			m_sTag == "CHARACTER_SPRINT_PERSISTENT" ||
			m_sTag == "QUICKSLOT_OPEN" ||
			m_sAction == "Pronto_LockHold")
		{
			m_bEnabled = false;
			return;
		}

		m_iTimeToShow = 0;
		m_iTimeForHide = 5000;
		ResetTimers();
	}
}

modded class SCR_AvailableActionsDisplay
{
	protected IEntity m_GCCLastCharacter;
	protected IEntity m_GCCLastHeldItem;

	override event void DisplayStartDraw(IEntity owner)
	{
		super.DisplayStartDraw(owner);
		m_GCCLastCharacter = null;
		m_GCCLastHeldItem = null;
		GCC_StartHintWindows();
	}

	protected void GCC_StartHintWindows()
	{
		foreach (SCR_AvailableActionContext hint : m_aActions)
		{
			if (hint)
				hint.GCC_StartHintWindow();
		}
	}

	override protected int GetAvailableActions(notnull SCR_AvailableActionsConditionData data, array<ref SCR_AvailableActionContext> inActions, out array<SCR_AvailableActionContext> outActions, float timeSlice)
	{
		// Adjacent items can have identical active controls. Follow the same
		// held-item precedence as SCR_HeldItemAvailableActionContext.
		IEntity character = data.GetCharacter();
		IEntity held = data.GetHeldGadget();
		if (!held)
			held = data.GetCurrentWeaponEntity();

		if (character != m_GCCLastCharacter || (held && held != m_GCCLastHeldItem))
			GCC_StartHintWindows();

		m_GCCLastCharacter = character;
		m_GCCLastHeldItem = held;
		return super.GetAvailableActions(data, inActions, outActions, timeSlice);
	}
}
