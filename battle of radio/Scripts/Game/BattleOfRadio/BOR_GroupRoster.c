//! Fills the squads of this mission from m_aUnitPrefabSlots.
//!
//! Since game 1.9 the engine creates squad members one by one and asks IsExpandComplete()
//! before each of them. SFD EchoLobby Fixes answers "complete" from the very start, so no
//! soldier is created and the lobby shows no factions. Here the group counts the soldiers it
//! has created itself: it is complete once every place was filled, and it is never refilled.
modded class SCR_AIGroup
{
	protected int m_iBORCreated;

	//------------------------------------------------------------------------------------------------
	//! Only squads of this mission, and never a squad that is being restored from a save
	protected bool BOR_OwnsRoster()
	{
		if (!m_aUnitPrefabSlots || m_aUnitPrefabSlots.IsEmpty() || EH_RestoredGroupRegistry.WasRestored(this))
			return false;

		BaseGameMode gameMode = GetGame().GetGameMode();
		return gameMode && gameMode.FindComponent(BOR_RadioTowerObjectiveComponent);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsExpandComplete()
	{
		if (!BOR_OwnsRoster())
			return super.IsExpandComplete();

		return m_iBORCreated >= m_aUnitPrefabSlots.Count();
	}

	//------------------------------------------------------------------------------------------------
	override bool ExpandOneMember()
	{
		if (!BOR_OwnsRoster())
			return super.ExpandOneMember();

		if (m_iBORCreated >= m_aUnitPrefabSlots.Count())
			return false;

		// false means the navmesh is not loaded yet, the engine tries again later
		if (!SpawnGroupMember(m_bSnapToTerrain, m_iBORCreated, m_aUnitPrefabSlots[m_iBORCreated], false, false))
			return false;

		m_iBORCreated++;
		if (m_iBORCreated == m_aUnitPrefabSlots.Count())
		{
			if (Event_OnAllDelayedEntitySpawned)
				Event_OnAllDelayedEntitySpawned.Invoke(this);

			InvokeEventOnInit();
		}

		return true;
	}
}
