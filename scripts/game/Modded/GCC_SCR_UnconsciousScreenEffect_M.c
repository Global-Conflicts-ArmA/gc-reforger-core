// Track each master separately so changes to one slider never overwrite the other.
class GCC_UnconsciousAudioChannel
{
	private int m_iMaster;
	private float m_fOriginal;
	private float m_fLast;
	private bool m_bActive;

	//------------------------------------------------------------------------------------------------
	void GCC_UnconsciousAudioChannel(int master)
	{
		m_iMaster = master;
	}

	//------------------------------------------------------------------------------------------------
	void Apply(float gain)
	{
		float current = AudioSystem.GetMasterVolume(m_iMaster);
		if (!m_bActive || !float.AlmostEqual(current, m_fLast))
			m_fOriginal = current;

		float level = m_fOriginal * gain;
		if (AudioSystem.SetMasterVolume(m_iMaster, level))
		{
			m_fLast = level;
			m_bActive = true;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Restore()
	{
		if (!m_bActive)
			return;

		if (float.AlmostEqual(AudioSystem.GetMasterVolume(m_iMaster), m_fLast))
			AudioSystem.SetMasterVolume(m_iMaster, m_fOriginal);

		m_bActive = false;
	}
}

modded class SCR_UnconsciousScreenEffect
{
	private static const float UA_CLOSED_GAIN = 0;
	private static const float UA_OPEN_GAIN = 0.65;
	private static const float UA_MIN_OPEN_GAIN = 0.15;
	private static const float UA_MAX_EXTRA_SECONDS = 3;
	private static const float UA_MAX_BLACKOUT_SECONDS = 3.5;
	private static const ResourceName UA_AUDIO_VARIABLES = "{A60F08955792B575}Sounds/_SharedData/Variables/GlobalVariables.conf";
	private static const float UA_FADE_SECONDS = 10;
	private static const float UA_INITIAL_BLACKOUT_SECONDS = 1.25;
	private static const float UA_OPEN_SECONDS = 1.5;

	private ref GCC_UnconsciousAudioChannel m_UASFX = new GCC_UnconsciousAudioChannel(AudioSystem.SFX);
	private ref GCC_UnconsciousAudioChannel m_UAVoice = new GCC_UnconsciousAudioChannel(AudioSystem.VoiceChat);
	private bool m_bUAActive;
	private bool m_bUACycling;
	private bool m_bUAFilterSuspended;
	private float m_fUAElapsed;
	private float m_fUABlackout;
	private float m_fUAGain;
	private ACE_Medical_VitalsComponent m_UAVitals;
	private SCR_CharacterBloodHitZone m_UABlood;

	//------------------------------------------------------------------------------------------------
	protected override void PlayUnconAnim(float speed)
	{
		if (!m_wDeath || !m_CharacterController || m_CharacterController.IsDead() || m_bUACycling)
			return;

		// The existing overlay, effects and incoming voice share one clock.
		AnimateWidget.StopAllAnimations(m_wDeath);
		m_wDeath.SetMaskProgress(1);
		m_wDeath.SetVisible(true);
		m_wDeath.SetOpacity(1);
		m_UAVitals = ACE_Medical_VitalsComponent.Cast(m_CharacterController.GetOwner().FindComponent(ACE_Medical_VitalsComponent));
		if (m_DamageManager)
			m_UABlood = m_DamageManager.GetBloodHitZone();

		m_bUACycling = true;
		// Enter the first cycle at full closure, bypassing the normal closing fade.
		m_fUAElapsed = UA_FADE_SECONDS;
		m_fUABlackout = UA_INITIAL_BLACKOUT_SECONDS;
		m_fUAGain = UA_CLOSED_GAIN;
		UA_SetMuffled(true);
		UA_ApplyGain(m_fUAGain);
		SCR_LogitechLEDManager.ActivateState(ELogitechLEDState.UNCONSCIOUS);
	}

	//------------------------------------------------------------------------------------------------
	private void UA_StartCycle()
	{
		m_fUAElapsed = 0;
		m_fUABlackout = 0;
	}

	//------------------------------------------------------------------------------------------------
	private void UA_RequestPressure()
	{
		if (Replication.IsServer() || !m_UAVitals)
			return;

		PlayerController player = GetGame().GetPlayerController();
		SCR_ChimeraCharacter patient = SCR_ChimeraCharacter.Cast(m_UAVitals.GetOwner());
		if (!player || !patient || player.GetControlledEntity() != patient)
			return;

		ACE_Medical_NetworkComponent network = ACE_Medical_NetworkComponent.Cast(player.FindComponent(ACE_Medical_NetworkComponent));
		if (network)
			network.RequestUpdatePatientData(patient);
	}

	//------------------------------------------------------------------------------------------------
	private float UA_PressureLoss()
	{
		if (!m_UAVitals)
			return 0;

		float pressure = m_UAVitals.GetMeanArterialPressure();
		if (!Replication.IsServer() && pressure <= 0 && m_UAVitals.GetVitalStateID() != ACE_Medical_EVitalStateID.CARDIAC_ARREST)
			return 0;

		ACE_Medical_Circulation_Settings settings = ACE_SettingsHelperT<ACE_Medical_Circulation_Settings>.GetModSettings();
		if (!settings || !settings.m_CriticalThresholds)
			return 0;

		float normal = settings.m_fDefaultMeanArterialPressureKPA;
		float range = normal - settings.m_CriticalThresholds.m_fMeanArterialPressureLowKPA;
		if (range <= 0)
			return 0;

		return Math.Clamp((normal - pressure) / range, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	private float UA_CycleGain(float closed)
	{
		float blood = 1;
		if (m_UABlood)
			blood = Math.Clamp(m_UABlood.GetHealthScaled(), 0, 1);

		float peak = Math.Max(UA_MIN_OPEN_GAIN, UA_OPEN_GAIN * blood * blood);
		float gain = Math.Lerp(peak, UA_CLOSED_GAIN, closed);
		if (gain <= 0)
			return 0;

		// Keep the stock low-pass filter. Break up both channels together as hearing fades.
		float loss = Math.Clamp((1 - blood) / 0.6, 0, 1);
		float quiet = Math.Clamp(1 - gain / 0.3, 0, 1);
		float depth = Math.Min(0.9, 0.75 * loss + 0.55 * quiet);
		if (depth <= 0)
			return gain;

		// Vary the spacing of the dips without tying their rate to the frame rate.
		float phase = m_fUAElapsed * 31 + 1.6 * Math.Sin(m_fUAElapsed * 7);
		float dip = Math.Clamp(0.4 + 0.65 * Math.Sin(phase), 0, 1);
		return gain * (1 - depth * dip);
	}

	//------------------------------------------------------------------------------------------------
	protected override void StopUnconAnim()
	{
		m_bUACycling = false;
		UA_SetMuffled(false);
		super.StopUnconAnim();
	}

	//------------------------------------------------------------------------------------------------
	protected override void DisplayOnSuspended()
	{
		super.DisplayOnSuspended();
		m_bUAFilterSuspended = true;
	}

	//------------------------------------------------------------------------------------------------
	protected override void DisplayOnResumed()
	{
		super.DisplayOnResumed();
		m_bUAFilterSuspended = false;
	}

	//------------------------------------------------------------------------------------------------
	// The vanilla mixer smooths the low-pass transition. This variable only controls audio.
	private void UA_SetMuffled(bool muffled)
	{
		if (m_bUAFilterSuspended || !m_CharacterController || m_CharacterController.GetLifeState() != ECharacterLifeState.INCAPACITATED)
			return;

		ECharacterLifeState mixState = ECharacterLifeState.ALIVE;
		if (muffled)
			mixState = ECharacterLifeState.INCAPACITATED;

		if (AudioSystem.GetVariableValue("CharacterLifeState", UA_AUDIO_VARIABLES) != mixState)
			AudioSystem.SetVariableByName("CharacterLifeState", mixState, UA_AUDIO_VARIABLES);
	}

	//------------------------------------------------------------------------------------------------
	override void UpdateEffect(float timeSlice)
	{
		super.UpdateEffect(timeSlice);

		if (!m_bUACycling && !m_bUAActive)
			return;

		if (!m_wDeath || !m_CharacterController || m_CharacterController.IsDead())
		{
			m_bUACycling = false;
			UA_Restore();
			return;
		}

		if (!m_bUACycling)
		{
			float opacity = m_wDeath.GetOpacity();
			if (opacity <= 0)
				UA_Restore();
			else
				UA_ApplyGain(Math.Lerp(1, m_fUAGain, opacity));

			return;
		}

		// Request once near full closure so the server reading stays recent during a long fade.
		float requestAt = UA_FADE_SECONDS - 1.3;
		if (m_fUAElapsed < requestAt && m_fUAElapsed + timeSlice >= requestAt)
			UA_RequestPressure();

		m_fUAElapsed += timeSlice;
		// Sample once at full closure so pressure fluctuations cannot restart an opening.
		if (m_fUABlackout == 0 && m_fUAElapsed >= UA_FADE_SECONDS)
			m_fUABlackout = Math.Min(UA_MAX_BLACKOUT_SECONDS, Math.RandomFloat(0.5, 2.5) + UA_MAX_EXTRA_SECONDS * UA_PressureLoss());

		float reopenAt = UA_FADE_SECONDS + m_fUABlackout;
		float closed;
		if (m_fUAElapsed < UA_FADE_SECONDS)
			closed = m_fUAElapsed / UA_FADE_SECONDS;
		else if (m_fUAElapsed < reopenAt)
			closed = 1;
		else
			closed = Math.Max(0, 1 - (m_fUAElapsed - reopenAt) / UA_FADE_SECONDS);

		closed = closed * closed * (3 - 2 * closed);
		m_wDeath.SetMaskProgress(Math.Lerp(UNCONSCIOUS_ALPHAMASK_MIN, 1, closed));
		m_fUAGain = UA_CycleGain(closed);
		UA_SetMuffled(true);
		UA_ApplyGain(m_fUAGain);

		if (m_fUAElapsed >= reopenAt + UA_FADE_SECONDS + UA_OPEN_SECONDS)
			UA_StartCycle();
	}

	//------------------------------------------------------------------------------------------------
	private void UA_ApplyGain(float gain)
	{
		m_UASFX.Apply(gain);
		m_UAVoice.Apply(gain);
		m_bUAActive = true;
	}

	//------------------------------------------------------------------------------------------------
	private void UA_Restore()
	{
		if (!m_bUAActive)
			return;

		m_UASFX.Restore();
		m_UAVoice.Restore();
		m_bUAActive = false;
	}

	//------------------------------------------------------------------------------------------------
	protected override void ClearEffects()
	{
		if (m_bUACycling)
			UA_SetMuffled(false);

		m_bUACycling = false;
		m_UABlood = null;
		m_UAVitals = null;
		UA_Restore();
		super.ClearEffects();
	}
}
