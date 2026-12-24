#ifdef ACE_RADIO
// ACE can play sounds when merely selecting a channel or attempting to
// deactivate an unrelated input. Let Slider own confirmations when present.
// Change only the controller cache, never the user's saved ACE settings.
modded class SCR_VONController
{
	override protected void ACE_LoadSettings()
	{
		super.ACE_LoadSettings();
		if (!"GRAY_RadioTonePlayer".ToType())
			return;

		m_eBeepTypeCh1 = ACE_ERadioBeep.OFF;
		m_eBeepTypeCh2 = ACE_ERadioBeep.OFF;
		m_bClickOff = false;
	}
}
#endif
