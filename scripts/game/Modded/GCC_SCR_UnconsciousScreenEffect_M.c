// ACE already replicates whether CPR is in progress. Send only the rescuer
// identity to the patient so the client can time feedback from the local pose.
modded class ACE_Medical_VitalsComponent
{
	[RplProp(condition: RplCondition.OwnerOnly)]
	private RplId m_GCCRescuer;

	void GCC_AssignRescuer(SCR_ChimeraCharacter rescuer)
	{
		if (!Replication.IsServer() || !rescuer)
			return;

		m_GCCRescuer = Replication.FindItemId(rescuer);
		Replication.BumpMe();
	}

	SCR_ChimeraCharacter GCC_Rescuer()
	{
		if (!IsCPRPerformed() || !m_GCCRescuer.IsValid())
			return null;

		return SCR_ChimeraCharacter.Cast(Replication.FindItem(m_GCCRescuer));
	}

	override void SetIsCPRPerformed(bool isPerformed)
	{
		if (!isPerformed)
			m_GCCRescuer = RplId.Invalid();

		super.SetIsCPRPerformed(isPerformed);
	}
}

modded class ACE_Medical_CPRHelperCompartment
{
	override void SetPatient(notnull SCR_ChimeraCharacter patient)
	{
		super.SetPatient(patient);
		if (m_pPatientVitals)
			m_pPatientVitals.GCC_AssignRescuer(GetPerformer());
	}
}

// Correlate the immediate knockdown on the authority, before damage propagation
// can turn a blast into a generic resilience change. Never tag later bleed-outs.
modded class SCR_CharacterDamageManagerComponent
{
	private float m_fGCBlastUntil = -1;

	[RplProp(condition: RplCondition.OwnerOnly)]
	private bool m_bGCBlastKnockdown;

	override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
	{
		if (Replication.IsServer() && damageContext.damageValue > 0)
		{
			EDamageType type = damageContext.damageType;
			if (type == EDamageType.EXPLOSIVE || type == EDamageType.FRAGMENTATION || type == EDamageType.PROCESSED_FRAGMENTATION)
				m_fGCBlastUntil = GetGame().GetWorld().GetWorldTime() + 300;
			else if (type == EDamageType.KINETIC || type == EDamageType.MELEE || type == EDamageType.COLLISION)
				m_fGCBlastUntil = -1;
		}

		return super.HijackDamageHandling(damageContext);
	}

	override void OnLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState, bool isJIP)
	{
		super.OnLifeStateChanged(previousLifeState, newLifeState, isJIP);
		if (isJIP || !Replication.IsServer())
			return;

		bool blast = newLifeState == ECharacterLifeState.INCAPACITATED && previousLifeState == ECharacterLifeState.ALIVE
			&& m_fGCBlastUntil >= GetGame().GetWorld().GetWorldTime();
		m_fGCBlastUntil = -1;
		if (blast != m_bGCBlastKnockdown)
		{
			m_bGCBlastKnockdown = blast;
			Replication.BumpMe();
		}
	}

	bool GCC_WasBlastKnockdown()
	{
		return m_bGCBlastKnockdown;
	}
}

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

// Only the local listener hears these one-shots.
class GCC_UnconsciousBodySounds
{
	static const float CRITICAL_BLOOD = 0.35;
	static const ResourceName PROJECT = "{EDBC715B9941C633}Sounds/GCUnconscious/GCC_Vitals.acp";
	private static const string INHALE = "SOUND_GCC_INHALE";
	private static const string EXHALE = "SOUND_GCC_EXHALE";
	private static const string FAST_IN = "SOUND_GCC_FAST_IN";
	private static const string FAST_OUT = "SOUND_GCC_FAST_OUT";
	private static const string BEAT = "SOUND_GCC_BEAT";
	private static const string HEAVY_BEAT = "SOUND_GCC_HEAVY_BEAT";

