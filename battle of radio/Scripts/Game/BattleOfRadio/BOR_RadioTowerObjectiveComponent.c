[ComponentEditorProps(category: "Battle of Radio", description: "Attackers win when the radio tower is blown up, defenders win when the time runs out. Put it on EH_LobbyGameMode.")]
class BOR_RadioTowerObjectiveComponentClass : ScriptComponentClass
{
}

//! Works on the server only: EH_LobbyGameMode replicates the messages and the winner itself.
class BOR_RadioTowerObjectiveComponent : ScriptComponent
{
	[Attribute("3841 163 4312", UIWidgets.Coords, "Position of the radio tower", category: "Radio tower")]
	protected vector m_vTowerPosition;

	[Attribute("15", UIWidgets.EditBox, "Search radius around the position (m)", category: "Radio tower")]
	protected float m_fSearchRadius;

	[Attribute("TransmitterTower_01", UIWidgets.EditBox, "Part of the tower prefab or model name", category: "Radio tower")]
	protected string m_sTowerName;

	[Attribute("1", UIWidgets.CheckBox, "Only planted charges can damage the tower (no rockets, grenades or vehicle guns)", category: "Radio tower")]
	protected bool m_bOnlyCharges;

	[Attribute("US", UIWidgets.EditBox, "Wins when the tower is destroyed", category: "Radio tower")]
	protected FactionKey m_sAttackers;

	[Attribute("USSR", UIWidgets.EditBox, "Wins when the time runs out", category: "Radio tower")]
	protected FactionKey m_sDefenders;

	[Attribute("60", UIWidgets.EditBox, "Battle time in minutes, counted after the common freezetime", category: "Radio tower")]
	protected int m_iBattleMinutes;

	[Attribute("10", UIWidgets.EditBox, "Seconds between the final message and the end of the mission", category: "Radio tower")]
	protected int m_iEndDelay;

	protected static const int CHECK_PERIOD_MS = 1000;
	protected static const ref array<int> WARNING_MINUTES = {30, 15, 5, 1};

	//! The tower that takes damage from planted charges only
	protected static IEntity s_ProtectedTower;

	protected EH_LobbyGameMode m_GameMode;
	protected IEntity m_Tower;
	protected bool m_bTowerFound;
	protected bool m_bFinished;
	protected int m_iLastSecondsLeft = int.MAX;

