modded class SCR_InterfaceSettingsSubMenu
{
	// The native master switch operates on the spin boxes registered here.
	override protected void SetupSpinboxes(string widgetName, string settingName)
	{
		switch (widgetName)
		{
			case NOTIFICATIONS_SPINBOX_WIDGET_NAME:
			case FPS_SPINBOX_WIDGET_NAME:
			case SERVER_FPS_SPINBOX_WIDGET_NAME:
			case PACKETLOSS_SPINBOX_WIDGET_NAME:
			case LATENCY_SPINBOX_WIDGET_NAME:
			case GAMEVERSION_SPINBOX_WIDGET_NAME:
			case SERVERNAME_SPINBOX_WIDGET_NAME:
				Widget row = m_wRoot.FindAnyWidget(widgetName);
				if (row)
					row.SetVisible(false);
				m_SpinnerBoxComp = null;
				return;
		}

		super.SetupSpinboxes(widgetName, settingName);
	}

	override void OnTabCreate(Widget menuRoot, ResourceName buttonsLayout, int index)
	{
		super.OnTabCreate(menuRoot, buttonsLayout, index);
		Widget statsHeading = m_wRoot.FindAnyWidget("SettingsTitle1");
		if (statsHeading)
			statsHeading.SetVisible(false);
	}
}