	private static const string CRITICAL_BREATH = "SOUND_GCC_CRITICAL_BREATH";

	private AudioHandle m_hCritical = AudioHandle.Invalid;
	// Time the trimmed sample explicitly so delayed playback status cannot retrigger it.
	private static const float CRITICAL_SECONDS = 9.44;
	private float m_fRemaining;
	private float m_fBreathTime;
	private static const float BREATH_FADE = 3;
	private static const float BREATH_GAIN = 0.65;
	private AudioHandle m_hBreath = AudioHandle.Invalid;
	private AudioHandle m_hBeat = AudioHandle.Invalid;
	private float m_fBreathPhase;
	private float m_fBeatPhase;
	private bool m_bArrestAudio;
	private bool m_bCompressionAudio;
	private static const float COMPRESSION_BPM = 110;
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
	private void StopBreathing()
	{
		StopSound(m_hCritical);
		m_hCritical = AudioHandle.Invalid;
		m_fRemaining = 0;
		m_fBreathTime = 0;
		StopSound(m_hBreath);
		m_hBreath = AudioHandle.Invalid;
		m_fBreathPhase = 0;
		m_bExhale = false;
	}

	void Stop()
	{
		StopBreathing();
		StopSound(m_hBeat);
		m_hBeat = AudioHandle.Invalid;
		m_fBeatPhase = 0;
		m_bArrestAudio = false;
		m_GCCRescuer = null;
		m_bCompressionAudio = false;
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
	private void UpdateBreathing(float dt, float opening, float pressureLoss, SCR_SoundManagerModule sounds, bool criticalBreath)
	{
		// Pick exactly one source for the entire opening and closing sequence.
		// Only a fully silent blackout can change the selection.
		if (criticalBreath)
		{
			m_fRemaining -= dt;
			if (m_fRemaining <= 0)
			{
				StopSound(m_hCritical);
				m_hCritical = PlayBody(CRITICAL_BREATH);
				m_fRemaining = CRITICAL_SECONDS;
			}

			if (m_hCritical != AudioHandle.Invalid)
				sounds.SetVolume(m_hCritical, opening * 0.95);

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
			sounds.SetVolume(m_hBreath, 0.8 * opening);
	}

	//------------------------------------------------------------------------------------------------
	// The vanilla CPR loop varies in cadence and pauses between sets. Follow
	// the downstroke locally. Use 110 BPM if no animation is available.
	private SCR_ChimeraCharacter m_GCCRescuer;
	private int m_iGCCHand;
	private float m_fGCCPeak;
	private float m_fGCCLow;
	private bool m_bGCCDescending;
	private float m_fGCCSinceBeat;
	private float m_fGCCStill;
	private float m_fGCCLastHeight;
	private float m_fGCCElapsed;

	private bool GCC_Compression(float dt, SCR_ChimeraCharacter rescuer)
	{
		if (m_GCCRescuer != rescuer)
		{
			m_GCCRescuer = rescuer;
			m_iGCCHand = -1;
			m_fGCCStill = 0;
			m_bGCCDescending = false;
			m_fGCCPeak = -100;
			if (rescuer && rescuer.GetAnimation())
				m_iGCCHand = rescuer.GetAnimation().GetBoneIndex("righthandprop");
		}

		if (!rescuer || m_iGCCHand < 0 || !rescuer.GetAnimation())
			return m_fGCCSinceBeat >= 60.0 / COMPRESSION_BPM;

		vector hand[4];
		rescuer.GetAnimation().GetBoneMatrix(m_iGCCHand, hand);
		float height = hand[3][1];
		if (Math.AbsFloat(height - m_fGCCLastHeight) > 0.00001)
			m_fGCCStill = 0;
		else
			m_fGCCStill += dt;

		m_fGCCLastHeight = height;
		if (m_fGCCStill > 0.8)
			return m_fGCCSinceBeat >= 60.0 / COMPRESSION_BPM;

		// Allow the rescuer to kneel and place both hands before the first push.
		if (m_fGCCElapsed < 2.5)
		{
			m_fGCCPeak = height;
			return false;
		}

		if (m_bGCCDescending)
		{
			m_fGCCLow = Math.Min(height, m_fGCCLow);
			if (height > m_fGCCLow + 0.008)
			{
				m_bGCCDescending = false;
				m_fGCCPeak = height;
			}
			return false;
		}

		m_fGCCPeak = Math.Max(height, m_fGCCPeak);
		if (m_fGCCPeak - height < 0.012)
			return false;

		m_bGCCDescending = true;
		m_fGCCLow = height;
		return m_fGCCSinceBeat >= 0.41;
	}

	private void FadeBreathing(float dt, float opening, ACE_Medical_VitalsComponent vitals, SCR_SoundManagerModule sounds, float audioGain, float remaining, bool criticalBreath)
	{
		float pressureLoss = Math.Clamp((80 - GCC_UnconsciousVitals.Diastolic(vitals)) / 45, 0, 1);
		// Give breathing its own envelope, independent of the ten-second screen fade.
		m_fBreathTime += dt;
		float fade = Math.Clamp(Math.Min(m_fBreathTime, remaining) / BREATH_FADE, 0, 1);
		fade = fade * fade * (3 - 2 * fade);
		// Follow the visual opening as well as the short attack and release.
		// The stock inhale/exhale pair is quieter than the critical recording.
		float target = 0.105;
		if (criticalBreath)
			target = 0.045;

		float level = Math.Min(1, target * opening * fade / Math.Max(audioGain, 0.001));
		UpdateBreathing(dt, BREATH_GAIN * level, pressureLoss, sounds, criticalBreath);
	}

	float UpdateArrest(float dt, float opening, bool compressing, ACE_Medical_VitalsComponent vitals)
	{
		if (!m_bArrestAudio || m_bCompressionAudio != compressing)
		{
			Stop();
			m_bArrestAudio = true;
			m_bCompressionAudio = compressing;
			m_fGCCElapsed = 0;
			m_fGCCSinceBeat = 1;
		}

		// Unassisted arrest is silent. Only active compressions generate a cue.
		if (!compressing)
			return 0;

		m_fGCCElapsed += dt;
		m_fGCCSinceBeat += dt;
		if (GCC_Compression(dt, vitals.GCC_Rescuer()))
		{
			m_fGCCSinceBeat = 0;
			StopSound(m_hBeat);
			m_hBeat = PlayBody(HEAVY_BEAT);
		}

		float pulse = Math.Max(0, 1 - m_fGCCSinceBeat / 0.19);
		return 0.09 * opening * pulse * pulse;
	}

	//------------------------------------------------------------------------------------------------
	float Update(float dt, float opening, float blood, ACE_Medical_VitalsComponent vitals, float audioGain, float remaining, bool criticalBreath)
	{
		if (m_bArrestAudio)
			Stop();

		if (opening <= 0)
		{
			Stop();
			return 0;
		}

		if (!vitals || vitals.GetVitalStateID() == ACE_Medical_EVitalStateID.CARDIAC_ARREST || vitals.GetHeartRate() <= 0)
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

		FadeBreathing(dt, opening, vitals, sounds, audioGain, remaining, criticalBreath);

		float bpm = vitals.GetHeartRate();
		float loss = 1 - blood;
		float strength = Math.Max(loss, Math.Clamp((80 - bpm) / 45, 0, 1));
		m_fBeatPhase -= dt * bpm / 60;
		if (m_fBeatPhase <= 0)
		{
			string sample = BEAT;
			if (criticalBreath)
				sample = HEAVY_BEAT;

			StopSound(m_hBeat);
			m_hBeat = PlayBody(sample);
			m_fBeatPhase = Math.Max(0, m_fBeatPhase + 1);
		}

		if (m_hBeat != AudioHandle.Invalid)
		{
			float onset = Math.Clamp(m_fBreathTime / BREATH_FADE, 0, 1);
			sounds.SetVolume(m_hBeat, onset * Math.Lerp(0.035, 1.0, strength * strength));
		}

		// Short vignette pulse on the beat. Low heart rates give a stronger pulse.
		float pulse = Math.Max(0, 1 - (1 - m_fBeatPhase) * 420 / bpm);
		return opening * strength * 0.055 * pulse * pulse;
	}
}

modded class SCR_UnconsciousScreenEffect
{
	// Independent of vanilla blood loss (5) and GC Suppression (12–14).
	private static const int GCC_PRESSURE_PRIORITY = 15;
	private static const ResourceName GCC_PRESSURE_MATERIAL = "{9EBF67A882CD4B7A}UI/Materials/GCC_UnconsciousPressure.emat";
	private static float s_fGCCPressureSaturation = 1;
	private int m_iGCCPressureCamera = -1;

	//------------------------------------------------------------------------------------------------
	private void GCC_ClearPressureColour()
	{
		if (m_iGCCPressureCamera < 0)
			return;

		s_fGCCPressureSaturation = 1;
		if (GetGame() && GetGame().GetWorld())
			GetGame().GetWorld().SetCameraPostProcessEffect(m_iGCCPressureCamera, GCC_PRESSURE_PRIORITY, PostProcessEffectType.None, "");
		m_iGCCPressureCamera = -1;
	}

	//------------------------------------------------------------------------------------------------
	private void GCC_UpdatePressureColour()
	{
		float saturation = Math.Clamp((GCC_UnconsciousVitals.Diastolic(m_UAVitals) - 60) / 20, 0, 1);
		PlayerCamera camera = GetGame().GetPlayerController().GetPlayerCamera();
		if (saturation >= 1 || !camera || GetGame().GetCameraManager().CurrentCamera() != camera)
		{
			GCC_ClearPressureColour();
			return;
		}

		BaseWorld world = m_CharacterEntity.GetWorld();
		int cameraId = world.GetCurrentCameraId();
		if (cameraId != m_iGCCPressureCamera)
		{
			GCC_ClearPressureColour();
			if (cameraId < 0)
				return;
			world.SetCameraPostProcessEffect(cameraId, GCC_PRESSURE_PRIORITY, PostProcessEffectType.Colors, GCC_PRESSURE_MATERIAL);
			m_iGCCPressureCamera = cameraId;
		}

		s_fGCCPressureSaturation = saturation;
	}

	//------------------------------------------------------------------------------------------------
	override void SettingsChanged()
	{
		super.SettingsChanged();
		GCC_ClearPressureColour();
	}

	private AudioHandle m_hUARing = AudioHandle.Invalid;
	private int m_iUARingOpening;
	private int m_iUAAudioOpening;
	private bool m_bUARingBlack;

	private void UA_StopRing()
	{
		if (m_hUARing != AudioHandle.Invalid)
			AudioSystem.TerminateSound(m_hUARing);

		m_hUARing = AudioHandle.Invalid;
	}

	private void UA_UpdateRing(float closed, bool arrest)
	{
		if (closed >= 1 || arrest)
		{
			UA_StopRing();
			m_bUARingBlack = true;
			if (arrest)
				m_iUARingOpening = 2;

			return;
		}

		if (!m_bUARingBlack || m_iUARingOpening >= 2)
			return;

		m_bUARingBlack = false;
		m_iUARingOpening++;
		if (!m_DamageManager || !m_DamageManager.GCC_WasBlastKnockdown())
			return;

		// The two one-shots have their own soft attacks and releases. The SFX
		// channel also follows the actual mask if an opening ends prematurely.
		string eventName = "SOUND_GCC_BLAST_RING_1";
		if (m_iUARingOpening == 2)
			eventName = "SOUND_GCC_BLAST_RING_2";

		vector transform[4];
		GetGame().GetWorld().GetCurrentCamera(transform);
		m_hUARing = AudioSystem.PlayEvent(GCC_UnconsciousBodySounds.PROJECT, eventName, transform);
		SCR_SoundManagerModule sounds = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (sounds && m_hUARing != AudioHandle.Invalid)
			sounds.SetVolume(m_hUARing, 0.7);
	}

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
	private ref GCC_UnconsciousAudioChannel m_UADialog = new GCC_UnconsciousAudioChannel(AudioSystem.Dialog);
	private ref GCC_UnconsciousBodySounds m_UABody = new GCC_UnconsciousBodySounds();
	private float m_fUAVitalsTimer;
	private bool m_bUAActive;
	private bool m_bUACycling;
	private bool m_bUAFilterSuspended;
	private static const float UA_ARREST_FADE_SECONDS = 0.35;
	private bool m_bUACritical;
	private bool m_bUAAfterArrest;
	private float m_fUAClosure;
	private float m_fUAArrestStart;
	private float m_fUAArrestTime;
	private bool m_bUAArrest;
	private float m_fUAElapsed;
	private float m_fUABlackout;
	private float m_fUAGain;
	private ACE_Medical_VitalsComponent m_UAVitals;
	private SCR_CharacterBloodHitZone m_UABlood;

	//------------------------------------------------------------------------------------------------
	protected override void PlayUnconAnim(float speed)
	{
		if (!m_wDeath || !m_CharacterController || m_CharacterController.GetLifeState() != ECharacterLifeState.INCAPACITATED || m_bUACycling)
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
		m_iUARingOpening = 0;
		m_iUAAudioOpening = 0;
		m_bUARingBlack = true;
		m_bUAArrest = false;
		m_fUAClosure = 1;
		m_bUACritical = false;
		m_bUAAfterArrest = false;
		m_fUAVitalsTimer = 0;
		// Enter the first cycle at full closure, bypassing the normal closing fade.
		m_fUAElapsed = UA_FADE_SECONDS;
		m_fUABlackout = UA_INITIAL_BLACKOUT_SECONDS;
		m_fUAGain = UA_CLOSED_GAIN;
		if (!m_bUAFilterSuspended)
		{
			UA_SetMuffled(true);
			UA_ApplyGain(m_fUAGain);
		}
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
		if (m_iUAAudioOpening < 3)
			peak = UA_MIN_OPEN_GAIN;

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
		GCC_ClearPressureColour();
		m_bUACycling = false;
		UA_StopRing();
		m_UABody.Stop();
		m_UADialog.Restore();
		UA_SetMuffled(false);
		super.StopUnconAnim();
		// Only a living patient waking up should retain the short audio fade.
		if (!m_CharacterController || m_CharacterController.IsDead())
			UA_Restore();
	}

	//------------------------------------------------------------------------------------------------
	protected override void DisplayOnSuspended()
	{
		super.DisplayOnSuspended();
		UA_SetMuffled(false);
		m_bUAFilterSuspended = true;
		UA_Restore();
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

		if (m_bUAFilterSuspended || (!m_bUACycling && !m_bUAActive))
			return;

		if (!m_wDeath || !m_CharacterController || m_CharacterController.IsDead()
			|| !m_CharacterEntity || m_CharacterEntity != SCR_PlayerController.GetLocalControlledEntity()
			|| (m_bUACycling && m_CharacterController.GetLifeState() != ECharacterLifeState.INCAPACITATED))
		{
			ClearEffects();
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

		GCC_UpdatePressureColour();

		// Refresh only the controlled patient while the unconscious overlay is running.
		m_fUAVitalsTimer -= timeSlice;
		if (m_fUAVitalsTimer <= 0)
		{
			UA_RequestVitals();
			m_fUAVitalsTimer = 2;
		}

		bool arrest = m_UAVitals && (m_UAVitals.GetVitalStateID() == ACE_Medical_EVitalStateID.CARDIAC_ARREST
			|| m_UAVitals.GetVitalStateID() == ACE_Medical_EVitalStateID.RESUSCITATION);
		bool cpr = arrest && m_UAVitals.IsCPRPerformed();
		float blood = 1;
		if (m_UABlood)
			blood = Math.Clamp(m_UABlood.GetHealthScaled(), 0, 1);

		bool critical = blood <= GCC_UnconsciousBodySounds.CRITICAL_BLOOD;
		bool wasBlack = m_fUAClosure >= 1;
		float closed = UA_UpdateClosure(timeSlice, arrest && !cpr);
		// Count actual openings, including CPR and the critical-breath transition.
		if (wasBlack && m_fUAClosure < 1 && m_iUAAudioOpening < 3)
			m_iUAAudioOpening++;

		UA_UpdateRing(closed, arrest);
		// CPR can report a compression rate even when there is no spontaneous pulse.
		// Once circulation returns, use normal breaths through recovery.
		if (arrest)
		{
			m_bUAAfterArrest = true;
			m_bUACritical = false;
		}
		else if (m_fUAClosure >= 1 && m_iUAAudioOpening > 0)
		{
			if (!critical)
				m_bUAAfterArrest = false;

			m_bUACritical = critical && !m_bUAAfterArrest;
		}

		m_fUAGain = UA_CycleGain(closed, blood);
		if (arrest && !cpr)
			m_fUAGain = 0;

		if (cpr)
		{
			float cprPeak = 0.16;
			if (m_iUAAudioOpening < 3)
				cprPeak = UA_MIN_OPEN_GAIN;

			m_fUAGain = Math.Max(m_fUAGain, cprPeak * (1 - closed));
		}
		// The engine also plays automatic exertion breaths on Dialog.
		// Our mutually exclusive samples use the character SFX bus instead.
		m_UADialog.Apply(0);
		float remaining = UA_FADE_SECONDS - m_fUAElapsed;
		if (m_fUAElapsed >= UA_FADE_SECONDS)
			remaining = UA_FADE_SECONDS;

		float pulse;
		if (arrest)
			pulse = m_UABody.UpdateArrest(timeSlice, 1 - closed, cpr, m_UAVitals);
		else
			pulse = m_UABody.Update(timeSlice, 1 - closed, blood, m_UAVitals, m_fUAGain, remaining, m_bUACritical);

		// Keep the normal cone opaque during CPR. Compressions pulse its edge.
		m_wDeath.SetMaskProgress(Math.Min(1, Math.Lerp(UNCONSCIOUS_ALPHAMASK_MIN, 1, closed) + pulse));
		m_wDeath.SetOpacity(1);
		UA_SetMuffled(true);
		UA_ApplyGain(m_fUAGain);
	}

	//------------------------------------------------------------------------------------------------
	private float UA_UpdateClosure(float dt, bool arrest)
	{
		// Retain the current phase before easing so an opening can reverse without a jump.
		if (arrest)
		{
			if (!m_bUAArrest)
			{
				m_bUAArrest = true;
				m_fUAArrestStart = m_fUAClosure;
				m_fUAArrestTime = 0;
			}

			m_fUAArrestTime += dt;
			m_fUAClosure = Math.Lerp(m_fUAArrestStart, 1, Math.Min(1, m_fUAArrestTime / UA_ARREST_FADE_SECONDS));
		}
		else
		{
			if (m_bUAArrest)
			{
				// Resume on the opening side at the exact same mask position.
				m_bUAArrest = false;
				m_fUABlackout = UA_INITIAL_BLACKOUT_SECONDS;
				m_fUAElapsed = UA_FADE_SECONDS + m_fUABlackout + (1 - m_fUAClosure) * UA_FADE_SECONDS;
			}

			m_fUAElapsed += dt;
			if (m_fUABlackout == 0 && m_fUAElapsed >= UA_FADE_SECONDS)
				m_fUABlackout = Math.Min(UA_MAX_BLACKOUT_SECONDS, Math.RandomFloat(0.5, 2.5) + UA_MAX_EXTRA_SECONDS * UA_PressureLoss());

			float reopenAt = UA_FADE_SECONDS + m_fUABlackout;
			if (m_fUAElapsed < UA_FADE_SECONDS)
				m_fUAClosure = m_fUAElapsed / UA_FADE_SECONDS;
			else if (m_fUAElapsed < reopenAt)
				m_fUAClosure = 1;
			else
				m_fUAClosure = Math.Max(0, 1 - (m_fUAElapsed - reopenAt) / UA_FADE_SECONDS);

			if (m_fUAElapsed >= reopenAt + UA_FADE_SECONDS + UA_OPEN_SECONDS)
				UA_StartCycle();
		}

		return m_fUAClosure * m_fUAClosure * (3 - 2 * m_fUAClosure);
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
		GCC_ClearPressureColour();
		UA_StopRing();
		m_UABody.Stop();
		m_UADialog.Restore();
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


// Keep the first-person camera on the head. Tip the gaze toward the chest during CPR.
modded class CharacterCamera1stPersonUnconscious
{
	private float m_fGCCChestView;

	override void OnUpdate(float pDt, out ScriptedCameraItemResult pOutResult)
	{
		super.OnUpdate(pDt, pOutResult);
		ACE_Medical_VitalsComponent vitals = ACE_Medical_VitalsComponent.Cast(m_OwnerCharacter.FindComponent(ACE_Medical_VitalsComponent));
		float target = 0;
		if (vitals && vitals.IsCPRPerformed() && (vitals.GetVitalStateID() == ACE_Medical_EVitalStateID.RESUSCITATION || vitals.GetVitalStateID() == ACE_Medical_EVitalStateID.CARDIAC_ARREST))
			target = 1;

		m_fGCCChestView += Math.Clamp(target - m_fGCCChestView, -pDt, pDt);
		if (m_fGCCChestView <= 0)
			return;

		float angle = 0.76 * m_fGCCChestView;
		vector up = pOutResult.m_CameraTM[1];
		vector forward = pOutResult.m_CameraTM[2];
		pOutResult.m_CameraTM[2] = forward * Math.Cos(angle) - up * Math.Sin(angle);
		pOutResult.m_CameraTM[1] = up * Math.Cos(angle) + forward * Math.Sin(angle);
	}
}


// ACE also applies a separate bleeding blackout during resuscitation.
// Let the patient-side mask control the fade while preserving ACE's UI signal.
modded class SCR_BleedingScreenEffect
{
	// The stock injury sound repeats every 3.5 seconds regardless of pulse.
	// Suppress only that event while the unconscious mix owns the heartbeat.
	protected override void CreateEffectOverTime(bool repeat)
	{
		bool previous = m_bPlayHeartBeat;
		if (m_CharacterEntity && m_CharacterEntity.GetCharacterController() && m_CharacterEntity.GetCharacterController().IsUnconscious())
			m_bPlayHeartBeat = false;

		super.CreateEffectOverTime(repeat);
		m_bPlayHeartBeat = previous;
	}

	override void BlackoutEffect(float effectStrength)
	{
		float previous = m_fACE_Medical_CardiacArrestBlackoutOpacity;
		if (m_pACE_Medical_VitalsComponent && m_pACE_Medical_VitalsComponent.IsCPRPerformed())
			m_fACE_Medical_CardiacArrestBlackoutOpacity = 0;

		super.BlackoutEffect(effectStrength);
		m_fACE_Medical_CardiacArrestBlackoutOpacity = previous;
	}
}