	//------------------------------------------------------------------------------------------------
	static bool IsProtectedTower(IEntity entity)
	{
		return s_ProtectedTower && s_ProtectedTower == entity;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		m_GameMode = EH_LobbyGameMode.Cast(owner);
		if (!m_GameMode)
		{
			Print("BOR: the radio tower component must be on EH_LobbyGameMode", LogLevel.ERROR);
			return;
		}

		GetGame().GetCallqueue().CallLater(Check, CHECK_PERIOD_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(Check);
			GetGame().GetCallqueue().Remove(EndMission);
		}

		s_ProtectedTower = null;
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check()
	{
		if (m_bFinished)
			return;

		if (!m_bTowerFound)
			FindTower();

		if (m_GameMode.GetState() != SCR_EGameModeState.GAME)
			return;

		if (m_bTowerFound && IsTowerDestroyed())
		{
			Finish(m_sAttackers, "Радіовежу підірвано! Перемога атаки.");
			return;
		}

		int secondsLeft = m_GameMode.GetCommonFreezetimeCountdown() + m_iBattleMinutes * 60 - m_GameMode.GetGameStateElapsed();
		if (secondsLeft <= 0)
		{
			// without a tower nobody could have won by blowing it up, leave the decision to the admin
			if (m_bTowerFound)
				Finish(m_sDefenders, "Час вийшов, радіовежа вціліла! Перемога оборони.");
			return;
		}

		foreach (int minutes : WARNING_MINUTES)
		{
			int mark = minutes * 60;
			if (minutes < m_iBattleMinutes && secondsLeft <= mark && m_iLastSecondsLeft > mark && m_iLastSecondsLeft != int.MAX)
				m_GameMode.ShowMessageOverlay(string.Format("До кінця бою залишилося: %1 хв", minutes));
		}

		m_iLastSecondsLeft = secondsLeft;
	}

	//------------------------------------------------------------------------------------------------
	protected void FindTower()
	{
		GetGame().GetWorld().QueryEntitiesBySphere(m_vTowerPosition, m_fSearchRadius, OnEntityFound);
		if (m_Tower)
		{
			m_bTowerFound = true;
			if (m_bOnlyCharges)
				s_ProtectedTower = m_Tower;

			Print("BOR: radio tower found at " + m_Tower.GetOrigin());
			return;
		}

		if (m_GameMode.GetState() == SCR_EGameModeState.GAME)
			Print("BOR: no radio tower at " + m_vTowerPosition, LogLevel.ERROR);
	}

	//------------------------------------------------------------------------------------------------
	//! \return false stops the query
	protected bool OnEntityFound(IEntity entity)
	{
		if (!HasTowerName(entity))
			return true;

		if (!SCR_DestructionMultiPhaseComponent.Cast(entity.FindComponent(SCR_DestructionMultiPhaseComponent)))
			return true;

		m_Tower = entity;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Towers that belong to the terrain have no prefab name at runtime, so the model is checked too
	protected bool HasTowerName(IEntity entity)
	{
		EntityPrefabData prefabData = entity.GetPrefabData();
		if (prefabData && prefabData.GetPrefabName().Contains(m_sTowerName))
			return true;

		VObject model = entity.GetVObject();
		return model && model.GetResourceName().Contains(m_sTowerName);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsTowerDestroyed()
	{
		if (!m_Tower || m_Tower.IsDeleted())
			return true;

		SCR_DestructionMultiPhaseComponent destruction = SCR_DestructionMultiPhaseComponent.Cast(m_Tower.FindComponent(SCR_DestructionMultiPhaseComponent));
		return destruction && (destruction.GetState() == EDamageState.DESTROYED || !destruction.GetIsInInitialDamagePhase());
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish(FactionKey winner, string message)
	{
		m_bFinished = true;
		Print("BOR: winner " + winner);
		m_GameMode.SetWinnerFaction(winner);
		m_GameMode.ShowMessageOverlay(message);
		GetGame().GetCallqueue().CallLater(EndMission, m_iEndDelay * 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void EndMission()
	{
		// an admin may have ended the mission already
		if (m_GameMode.GetState() == SCR_EGameModeState.GAME)
			m_GameMode.SetNextGameMode();
	}
}

modded class SCR_DestructionMultiPhaseComponent
{
	//------------------------------------------------------------------------------------------------
	//! \return true when the damage must be ignored
	override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
	{
		if (BOR_RadioTowerObjectiveComponent.IsProtectedTower(GetOwner()) && !SCR_ExplosiveChargeComponent.BOR_HasJustDetonated(GetOwner().GetOrigin()))
			return true;

		return super.HijackDamageHandling(damageContext);
	}
}

//! A blast does not tell the target what exploded, so the charges themselves are watched
modded class SCR_ExplosiveChargeComponent
{
	protected static const float BOR_CHARGE_RADIUS = 20;
	protected static const int BOR_BLAST_MS = 500;

	protected static ref array<SCR_ExplosiveChargeComponent> s_aBORCharges = {};
	protected static vector s_vBORLastBlast;
	protected static int s_iBORLastBlastTime = -1;

	//------------------------------------------------------------------------------------------------
	//! \return true when a planted charge is exploding, or exploded a moment ago, near the position
	static bool BOR_HasJustDetonated(vector position)
	{
		if (s_iBORLastBlastTime != -1 && System.GetTickCount() - s_iBORLastBlastTime <= BOR_BLAST_MS && vector.Distance(position, s_vBORLastBlast) <= BOR_CHARGE_RADIUS)
			return true;

		foreach (SCR_ExplosiveChargeComponent charge : s_aBORCharges)
		{
			if (charge && charge.BOR_IsTriggered() && vector.Distance(position, charge.GetOwner().GetOrigin()) <= BOR_CHARGE_RADIUS)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool BOR_IsTriggered()
	{
		return m_Trigger && m_Trigger.WasTriggered();
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		if (Replication.IsServer() && !s_aBORCharges.Contains(this))
			s_aBORCharges.Insert(this);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (s_aBORCharges.Contains(this))
		{
			s_aBORCharges.RemoveItem(this);
			if (BOR_IsTriggered())
			{
				s_vBORLastBlast = owner.GetOrigin();
				s_iBORLastBlastTime = System.GetTickCount();
			}
		}

		super.OnDelete(owner);
	}
}
