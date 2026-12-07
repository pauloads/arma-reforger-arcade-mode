//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_VehicleModule.c
// Requisitos: LEG-T4 (EM F1, F2, F3)
// Port fiel de CLD_RIS.c: direcao e mira (:220-238), reticula (:1843-1929) e recarga da torre (:271-277, :1356-1484).
// Trocas mecanicas: prefixo, ShowMsg -> ARC_Notify, textos -> ARC_Loc, constantes -> ARC_Config.
// D-44: as mensagens que mandavam comprar municao na loja ficaram sem a parte da loja (a loja so vende veiculos).
//------------------------------------------------------------------------------------------------
class ARC_VehicleModule : ARC_GlobalModule
{
	protected ref ARC_Drive m_Drive;
	protected bool m_bDriving;
	protected ref ARC_TurretAim m_TurretAim;
	protected bool m_bTurretLock;
	protected bool m_bTurretHintShown;

	protected ref TraceParam m_CrossTrace = new TraceParam();
	protected ref array<IEntity> m_aCrossExclude = {};

	//------------------------------------------------------------------------------------------------
	override string GetId() { return "VEH"; }

	//------------------------------------------------------------------------------------------------
	override void Init(ARC_Runtime runtime)
	{
		m_Drive = new ARC_Drive();
		m_TurretAim = new ARC_TurretAim();
		runtime.GetEvents().m_OnPlayerBodyChanged.Insert(OnPlayerBodyChanged);
	}

	//------------------------------------------------------------------------------------------------
	override void Shutdown()
	{
		if (m_Drive)
			m_Drive.Release();
		ARC_Runtime runtime = ARC_Runtime.Get();
		if (runtime && runtime.GetEvents())
			runtime.GetEvents().m_OnPlayerBodyChanged.Remove(OnPlayerBodyChanged);
	}

	//------------------------------------------------------------------------------------------------
	//! S-02: na troca de corpo o veiculo nao fica acelerado sem dono e a mira e encerrada.
	protected void OnPlayerBodyChanged(IEntity oldBody, IEntity newBody)
	{
		m_Drive.Release();
		if (oldBody)
			m_TurretAim.Stop(oldBody);
	}

	//------------------------------------------------------------------------------------------------
	override void Tick(float dt)
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return;

		InputManager im = GetGame().GetInputManager();
		if (im)
		{
			// R no posto de artilheiro: recarrega com a reserva do veiculo (mesmo sem esvaziar)
			if (GetGunnerTurret(player))
			{
				im.ActivateContext("ARC_LegGunnerContext");
				if (im.GetActionTriggered("ARC_LegTurretReload"))
					TurretReload(player);
			}

			int driveState = m_Drive.Update(player, im);
			m_bDriving = driveState != ARC_Drive.STATE_OFF;
			if (driveState == ARC_Drive.STATE_STARTED)
				Msg(ARC_Loc.T("legacy.drive_start"), 6000);

			m_bTurretLock = m_TurretAim.Update(player, im);
			if (m_bTurretLock && !m_bTurretHintShown)
			{
				m_bTurretHintShown = true;
				Msg(ARC_Loc.T("legacy.turret_lock"), 4000);
			}
		}

