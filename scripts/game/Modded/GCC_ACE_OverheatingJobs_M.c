//! ACE dev constructs the context before checking IsValid. Keep its startup
//! queue intact and reject incomplete data when the scheduler drains it.
//! Remove these guards once the upstream checks ship in ACE Overheating Dev.
[BaseContainerProps()]
modded class ACE_Overheating_BarrelTemperature_JobScheduler
{
	override void Register(ACE_Overheating_BarrelComponent object)
	{
		if (!object)
			return;

		if (m_pTemplateJob)
		{
			ACE_Overheating_BarrelComponentClass data = object.GetData();
			if (!object.GetMuzzle() || !data || data.GetBarrelHeatCapacity() <= 0)
				return;
		}

		super.Register(object);
	}
}

//! A character job outlives individual inventory items. Skip only the invalid
//! update so a later selection can resume on the same job.
modded class ACE_Overheating_AmmoTemperatureJob
{
	override void OnUpdate(float timeSlice)
	{
		if (!m_pContext || !m_pContext.m_pBarrel || !m_pContext.m_pMuzzle)
			return;

		ACE_Overheating_BarrelComponentClass data = m_pContext.m_pBarrel.GetData();
		if (!data || data.GetBulletMass() <= 0)
			return;

		super.OnUpdate(timeSlice);
	}
}
