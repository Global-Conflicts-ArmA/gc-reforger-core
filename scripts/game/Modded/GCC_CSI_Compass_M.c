modded class CSI_HUD
{
	// Keep the normal HUD visible without changing the user's saved CSI profile.
	override protected void OnSettingsUpdate()
	{
		super.OnSettingsUpdate();
		m_bAutoHide = false;
	}
}

modded class CSI_HUDSystem
{
	protected bool m_bGCC_CrewSeat;

	// CSI calls this for possession, entry, seat changes and exit.
	override protected void UpdateLocalVehicleState(BaseCompartmentSlot compartment)
	{
		super.UpdateLocalVehicleState(compartment);
		m_bGCC_CrewSeat = compartment && GetLocalVehicle()
			&& SCR_BaseCompartmentManagerComponent.CREW_COMPARTMENT_TYPES.Contains(compartment.GetType());
	}

	//------------------------------------------------------------------------------------------------
	bool GCC_IsInCrewSeat()
	{
		return m_bGCC_CrewSeat;
	}
}

modded class CSI_Compass
{
	// CSI already rotates the stock dial and formats the current camera yaw in degrees.
	override void Update()
	{
		m_bBearingVisible = m_HUDSystem && m_HUDSystem.GCC_IsInCrewSeat();
		if (!m_bBearingVisible && m_wBearing && m_iStoredBearing != -1)
		{
			m_wBearing.SetText("");
			m_iStoredBearing = -1;
		}

		super.Update();
	}
}
