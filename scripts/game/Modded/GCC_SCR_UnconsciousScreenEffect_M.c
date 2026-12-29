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

// Read ACE pressure in the same units and order as its vital signs display.
class GCC_UnconsciousVitals
{
	//------------------------------------------------------------------------------------------------
	static float Diastolic(ACE_Medical_VitalsComponent vitals)
	{
		if (!vitals)
			return 80;

		if (vitals.GetVitalStateID() == ACE_Medical_EVitalStateID.CARDIAC_ARREST)
			return 0;

		// Remote patient data may not have arrived yet.
		if (vitals.GetMeanArterialPressure() <= 0)
			return 80;

		float pressure = vitals.GetMeanArterialPressure() - vitals.GetPulsePressure() / 3.0;
		return Math.Max(0, pressure * ACE_PhysicalConstants.KPA2MMHG);
	}
}

modded class SCR_DesaturationEffect
{
	private ACE_Medical_VitalsComponent m_GCCLocalVitals;

	//------------------------------------------------------------------------------------------------
	override void DisplayControlledEntityChanged(IEntity from, IEntity to)
	{
		super.DisplayControlledEntityChanged(from, to);
		m_GCCLocalVitals = null;
		if (m_pCharacterEntity)
			m_GCCLocalVitals = ACE_Medical_VitalsComponent.Cast(m_pCharacterEntity.FindComponent(ACE_Medical_VitalsComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected override void AddDesaturationEffect()
	{
		super.AddDesaturationEffect();
		if (!m_pCharacterEntity || !m_BloodHZ || !m_GCCLocalVitals)
			return;

		CharacterControllerComponent controller = m_pCharacterEntity.GetCharacterController();
		if (!controller || controller.GetLifeState() != ECharacterLifeState.INCAPACITATED)
			return;

		// Never add colour back when the original blood-loss effect is stronger.
		float diastolic = GCC_UnconsciousVitals.Diastolic(m_GCCLocalVitals);
		float saturation = Math.Clamp((diastolic - 60) / 20, 0, 1);
		s_fSaturation = Math.Min(s_fSaturation, saturation);
		s_bEnableSaturation = s_fSaturation < 1;
	}
}

// Only the local listener hears these one-shots.
class GCC_UnconsciousBodySounds
{
	private static const ResourceName PROJECT = "{EDBC715B9941C633}Sounds/GCUnconscious/GCC_Vitals.acp";
	private static const string INHALE = "SOUND_GCC_INHALE";
	private static const string EXHALE = "SOUND_GCC_EXHALE";
	private static const string FAST_IN = "SOUND_GCC_FAST_IN";
	private static const string FAST_OUT = "SOUND_GCC_FAST_OUT";
	private static const string BEAT = "SOUND_GCC_BEAT";
	private static const string HEAVY_BEAT = "SOUND_GCC_HEAVY_BEAT";

	private static const string CRITICAL_BREATH = "SOUND_GCC_CRITICAL_BREATH";

	private AudioHandle m_hCritical = AudioHandle.Invalid;
	private bool m_bCriticalNextOpening;
	private float m_fBlend;
	// Time the trimmed sample explicitly so delayed playback status cannot retrigger it.
	private static const float CRITICAL_SECONDS = 9.44;
	private static const float CROSSFADE = 1.6;
	private float m_fRemaining;
	private AudioHandle m_hBreath = AudioHandle.Invalid;
	private AudioHandle m_hBeat = AudioHandle.Invalid;
	private float m_fBreathPhase;
	private float m_fBeatPhase;
	private bool m_bExhale;

	//------------------------------------------------------------------------------------------------
	private AudioHandle PlayBody(string eventName)
	{
		vector transform[4];
		GetGame().GetWorld().GetCurrentCamera(transform);
		return AudioSystem.PlayEvent(PROJECT, eventName, transform);
	}

	//------------------------------------------------------------------------------------------------
	private void StopSound(AudioHandle handle)
	{
		if (handle != AudioHandle.Invalid)
			AudioSystem.TerminateSound(handle);
	}

	//------------------------------------------------------------------------------------------------
	void Stop()
	{
		StopSound(m_hCritical);
		m_hCritical = AudioHandle.Invalid;
		m_bCriticalNextOpening = false;
		m_fBlend = 0;
		m_fRemaining = 0;
		StopSound(m_hBreath);
		StopSound(m_hBeat);
		m_hBreath = AudioHandle.Invalid;
		m_hBeat = AudioHandle.Invalid;
		m_fBreathPhase = 0;
		m_fBeatPhase = 0;
		m_bExhale = false;
	}

	//------------------------------------------------------------------------------------------------
	private string BreathSample(bool fast)
	{
		if (m_bExhale)
		{
			if (fast)
				return FAST_OUT;

			return EXHALE;
		}

		if (fast)
			return FAST_IN;

		return INHALE;
	}

	//------------------------------------------------------------------------------------------------
	private void UpdateBreathing(float dt, float opening, float pressureLoss, float blood, SCR_SoundManagerModule sounds)
	{
		// A drop during a visible phase must wait for the next full blackout.
		// Recovery can cancel a pending switch or blend back to normal breaths.
		if (blood >= 0.35)
			m_bCriticalNextOpening = false;

		bool critical = m_bCriticalNextOpening;
		m_fRemaining = Math.Max(0, m_fRemaining - dt);
		if (m_fRemaining <= 0)
			m_hCritical = AudioHandle.Invalid;

		if (critical && m_fRemaining <= 0)
		{
			m_hCritical = PlayBody(CRITICAL_BREATH);
			m_fRemaining = CRITICAL_SECONDS;
			if (m_hCritical == AudioHandle.Invalid)
				m_fRemaining = 1;
			else
				m_fBlend = 1;
		}

		float target = 0;
		if (critical && m_hCritical != AudioHandle.Invalid)
			target = 1;

		m_fBlend += Math.Clamp(target - m_fBlend, -dt / CROSSFADE, dt / CROSSFADE);
		if (m_hCritical != AudioHandle.Invalid)
		{
			sounds.SetVolume(m_hCritical, opening * m_fBlend * 0.6);
			if (!critical && m_fBlend <= 0)
			{
				StopSound(m_hCritical);
				m_hCritical = AudioHandle.Invalid;
				m_fRemaining = 0;
			}
		}

		if (m_fBlend >= 1)
		{
			StopSound(m_hBreath);
			m_hBreath = AudioHandle.Invalid;
			m_fBreathPhase = 0;
			m_bExhale = false;
			return;
		}

		float breaths = Math.Lerp(11, 30, pressureLoss);
		m_fBreathPhase -= dt * breaths / 30;
		if (m_fBreathPhase <= 0)
		{
			StopSound(m_hBreath);
			m_hBreath = PlayBody(BreathSample(breaths >= 22));
			m_bExhale = !m_bExhale;
			m_fBreathPhase += 1;
		}

		if (m_hBreath != AudioHandle.Invalid)
			sounds.SetVolume(m_hBreath, 0.55 * opening * (1 - m_fBlend));
	}

	//------------------------------------------------------------------------------------------------
	float Update(float dt, float opening, float blood, ACE_Medical_VitalsComponent vitals)
	{
		if (opening <= 0)
		{
			Stop();
			// Keep sampling in darkness, including the initial blackout.
			m_bCriticalNextOpening = blood < 0.35;
			return 0;
		}

		if (!vitals || vitals.GetVitalStateID() == ACE_Medical_EVitalStateID.CARDIAC_ARREST)
		{
			Stop();
			return 0;
		}

		SCR_SoundManagerModule sounds = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (!sounds)
		{
			Stop();
			return 0;
		}

		float pressureLoss = Math.Clamp((80 - GCC_UnconsciousVitals.Diastolic(vitals)) / 45, 0, 1);
		UpdateBreathing(dt, opening, pressureLoss, blood, sounds);

		float bpm = vitals.GetHeartRate();
		if (bpm <= 0)
		{
			StopSound(m_hBeat);
			m_hBeat = AudioHandle.Invalid;
			m_fBeatPhase = 0;
			return 0;
		}

		float strength = Math.Clamp((80 - bpm) / 45, 0, 1);
		m_fBeatPhase -= dt * bpm / 60;
		if (m_fBeatPhase <= 0)
		{
			string sample = BEAT;
			if (bpm < 60)
				sample = HEAVY_BEAT;

			StopSound(m_hBeat);
			m_hBeat = PlayBody(sample);
			m_fBeatPhase = Math.Max(0, m_fBeatPhase + 1);
		}

		if (m_hBeat != AudioHandle.Invalid)
			sounds.SetVolume(m_hBeat, opening * Math.Lerp(0.22, 0.85, strength));

		// Short vignette pulse on the beat. Low heart rates give a stronger pulse.
		float pulse = Math.Max(0, 1 - (1 - m_fBeatPhase) * 420 / bpm);
		return opening * strength * 0.055 * pulse * pulse;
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
	private ref GCC_UnconsciousBodySounds m_UABody = new GCC_UnconsciousBodySounds();
	private float m_fUAVitalsTimer;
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
		m_fUAVitalsTimer = 0;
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
	private void UA_RequestVitals()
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
	private float UA_CycleGain(float closed, float blood)
	{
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
		m_UABody.Stop();
		UA_SetMuffled(false);
		super.StopUnconAnim();
	}

	//------------------------------------------------------------------------------------------------
	protected override void DisplayOnSuspended()
	{
		super.DisplayOnSuspended();
		m_bUAFilterSuspended = true;
		m_UABody.Stop();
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

		// Refresh only the controlled patient while the unconscious overlay is running.
		m_fUAVitalsTimer -= timeSlice;
		if (m_fUAVitalsTimer <= 0)
		{
			UA_RequestVitals();
			m_fUAVitalsTimer = 2;
		}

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
		float blood = 1;
		if (m_UABlood)
			blood = Math.Clamp(m_UABlood.GetHealthScaled(), 0, 1);

		float pulse = 0;
		if (!m_bUAFilterSuspended)
			pulse = m_UABody.Update(timeSlice, 1 - closed, blood, m_UAVitals);

		m_wDeath.SetMaskProgress(Math.Min(1, Math.Lerp(UNCONSCIOUS_ALPHAMASK_MIN, 1, closed) + pulse));
		m_fUAGain = UA_CycleGain(closed, blood);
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
		m_UABody.Stop();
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
