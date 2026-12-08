modded class CSI_Compass
{
	ImageWidget GCC_GetRing()
	{
		return m_wCompass;
	}

	static void GCC_ApplyRadarRing(ImageWidget dial, TextWidget bearing, bool visible, int colorPreset)
	{
		// The bearing's layout slot keeps the radar square.
		if (bearing)
			bearing.SetText("");
		if (!dial)
			return;

		dial.LoadImageTexture(0, "{831B6FC420EDA708}UI/Icons/GC_RadarRing.edds");
		dial.SetColor(CSI_ColorPresets.GetColor(colorPreset));
		dial.SetVisible(visible);
	}

	override void ApplySettings()
	{
		if (m_SettingsManager)
			GCC_ApplyRadarRing(m_wCompass, m_wBearing, m_SettingsManager.GetSettingBool(CSI_GameSettings.COMPASS_VISIBLE), m_SettingsManager.GetSettingInt(CSI_GameSettings.COMPASS_COLOR));
	}

	// Only the original compass artwork and bearing text need yaw updates.
	override void Update()
	{
	}
}

modded class CSI_SettingInfoHudExamples
{
	override protected void UpdateCompass()
	{
		CSI_Compass.GCC_ApplyRadarRing(m_wCompassImage, m_wBearing, GetValue(CSI_GameSettings.COMPASS_VISIBLE), GetValue(CSI_GameSettings.COMPASS_COLOR));
	}
}