		RefreshCrosshair(player);
	}

	//------------------------------------------------------------------------------------------------
	bool IsDriving() { return m_bDriving; }
	bool IsTurretLocked() { return m_bTurretLock; }
	string GetTurretModeName() { return m_TurretAim.GetModeName(); }

	//------------------------------------------------------------------------------------------------
	protected void Msg(string text, int durationMs)
	{
		ARC_Log.Info("VEH", text);
		ARC_Runtime.Get().GetNotify().Show(text, durationMs / 1000.0);
	}

	//------------------------------------------------------------------------------------------------
	protected TurretControllerComponent GetGunnerTurret(IEntity player)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(player);
		if (!character || !character.IsInVehicle())
			return null;

		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return null;

		BaseCompartmentSlot slot = access.GetCompartment();
		if (!slot)
			return null;

		return TurretControllerComponent.Cast(slot.GetController());
	}

	//------------------------------------------------------------------------------------------------
	//! R na torre: completa o carregador da arma atual com a municao dos reservas do veiculo
	protected void TurretReload(IEntity player)
	{
		TurretControllerComponent turret = GetGunnerTurret(player);
		if (!turret)
			return;

		BaseWeaponManagerComponent weapons = turret.GetWeaponManager();
		if (!weapons)
			return;

		BaseWeaponComponent weapon = weapons.GetCurrentWeapon();
		if (!weapon)
			return;

		BaseMagazineComponent mag = weapon.GetCurrentMagazine();
		if (!mag)
		{
			Msg(ARC_Loc.T("legacy.reload_no_mag"), 5000);
			return;
		}

		int need = mag.GetMaxAmmoCount() - mag.GetAmmoCount();
		if (need <= 0)
		{
			Msg(ARC_Loc.T("legacy.reload_full"), 2500);
			return;
		}

		// junta os reservas compativeis guardados no veiculo e na torre
		array<IEntity> items = {};
		CollectItems(CompartmentAccessComponent.GetVehicleIn(player), items);
		CollectItems(turret.GetOwner(), items);

		int moved;
		foreach (IEntity item : items)
		{
			if (need <= 0)
				break;

			BaseMagazineComponent spare = BaseMagazineComponent.Cast(item.FindComponent(BaseMagazineComponent));
			if (!spare || spare == mag || spare.GetAmmoCount() <= 0 || !SameMagazine(mag, spare))
				continue;

			int take = Math.Min(need, spare.GetAmmoCount());
			spare.SetAmmoCount(spare.GetAmmoCount() - take);
			need -= take;
			moved += take;

			if (spare.GetAmmoCount() <= 0)
				DeleteSpare(item);
		}

		if (moved == 0)
		{
			Msg(ARC_Loc.T("legacy.reload_no_reserve"), 5000);
			return;
		}

		mag.SetAmmoCount(mag.GetAmmoCount() + moved);
		Msg(string.Format(ARC_Loc.T("legacy.reload_done"), moved, mag.GetAmmoCount(), mag.GetMaxAmmoCount()), 3000);
	}

	//------------------------------------------------------------------------------------------------
	protected void CollectItems(IEntity ent, array<IEntity> items)
	{
		if (!ent)
			return;

		InventoryStorageManagerComponent storage = InventoryStorageManagerComponent.Cast(ent.FindComponent(InventoryStorageManagerComponent));
		if (!storage)
			return;

		array<IEntity> found = {};
		storage.GetItems(found);
		foreach (IEntity e : found)
		{
			if (!items.Contains(e))
				items.Insert(e);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Mesmo tipo de carregador (mesmo encaixe na arma ou mesmo prefab)
	protected bool SameMagazine(BaseMagazineComponent a, BaseMagazineComponent b)
	{
		BaseMagazineWell wa = a.GetMagazineWell();
		BaseMagazineWell wb = b.GetMagazineWell();
		if (wa && wb)
			return wa.Type() == wb.Type();

		EntityPrefabData pa = a.GetOwner().GetPrefabData();
		EntityPrefabData pb = b.GetOwner().GetPrefabData();
		return pa && pb && pa.GetPrefabName() == pb.GetPrefabName();
	}

	//------------------------------------------------------------------------------------------------
	protected void DeleteSpare(IEntity item)
	{
		IEntity parent = item.GetParent();
		while (parent)
		{
			InventoryStorageManagerComponent storage = InventoryStorageManagerComponent.Cast(parent.FindComponent(InventoryStorageManagerComponent));
			if (storage && storage.TryDeleteItem(item))
				return;

			parent = parent.GetParent();
		}

		SCR_EntityHelper.DeleteEntityAndChildren(item);
	}

	//------------------------------------------------------------------------------------------------
	//! Mira em terceira pessoa: mostra onde o cano da arma esta apontando (a pe ou na torre, sem mirar pela luneta)
	protected void RefreshCrosshair(IEntity player)
	{
		ARC_HudModule hud = ARC_HudModule.Cast(ARC_Runtime.Get().FindGlobal("HUD"));
		if (!hud)
			return;
		TextWidget cross = hud.GetCrossText();
		if (!cross)
			return;

		vector screen;
		bool show = CrosshairPos(player, screen);
		cross.SetVisible(show);
		if (show)
			FrameSlot.SetPos(cross, screen[0], screen[1]);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CrosshairPos(IEntity player, out vector screen)
	{
		if (!ARC_Runtime.Get().GetConfig().turret.showCrosshair)
			return false;

		ChimeraCharacter character = ChimeraCharacter.Cast(player);
		if (!character)
			return false;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller || !controller.IsInThirdPersonView())
			return false;

		BaseWeaponManagerComponent weapons;
		IEntity vehicle;
		if (character.IsInVehicle())
		{
			// no veiculo: so no posto de arma (torre), sem olhar pela mira/periscopio
			CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
			if (!access)
				return false;

			BaseCompartmentSlot slot = access.GetCompartment();
			if (!slot)
				return false;

			TurretControllerComponent turret = TurretControllerComponent.Cast(slot.GetController());
			if (!turret || turret.IsWeaponADS())
				return false;

			weapons = turret.GetWeaponManager();
			vehicle = slot.GetOwner();
			if (vehicle)
				vehicle = vehicle.GetRootParent();
		}
		else
		{
			if (controller.IsWeaponADS())
				return false;

			weapons = controller.GetWeaponManagerComponent();
		}

		if (!weapons || !weapons.GetCurrentWeapon())
			return false;

		vector muzzle[4];
		if (!weapons.GetCurrentMuzzleTransform(muzzle))
			return false;

		vector dir = muzzle[2].Normalized();
		if (dir.LengthSq() < 0.5)
			return false;

		// ate onde a bala vai: primeira coisa no caminho (ate 800 m)
		m_CrossTrace.Start = muzzle[3];
		m_CrossTrace.End = muzzle[3] + dir * 800;
		m_CrossTrace.Flags = TraceFlags.ENTS | TraceFlags.WORLD | TraceFlags.OCEAN;
		m_CrossTrace.LayerMask = EPhysicsLayerPresets.Projectile;
		m_CrossTrace.Exclude = null;
		m_aCrossExclude.Clear();
		m_aCrossExclude.Insert(player);
		m_aCrossExclude.Insert(weapons.GetCurrentWeapon().GetOwner());
		if (vehicle)
			m_aCrossExclude.Insert(vehicle);	// nao bater no proprio veiculo
		m_CrossTrace.ExcludeArray = m_aCrossExclude;

		BaseWorld world = GetGame().GetWorld();
		float hit = world.TraceMove(m_CrossTrace, null);
		vector aimPoint = m_CrossTrace.Start + (m_CrossTrace.End - m_CrossTrace.Start) * hit;

		screen = GetGame().GetWorkspace().ProjWorldToScreen(aimPoint, world);
		return screen[2] > 0;	// atras da camera: nao mostra
	}
}
