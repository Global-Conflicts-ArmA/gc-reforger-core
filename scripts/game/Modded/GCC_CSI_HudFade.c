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
	override void DisplayStartDraw(IEntity owner)
	{
		super.DisplayStartDraw(owner);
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
		super.OnRevealUIPressed();
		if (m_Group)
			m_Group.GCC_SetFull(true);
	}

	override protected void OnRevealUIReleased()
	{
		super.OnRevealUIReleased();
		if (m_Group)
			m_Group.GCC_SetFull(false);
	}
}
