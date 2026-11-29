modded class CSI_Stamina
{
	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		// The settings preview sets opacity directly on this same bar.
		if (m_wStamBar)
			m_wStamBar.SetVisible(false);
	}

	// Keep CSI's per-frame stamina update idle even if the saved setting is enabled.
	override void ApplySettings()
	{
		m_bVisible = false;
	}
}
