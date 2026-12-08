class GCC_CSI_HudFade
{
	static const float DURATION_SECONDS = 1.0;

	// CSI already computes continuous opacity for distance and field of view.
	static void FollowContact(Widget widget, float opacity)
	{
		AnimateWidget.StopAnimation(widget, WidgetAnimationOpacity);
		widget.SetOpacity(opacity);
	}

	static WidgetAnimationOpacity To(Widget widget, float target)
	{
		WidgetAnimationOpacity fade = AnimateWidget.Opacity(widget, target, 1.0 / DURATION_SECONDS);
		if (fade)
			fade.SetCurve(EAnimationCurve.EASE_IN_OUT_SINE);
		else
			widget.SetOpacity(target);
		return fade;
	}
}

modded class CSI_HUD
{
	protected static const int GCC_DOUBLE_TAP_MS = 350;
	protected int m_iGCC_FirstPress;
	protected bool m_bGCC_AwaitingTap;
	protected bool m_bGCC_KeyDown;
	protected bool m_bGCC_RosterPinned;

	override void DisplayStartDraw(IEntity owner)
	{
		super.DisplayStartDraw(owner);
		m_bGCC_KeyDown = false;
		m_bGCC_AwaitingTap = false;
		if (m_Group)
			m_Group.GCC_SetFull(m_bGCC_RosterPinned);
		if (m_Radar)
		{
			ImageWidget ring;
			if (m_Compass)
				ring = m_Compass.GCC_GetRing();
			m_Radar.GCC_BindRing(ring, m_Group);
		}
	}

	override protected void OnRevealUIPressed()
	{
		if (m_bGCC_KeyDown)
			return;
		m_bGCC_KeyDown = true;
		super.OnRevealUIPressed();
		if (m_bGCC_AwaitingTap && System.GetTickCount(m_iGCC_FirstPress) <= GCC_DOUBLE_TAP_MS)
		{
			m_bGCC_RosterPinned = !m_bGCC_RosterPinned;
			m_bGCC_AwaitingTap = false;
			m_bIsVisible = m_bGCC_RosterPinned || !IsRevealToggled();
		}
		else
		{
			m_iGCC_FirstPress = System.GetTickCount();
			m_bGCC_AwaitingTap = true;
		}
		if (m_bGCC_RosterPinned)
			m_bIsVisible = true;
		if (m_Group)
			m_Group.GCC_SetFull(true);
	}

	override protected void OnRevealUIReleased()
	{
		m_bGCC_KeyDown = false;
		super.OnRevealUIReleased();
		if (m_bGCC_RosterPinned)
			m_bIsVisible = true;
		if (m_Group)
			m_Group.GCC_SetFull(m_bGCC_RosterPinned);
	}
}
