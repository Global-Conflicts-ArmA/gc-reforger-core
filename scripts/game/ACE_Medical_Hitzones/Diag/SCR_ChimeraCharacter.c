// Intentionally shadows ACE Medical Hitzones Dev 1.5.44 at this exact path.
// Its WORKBENCH-only class changes the replication hierarchy on the host.
// Keep the class on both sides and restrict only the diagnostic callback.
// Remove once ACE supplies the same class hierarchy to both Peer Tool builds.
modded class SCR_ChimeraCharacter
{
#ifdef WORKBENCH
	override protected void EOnDiag(IEntity owner, float timeSlice)
	{
		super.EOnDiag(owner, timeSlice);

		SCR_CharacterDamageManagerComponent damage = SCR_CharacterDamageManagerComponent.Cast(GetDamageManager());
		if (damage)
			damage.OnDiag(owner, timeSlice);
	}
#endif
}
