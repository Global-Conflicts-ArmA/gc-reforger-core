modded class SCR_WeaponSwitchingBaseUI
{
	protected const int GCC_NUMBER_HOLD_MS = 300;

	[Attribute("0", UIWidgets.CheckBox, "Show the quick bar only when a numbered slot is held.")]
	protected bool m_bGCCNumberHoldShowsBar;
	protected bool m_bGCCNumberGesture;

	bool GCC_IsNumberedSlotSelection()
	{
		return m_bGCCNumberGesture;
	}

	override protected void Action_SwitchSlot(float value = 0.0, EActionTrigger reason = 0)
	{
		if (!m_bGCCNumberHoldShowsBar || s_bOpened)
		{
			super.Action_SwitchSlot(value, reason);
			return;
		}

		m_bGCCNumberGesture = true;
		super.Action_SwitchSlot(value, reason);
		if (s_bOpened)
			GetGame().GetCallqueue().CallLater(GCC_RevealHeldBar, GCC_NUMBER_HOLD_MS);
		else
			m_bGCCNumberGesture = false;
	}

	override void OpenQuickSlots()
	{
		if (m_bGCCNumberHoldShowsBar && !s_bOpened)
			GCC_SetBarVisible(!m_bGCCNumberGesture);
		super.OpenQuickSlots();
	}

	protected void GCC_RevealHeldBar()
	{
		if (m_bGCCNumberGesture && s_bOpened && s_WeaponSwitchingUI == this)
			GCC_SetBarVisible(true);
	}

	override void CloseQuickSlots()
	{
		if (m_bGCCNumberGesture)
		{
			GetGame().GetCallqueue().Remove(GCC_RevealHeldBar);
			m_bGCCNumberGesture = false;
			GCC_SetBarVisible(false);
		}
		// Native release still equips the selected slot, including on a short tap.
		super.CloseQuickSlots();
	}

	protected void GCC_SetBarVisible(bool visible)
	{
		if (!m_wRoot)
			return;
		Widget slots = m_wRoot.FindAnyWidget("QuickSlots");
		if (slots)
			slots.SetVisible(visible);
	}

	override event void OnStopDraw(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(GCC_RevealHeldBar);
		m_bGCCNumberGesture = false;
		super.OnStopDraw(owner);
	}
}

// The stock context owns countdowns and rearming when a hint becomes unavailable.
modded class SCR_AvailableActionContext
{
	void GCC_ResetRhsHint(bool equipmentChanged)
	{
		switch (m_sAction)
		{
			case "RHS_HearingProtectionCycle":
			case "RHS_CharacterNightVisionAction":
			case "RHS_CharacterToggleNVGIlluminator":
			case "RHS_CharacterGainControllAction":
			case "RHS_CharacterGainResetAction":
				if (equipmentChanged)
					return;
				break;
			case "RHS_CharacterOpenRadial":
			case "RHS_LightDeviceToggle":
			case "RHS_LightDeviceCycle":
			case "RHS_LightDeviceHold":
			case "RHS_LaserDeviceToggle":
			case "RHS_LaserDeviceCycle":
			case "RHS_LaserDeviceHold":
			case "RHS_WeaponDeviceSelect":
				break;
			default:
				return;
		}

		m_iTimeToShow = 0;
		m_iTimeForHide = 5000;
		ResetTimers();
	}
}

// Filter the resolved hints so controller and mod-pack variants use the same HUD policy.
modded class SCR_AvailableActionsDisplay
{
	override event void DisplayInit(IEntity owner)
	{
		super.DisplayInit(owner);
		GCC_ResetRhsHints(false);
	}

	void GCC_ResetRhsHints(bool equipmentChanged)
	{
		foreach (SCR_AvailableActionContext hint : m_aActions)
		{
			if (hint)
				hint.GCC_ResetRhsHint(equipmentChanged);
		}
	}

	override protected int GetAvailableActions(notnull SCR_AvailableActionsConditionData data, array<ref SCR_AvailableActionContext> inActions, out array<SCR_AvailableActionContext> outActions, float timeSlice)
	{
		int count = super.GetAvailableActions(data, inActions, outActions, timeSlice);
		if (count <= 0)
			return count;

		SCR_WeaponSwitchingBaseUI bar = SCR_WeaponSwitchingBaseUI.GetWeaponSwitchingBaseUI();
		bool numberedSelection = bar && bar.GCC_IsNumberedSlotSelection();
		for (int i = count - 1; i >= 0; i--)
		{
			string action = outActions[i].GetActionName();
			// Other contextual hints share the weapon-switching binding.
			bool openQuickSlots = action == "Inventory_WeaponSwitching" && outActions[i].GetUIName() == "#AR-ControlsHint_OpenQuickSlot";
			bool numberedSlotHint = numberedSelection && (action == "CharacterUnequipItem" || action == "CharacterDropItem");
			if (openQuickSlots || numberedSlotHint || action == "CharacterInspect" || action == "CharacterSprintToggle")
				outActions.RemoveOrdered(i);
		}
		return outActions.Count();
	}
}
