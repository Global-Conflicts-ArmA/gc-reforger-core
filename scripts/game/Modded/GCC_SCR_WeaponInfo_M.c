modded class SCR_WeaponInfo
{
	protected const float GCC_INDICATOR_HOLD_SECONDS = 2.0;
	protected const float GCC_RELOAD_HOLD_SECONDS = 3.0;

	[Attribute("0", UIWidgets.CheckBox, "Show each weapon readout briefly after its corresponding input.")]
	protected bool m_bGCCUseTimedWeaponIndicators;
	protected InputManager m_GCCWeaponInput;
	protected float m_fGCCMagazineTime;
	protected float m_fGCCFireModeTime;
	protected float m_fGCCZeroingTime;
	protected float m_fGCCDeviceTime;
	protected SCR_InfoDisplay m_GCCDeviceDisplay;
	protected Widget m_wGCCDeviceContent;
	protected const string GCC_HEARING_ACTION = "RHS_HearingProtectionCycle";
	protected SCR_InfoDisplay m_GCCHearingDisplay;
	protected Widget m_wGCCHearingContent;
	protected float m_fGCCHearingTime;
	protected static const ref array<string> GCC_DEVICE_ACTIONS = {
		"RHS_LaserDeviceToggle", "RHS_LaserDeviceCycle", "RHS_LaserDeviceHold",
		"RHS_LightDeviceToggle", "RHS_LightDeviceCycle", "RHS_LightDeviceHold", "RHS_WeaponDeviceSelect"
	};

	override protected void DisplayStartDraw(IEntity owner)
	{
		super.DisplayStartDraw(owner);
		if (!m_bGCCUseTimedWeaponIndicators || !m_Widgets)
			return;

		if (m_Widgets.m_wOptics)
			m_Widgets.m_wOptics.SetOpacity(0);
		if (m_Widgets.m_wAmmoType)
			m_Widgets.m_wAmmoType.SetOpacity(0);
		if (m_Widgets.m_wWeaponNameAndCaliber)
			m_Widgets.m_wWeaponNameAndCaliber.SetOpacity(0);
		GCC_HideWeaponPanel();
		m_GCCWeaponInput = GetGame().GetInputManager();
		if (m_GCCWeaponInput)
		{
			m_GCCWeaponInput.AddActionListener("CharacterReload", EActionTrigger.DOWN, GCC_OnReloadPressed);
			m_GCCWeaponInput.AddActionListener("CharacterNextFireMode", EActionTrigger.DOWN, GCC_OnFireModePressed);
			m_GCCWeaponInput.AddActionListener("WeaponZeroing", EActionTrigger.VALUE, GCC_OnZeroingInput);
			m_GCCWeaponInput.AddActionListener("WeaponZeroingADS", EActionTrigger.VALUE, GCC_OnZeroingInput);
			// RHS lives on the player controller, independently of this character panel.
			typename deviceType = "RHS_WeaponDeviceDisplay".ToType();
			SCR_HUDManagerComponent hud = SCR_HUDManagerComponent.GetHUDManager();
			if (deviceType && hud)
			{
				m_GCCDeviceDisplay = hud.FindInfoDisplay(deviceType);
				foreach (string action : GCC_DEVICE_ACTIONS)
					m_GCCWeaponInput.AddActionListener(action, EActionTrigger.DOWN, GCC_OnDeviceInput);
			}
			typename hearingType = "RHS_HearingProtectionDisplay".ToType();
			if (hearingType && hud)
			{
				m_GCCHearingDisplay = hud.FindInfoDisplay(hearingType);
				if (m_GCCHearingDisplay)
					m_GCCWeaponInput.AddActionListener(GCC_HEARING_ACTION, EActionTrigger.DOWN, GCC_OnHearingInput);
			}
		}
	}

	override protected void DisplayStopDraw(IEntity owner)
	{
		if (m_GCCWeaponInput)
		{
			if (m_GCCHearingDisplay)
				m_GCCWeaponInput.RemoveActionListener(GCC_HEARING_ACTION, EActionTrigger.DOWN, GCC_OnHearingInput);
			foreach (string action : GCC_DEVICE_ACTIONS)
				m_GCCWeaponInput.RemoveActionListener(action, EActionTrigger.DOWN, GCC_OnDeviceInput);
			m_GCCWeaponInput.RemoveActionListener("CharacterReload", EActionTrigger.DOWN, GCC_OnReloadPressed);
			m_GCCWeaponInput.RemoveActionListener("CharacterNextFireMode", EActionTrigger.DOWN, GCC_OnFireModePressed);
			m_GCCWeaponInput.RemoveActionListener("WeaponZeroing", EActionTrigger.VALUE, GCC_OnZeroingInput);
			m_GCCWeaponInput.RemoveActionListener("WeaponZeroingADS", EActionTrigger.VALUE, GCC_OnZeroingInput);
			m_GCCWeaponInput = null;
		}
		if (m_wGCCDeviceContent)
			GCC_SetIndicatorOpacity(m_wGCCDeviceContent, 1);
		m_wGCCDeviceContent = null;
		m_GCCDeviceDisplay = null;
		m_fGCCDeviceTime = 0;
		if (m_wGCCHearingContent)
			GCC_SetIndicatorOpacity(m_wGCCHearingContent, 1);
		m_wGCCHearingContent = null;
		m_GCCHearingDisplay = null;
		m_fGCCHearingTime = 0;
		super.DisplayStopDraw(owner);
	}

	override protected void OnWeaponChanged(BaseWeaponComponent weapon, BaseWeaponComponent prevWeapon)
	{
		BaseWeaponComponent previous;
		if (m_WeaponState)
			previous = m_WeaponState.m_Weapon;
		super.OnWeaponChanged(weapon, prevWeapon);
		if (!m_GCCWeaponInput || (m_WeaponState && previous == m_WeaponState.m_Weapon))
			return;

		GCC_HideWeaponPanel();
		// Two successive items can share the same active hint contexts.
		if (!m_GCCDeviceDisplay || !m_WeaponState || !m_WeaponState.m_Weapon)
			return;

		SCR_HUDManagerComponent hud = SCR_HUDManagerComponent.GetHUDManager();
		if (!hud)
			return;
		SCR_AvailableActionsDisplay hints = SCR_AvailableActionsDisplay.Cast(hud.FindInfoDisplay(SCR_AvailableActionsDisplay));
		if (hints)
			hints.GCC_ResetRhsHints(true);
	}

	override protected void DisplayOnSuspended()
	{
		super.DisplayOnSuspended();
		if (m_GCCWeaponInput)
			GCC_HideWeaponPanel();
	}

	protected void GCC_HideWeaponPanel()
	{
		m_fGCCDeviceTime = 0;
		if (m_wGCCDeviceContent)
			GCC_SetIndicatorOpacity(m_wGCCDeviceContent, 0);
		m_fGCCMagazineTime = 0;
		m_fGCCFireModeTime = 0;
		m_fGCCZeroingTime = 0;
		m_Widgets.m_wWeaponInfoPanel.SetVisible(false);
		m_Widgets.m_wWeaponInfoPanel.SetOpacity(1);
		GCC_SetIndicatorOpacity(m_Widgets.m_wMagazineIndicator, 0);
		GCC_SetIndicatorOpacity(m_Widgets.m_wMagCount, 0);
		GCC_SetIndicatorOpacity(m_Widgets.m_wFiremode, 0);
		GCC_SetIndicatorOpacity(m_Widgets.m_wZeroing, 0);
	}

	protected void GCC_SetIndicatorOpacity(Widget widget, float opacity)
	{
		AnimateWidget.StopAnimation(widget, WidgetAnimationOpacity);
		widget.SetOpacity(opacity);
	}

	protected bool GCC_IsBrowsing()
	{
		return m_WeaponState.m_bInInspectionMode || SCR_WeaponSwitchingBaseUI.s_bOpened
			|| m_MenuManager.IsAnyMenuOpen() || m_MenuManager.IsAnyDialogOpen();
	}

	protected void GCC_OnZeroingInput(float value)
	{
		if (value != 0 && m_WeaponState && m_WeaponState.m_iZeroing > 0)
			GCC_ShowWeaponIndicator(EWeaponFeature.ZEROING);
	}

	protected void GCC_OnReloadPressed()
	{
		GCC_ShowWeaponIndicator(EWeaponFeature.MAGAZINE);
	}

	protected void GCC_OnDeviceInput()
	{
		if (!m_wGCCDeviceContent || !m_WeaponState || GCC_IsBrowsing())
			return;

		m_fGCCDeviceTime = GCC_INDICATOR_HOLD_SECONDS;
		GCC_SetIndicatorOpacity(m_wGCCDeviceContent, 1);
	}

	protected void GCC_OnHearingInput()
	{
		if (!m_wGCCHearingContent || m_MenuManager.IsAnyMenuOpen() || m_MenuManager.IsAnyDialogOpen())
			return;

		m_fGCCHearingTime = GCC_INDICATOR_HOLD_SECONDS;
		GCC_SetIndicatorOpacity(m_wGCCHearingContent, 1);
	}

	// RHS writes root opacity every frame. Hide each newly created inner
	// container until its own action fires, independently of the main panel.
	protected void GCC_UpdateRhsIndicator(SCR_InfoDisplay display, inout Widget content, inout float remaining, float timeSlice)
	{
		if (!content)
		{
			if (!display || !display.GetRootWidget())
				return;
			content = display.GetRootWidget().FindAnyWidget("Content");
			if (!content)
				return;

			remaining = 0;
			GCC_SetIndicatorOpacity(content, 0);
		}
		GCC_UpdateIndicator(remaining, timeSlice, content);
	}

	protected void GCC_OnFireModePressed()
	{
		GCC_ShowWeaponIndicator(EWeaponFeature.FIREMODE);
	}

	protected void GCC_ShowWeaponIndicator(EWeaponFeature feature)
	{
		if (!m_bCanShow || !m_WeaponState || !m_WeaponState.m_Weapon || !m_WeaponState.m_Muzzle || GCC_IsBrowsing())
			return;

		switch (feature)
		{
			case EWeaponFeature.MAGAZINE:
				m_fGCCMagazineTime = GCC_RELOAD_HOLD_SECONDS;
				GCC_SetIndicatorOpacity(m_Widgets.m_wMagazineIndicator, 1);
				GCC_SetIndicatorOpacity(m_Widgets.m_wMagCount, 1);
				break;
			case EWeaponFeature.FIREMODE:
				m_fGCCFireModeTime = GCC_INDICATOR_HOLD_SECONDS;
				GCC_SetIndicatorOpacity(m_Widgets.m_wFiremode, 1);
				break;
			case EWeaponFeature.ZEROING:
				m_fGCCZeroingTime = GCC_INDICATOR_HOLD_SECONDS;
				GCC_SetIndicatorOpacity(m_Widgets.m_wZeroing, 1);
				break;
		}
		m_Widgets.m_wWeaponInfoPanel.SetVisible(true);
	}

	protected void GCC_UpdateIndicator(inout float remaining, float timeSlice, Widget indicator, Widget count = null)
	{
		if (remaining <= 0)
			return;

		remaining = Math.Max(0, remaining - timeSlice);
		if (remaining > 0)
			return;

		GCC_FadeOutIndicator(indicator);
		if (count)
			GCC_FadeOutIndicator(count);
	}

	protected void GCC_FadeOutIndicator(Widget widget)
	{
		WidgetAnimationOpacity fade = AnimateWidget.Opacity(widget, 0, UIConstants.FADE_RATE_FAST);
		if (fade)
			fade.SetCurve(EAnimationCurve.EASE_OUT_QUAD);
		else
			widget.SetOpacity(0);
	}

	override protected void DisplayUpdate(IEntity owner, float timeSlice)
	{
		if (!m_bGCCUseTimedWeaponIndicators)
		{
			super.DisplayUpdate(owner, timeSlice);
			return;
		}

		// Stock event handlers still update the readouts. Only explicit input may reveal the panel.
		m_eWeaponStateEvent = EWeaponFeature.NONE;
		GCC_UpdateRhsIndicator(m_GCCDeviceDisplay, m_wGCCDeviceContent, m_fGCCDeviceTime, timeSlice);
		GCC_UpdateRhsIndicator(m_GCCHearingDisplay, m_wGCCHearingContent, m_fGCCHearingTime, timeSlice);
		if (!m_Widgets || !m_Widgets.m_wWeaponInfoPanel.IsVisible())
			return;
		if (!m_WeaponState || GCC_IsBrowsing())
		{
			GCC_HideWeaponPanel();
			return;
		}

		GCC_UpdateIndicator(m_fGCCMagazineTime, timeSlice, m_Widgets.m_wMagazineIndicator, m_Widgets.m_wMagCount);
		GCC_UpdateIndicator(m_fGCCFireModeTime, timeSlice, m_Widgets.m_wFiremode);
		GCC_UpdateIndicator(m_fGCCZeroingTime, timeSlice, m_Widgets.m_wZeroing);
		if (m_Widgets.m_wMagazineIndicator.GetOpacity() == 0 && m_Widgets.m_wFiremode.GetOpacity() == 0 && m_Widgets.m_wZeroing.GetOpacity() == 0)
			m_Widgets.m_wWeaponInfoPanel.SetVisible(false);
	}
}
