class GCC_CSI_HudFade
{
	static const float DURATION_SECONDS = 1.0;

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
		if (m_Radar && m_Compass)
			m_Radar.GCC_BindRing(m_Compass.GCC_GetRing());
	}
}
