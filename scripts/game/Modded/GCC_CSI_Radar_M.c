modded class CSI_Icon
{
	float m_fGCC_SightCheckIn;
	float m_fGCC_SightOpacity;
	bool m_bGCC_SightKnown;
	bool m_bGCC_ClearSight;
	bool m_bGCC_WasInRange;
	IEntity m_GCC_RadarBody;
	vector m_vGCC_LastSeen;
	float m_fGCC_LastHeading;
	float m_fGCC_PreviousFieldFade;
	bool m_bGCC_HasAnchor;

	void GCC_RememberPosition(float localYaw)
	{
		if (!m_GCC_RadarBody)
			return;
		m_vGCC_LastSeen = m_GCC_RadarBody.GetOrigin();
		m_fGCC_LastHeading = localYaw - m_fArrowRotation;
		m_bGCC_HasAnchor = true;
	}
}

modded class CSI_Radar
{
	protected static const float GCC_CONTACT_CHECK_SECONDS = 0.1;
	protected Widget m_GCC_Ring;
	protected CSI_Group m_GCC_Group;
	protected ref array<int> m_aGCC_Contacts = {};
	protected float m_fGCC_MaxOpacity;
	protected float m_fGCC_CheckIn;
	protected int m_iGCC_NextContact;
	protected ref TraceParam m_GCC_SightRay = new TraceParam();
	protected ref array<IEntity> m_aGCC_Exclude = {};
	protected ref map<int, CSI_Icon> m_mGCC_Departing = new map<int, CSI_Icon>();

	void GCC_BindRing(Widget ring, CSI_Group group = null)
	{
		m_GCC_Ring = ring;
		m_GCC_Group = group;
		m_fGCC_MaxOpacity = 0;
		m_fGCC_CheckIn = 0;
		if (ring)
		{
			AnimateWidget.StopAnimation(ring, WidgetAnimationOpacity);
			ring.SetOpacity(0);
		}
	}

	override void Update(float timeSlice)
	{
		super.Update(timeSlice);
		if (!m_GCC_Ring && !m_GCC_Group)
			return;

		GCC_UpdateSight(timeSlice);
		foreach (int id, CSI_Icon departing : m_mGCC_Departing)
			GCC_PositionFade(departing);
		m_fGCC_CheckIn -= timeSlice;
		if (m_fGCC_CheckIn <= 0)
		{
			m_fGCC_CheckIn = GCC_CONTACT_CHECK_SECONDS;
			GCC_UpdateRing();
		}

		// CSI rewrites the local marker every frame. Follow the animated ring
		// between contact checks, except when the marker identifies a vehicle seat.
		if (m_mRadarIcons.IsEmpty() || (m_VehicleOutline && m_VehicleOutline.IsShown()))
			return;
		CSI_Icon localIcon = m_mRadarIcons.Get(SCR_PlayerController.GetLocalPlayerId());
		if (!localIcon || !localIcon.GetRootWidget())
			return;
		float opacity = m_fGCC_MaxOpacity;
		if (m_GCC_Ring)
			opacity = m_GCC_Ring.GetOpacity();
		localIcon.GetRootWidget().SetOpacity(opacity);
	}

	// CSI has already positioned the icons and evaluated range and field of view.
	// Rotate the starting index so only one contact needs a fresh ray in any frame.
	protected void GCC_UpdateSight(float timeSlice)
	{
		int count = m_mRadarIcons.Count();
		if (!count)
			return;
		int localId = SCR_PlayerController.GetLocalPlayerId();
		int start = m_iGCC_NextContact % count;
		bool checked;
		for (int i; i < count; i++)
		{
			int index = (start + i) % count;
			int id = m_mRadarIcons.GetKey(index);
			if (id == localId || m_aOccupantPlayerIDs.Contains(id))
				continue;
			CSI_Icon icon = m_mRadarIcons.GetElement(index);
			Widget widget = icon.GetRootWidget();
			if (!widget)
				continue;
			float nativeOpacity = widget.GetOpacity();
			float fieldFade = 1;
			if (m_bFieldOfViewLimited && m_mFieldOfViewFades.Contains(id))
				fieldFade = m_mFieldOfViewFades.Get(id);
			// A zero field fade masks the range signal. Keep the previous state until CSI reveals it.
			bool inRange = nativeOpacity > 0 || (fieldFade == 0 && icon.m_bGCC_WasInRange);
			if (!inRange)
				icon.m_bGCC_SightKnown = false;
			icon.m_fGCC_SightCheckIn -= timeSlice;
			if (inRange && !checked && (!icon.m_bGCC_SightKnown || icon.m_fGCC_SightCheckIn <= 0))
			{
				icon.m_bGCC_ClearSight = GCC_HasSight(GetGame().GetPlayerManager().GetPlayerControlledEntity(id));
				icon.m_bGCC_SightKnown = true;
				icon.m_fGCC_SightCheckIn = 0.2;
				m_iGCC_NextContact = index + 1;
				checked = true;
			}
			float step = timeSlice / GCC_CSI_HudFade.DURATION_SECONDS;
			if (inRange && icon.m_bGCC_SightKnown && icon.m_bGCC_ClearSight)
				icon.m_fGCC_SightOpacity = Math.Min(1, icon.m_fGCC_SightOpacity + step);
			else
				icon.m_fGCC_SightOpacity = Math.Max(0, icon.m_fGCC_SightOpacity - step);
			widget.SetOpacity(Math.Min(fieldFade, icon.m_fGCC_SightOpacity));
			if (inRange && icon.m_bGCC_ClearSight && fieldFade > 0 && fieldFade >= icon.m_fGCC_PreviousFieldFade)
				icon.GCC_RememberPosition(m_HUDSystem.GetLocalYaw());
			else if (widget.GetOpacity() > 0)
				GCC_PositionFade(icon);
			icon.m_fGCC_PreviousFieldFade = fieldFade;
			icon.m_bGCC_WasInRange = inRange;
		}
	}

	// CSI projects live entities inside Update. A fading contact has only a last-seen point.
	protected void GCC_PositionFade(CSI_Icon icon)
	{
		IEntity viewer = m_HUDSystem.GetLocalPlayerCharacter();
		if (!viewer || !icon || !icon.m_bGCC_HasAnchor)
			return;
		vector origin = viewer.GetOrigin();
		if (m_VehicleOutline && m_VehicleOutline.IsShown())
			origin = m_VehicleOutline.GetCenter();
		float range = m_iRangeOnFoot;
		if (m_HUDSystem.GetIsLocalPlayerInVehicle())
			range = m_iRangeInVehicle;
		if (range <= 0)
			return;
		float yaw = m_HUDSystem.GetLocalYaw();
		float angle = (360 - vector.Direction(icon.m_vGCC_LastSeen, origin).ToYaw() - yaw) * Math.DEG2RAD;
		float radius = vector.Distance(origin, icon.m_vGCC_LastSeen) * RADAR_SIZE * GetWidthsPerMeter(range);
		float halfSize = m_fIconSize * 0.5;
		FrameSlot.SetPos(icon.GetRootWidget(), Math.Sin(angle) * radius - halfSize, Math.Cos(angle) * radius - halfSize);
		icon.SetRotation(GetViewRotation(icon.m_fGCC_LastHeading, yaw), m_bIconsUpright);
	}

	protected bool GCC_HasSight(IEntity target)
	{
		IEntity viewer = m_HUDSystem.GetLocalPlayerCharacter();
		if (!viewer || !target)
			return false;
		Animation animation = target.GetAnimation();
		vector head[4];
		if (!animation || !animation.GetBoneMatrix(animation.GetBoneIndex("Head"), head))
			return false;
		vector camera[4];
		BaseWorld world = viewer.GetWorld();
		world.GetCurrentCamera(camera);
		m_aGCC_Exclude.Clear();
		m_aGCC_Exclude.Insert(viewer);
		m_aGCC_Exclude.Insert(target);
		if (viewer.GetRootParent() != viewer)
			m_aGCC_Exclude.Insert(viewer.GetRootParent());
		if (target.GetRootParent() != target)
			m_aGCC_Exclude.Insert(target.GetRootParent());
		m_GCC_SightRay.Start = camera[3];
		m_GCC_SightRay.End = target.CoordToParent(head[3]);
		m_GCC_SightRay.ExcludeArray = m_aGCC_Exclude;
		m_GCC_SightRay.Flags = TraceFlags.ANY_CONTACT | TraceFlags.WORLD | TraceFlags.ENTS;
		m_GCC_SightRay.LayerMask = EPhysicsLayerDefs.Camera;
		return world.TraceMove(m_GCC_SightRay, null) == 1;
	}

	protected void GCC_UpdateRing()
	{
		float maxOpacity;
		m_aGCC_Contacts.Clear();
		if (!m_mRadarIcons.IsEmpty())
		{
			int localId = SCR_PlayerController.GetLocalPlayerId();
			foreach (int id, CSI_Icon icon : m_mRadarIcons)
			{
				if (id == localId || !icon)
					continue;
				Widget contact = icon.GetRootWidget();
				if (!contact || !contact.IsVisibleInHierarchy())
					continue;
				float opacity = contact.GetOpacity();
				if (opacity <= 0)
					continue;
				m_aGCC_Contacts.Insert(id);
				maxOpacity = Math.Max(maxOpacity, opacity);
			}
		}
		if (m_GCC_Group)
		{
			m_GCC_Group.GCC_SetContacts(m_aGCC_Contacts);
			m_GCC_Group.GCC_FollowContacts(m_mRadarIcons);
		}
		if (maxOpacity == m_fGCC_MaxOpacity)
			return;
		m_fGCC_MaxOpacity = maxOpacity;
		if (!m_GCC_Ring)
			return;
		if (maxOpacity > 0)
			GCC_CSI_HudFade.FollowContact(m_GCC_Ring, maxOpacity);
		else
			GCC_CSI_HudFade.To(m_GCC_Ring, maxOpacity);
	}

	// Core also loads without Lobby. Resolve its opt-in types once per HUD.
	protected typename m_GCC_SpectatorBody = "GC_LobbySpectatorBodyComponent".ToType();
	protected typename m_GCC_LobbyMode = "GC_LobbyGameMode".ToType();

	// CSI destroys out-of-range widgets immediately. Fade their last displayed position.
	override protected void RemoveRadarIcon(PlayerId playerID)
	{
		CSI_Icon icon = m_mRadarIcons.Get(playerID);
		if (playerID == SCR_PlayerController.GetLocalPlayerId() || !icon || !icon.GetRootWidget() || icon.GetRootWidget().GetOpacity() <= 0)
		{
			super.RemoveRadarIcon(playerID);
			return;
		}
		Widget widget = icon.GetRootWidget();
		m_mRadarIcons.Remove(playerID);
		m_mFieldOfViewFades.Remove(playerID);
		m_mIconSeats.Remove(playerID);
		m_mGCC_Departing.Set(playerID, icon);
		WidgetAnimationOpacity fade = GCC_CSI_HudFade.To(widget, 0);
		if (fade)
			fade.GetOnCompleted().Insert(GCC_OnContactHidden);
		else
			GCC_ClearDeparting(playerID);
	}

	protected void GCC_OnContactHidden(WidgetAnimationBase animation)
	{
		Widget widget = animation.GetWidget();
		foreach (int id, CSI_Icon pending : m_mGCC_Departing)
		{
			if (!pending || pending.GetRootWidget() != widget)
				continue;
			m_mGCC_Departing.Remove(id);
			widget.RemoveFromHierarchy();
			return;
		}
	}

	protected void GCC_ClearDeparting(int id)
	{
		CSI_Icon icon;
		if (!m_mGCC_Departing.Find(id, icon))
			return;
		m_mGCC_Departing.Remove(id);
		if (!icon)
			return;
		Widget widget = icon.GetRootWidget();
		AnimateWidget.StopAnimation(widget, WidgetAnimationOpacity);
		widget.RemoveFromHierarchy();
	}

	override protected void ClearRadarIcons()
	{
		while (!m_mGCC_Departing.IsEmpty())
			GCC_ClearDeparting(m_mGCC_Departing.GetKey(0));
		super.ClearRadarIcons();
	}

	// CSI draws squad members directly from their controlled entities, independently of HUD tags.
	override protected CSI_Icon GetOrCreateRadarIcon(PlayerId playerID)
	{
		float resumeOpacity;
		CSI_Icon departing = m_mGCC_Departing.Get(playerID);
		if (departing)
		{
			resumeOpacity = departing.GetRootWidget().GetOpacity();
			GCC_ClearDeparting(playerID);
		}
		IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerID);
		if (m_GCC_SpectatorBody && m_GCC_LobbyMode)
		{
			if (body && body.FindComponent(m_GCC_SpectatorBody) && GetGame().GetGameMode()
				&& GetGame().GetGameMode().IsInherited(m_GCC_LobbyMode))
			{
				super.RemoveRadarIcon(playerID);
				return null;
			}
		}

		CSI_Icon icon = super.GetOrCreateRadarIcon(playerID);
		if (icon)
		{
			icon.m_GCC_RadarBody = body;
			if (resumeOpacity > 0)
				icon.m_fGCC_SightOpacity = resumeOpacity;
		}
		return icon;
	}
}
