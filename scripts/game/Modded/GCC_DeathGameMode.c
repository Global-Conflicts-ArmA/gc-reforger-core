modded class SCR_BaseGameMode
{
	//------------------------------------------------------------------------------------------------
	protected override void OnControllableDestroyed(IEntity entity, IEntity killerEntity, notnull Instigator instigator)
	{
		// Notify the owner before game mode components hand control to spectator.
		if (Replication.IsServer() && ChimeraCharacter.Cast(entity))
		{
			PlayerManager players = GetGame().GetPlayerManager();
			int playerId = players.GetPlayerIdFromControlledEntity(entity);
			if (playerId > 0)
			{
				SCR_PlayerController controller = SCR_PlayerController.Cast(players.GetPlayerController(playerId));
				if (controller)
				{
					vector pose[4];
					IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(entity);
					if (vehicle)
						vehicle.GetWorldTransform(pose);
					else
						entity.GetWorldTransform(pose);

					vector angles = pose[2].VectorToAngles();
					controller.GCC_NotifyDeath(pose[3], angles[0], vehicle != null);
				}
			}
		}

		super.OnControllableDestroyed(entity, killerEntity, instigator);
	}
}
