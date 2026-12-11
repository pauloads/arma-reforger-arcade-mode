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
	protected float m_fReloadCheckAt = -1;	// FALLBACK: momento de conferir se a recarga do jogo agiu
	protected static const float RELOAD_CHECK_DELAY = 0.4;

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
			// R no posto de artilheiro: recarrega com a reserva do veiculo (mesmo sem esvaziar).
			// 09/12/2026: turret.reloadMode. Em FALLBACK, espera a recarga do jogo agir e so entra se ela
			// nao tem como (torre sem municao propria compativel), para nao conflitar.
			string reloadMode = ARC_Runtime.Get().GetConfig().turret.reloadMode;
			TurretControllerComponent gunner = GetGunnerTurret(player);
			if (reloadMode != "OFF" && gunner)
			{
				im.ActivateContext("ARC_LegGunnerContext");
				if (im.GetActionTriggered("ARC_LegTurretReload"))
				{
					if (reloadMode == "ALWAYS")
						TurretReload(player, false);
					else
						m_fReloadCheckAt = ARC_Util.Now() + RELOAD_CHECK_DELAY;
				}

				if (m_fReloadCheckAt >= 0 && ARC_Util.Now() >= m_fReloadCheckAt)
				{
					m_fReloadCheckAt = -1;
					FallbackReload(player, gunner);
				}

				if (reloadMode == "FALLBACK" && ARC_Runtime.Get().GetConfig().turret.autoFeed)
					AutoFeed(player, gunner);
			}
			else
			{
				m_fReloadCheckAt = -1;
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
	//! FALLBACK: a recarga do jogo ja comecou, ou a torre tem municao propria compativel? Entao e dela.
	protected void FallbackReload(IEntity player, TurretControllerComponent turret)
	{
		// So BEFORE_RELOADING e RELOADING contam como recarga do jogo em andamento. No Kurganets-25 do RHS a
		// torre fica presa em AFTER_RELOADING depois de uma recarga do jogo que nao tinha municao (log de
		// 09/12/2026, 22:35): tratar esse estado como "o jogo esta cuidando" bloqueava a recarga do mod.
		ETurretReloadState state = turret.GetReloadingState();
		if (state == ETurretReloadState.BEFORE_RELOADING || state == ETurretReloadState.RELOADING)
		{
			ARC_Log.Debug("VEH", "Turret reload: game reload running (state " + state + "); skipped");
			return;
		}

		BaseWeaponManagerComponent weapons = turret.GetWeaponManager();
		if (!weapons || !weapons.GetCurrentWeapon())
			return;
		BaseMagazineComponent mag = weapons.GetCurrentWeapon().GetCurrentMagazine();
		if (mag)
		{
			array<IEntity> own = {};
			CollectItems(turret.GetOwner(), own);
			int ownSpares = CountSpares(mag, own);
			if (ownSpares > 0)
			{
				ARC_Log.Debug("VEH", "Turret reload: turret has " + ownSpares + " own spare(s); left to the game");
				return;
			}
		}

		TurretReload(player, true);
	}

	//------------------------------------------------------------------------------------------------
	//! FALLBACK + turret.autoFeed (09/12/2026): na torre sem municao propria, completa o carregador assim que
	//! ele zera e ainda ha cartucho na camara. Sem isso a camara esvazia e o canhao nao atira mais (nenhuma API
	//! do jogo alimenta a camara; DoReloadWeaponWith exige a caixa no inventario da torre).
	protected int m_iNextFeedCheck;
	protected void AutoFeed(IEntity player, TurretControllerComponent turret)
	{
		int now = System.GetTickCount();
		if (now < m_iNextFeedCheck)
			return;
		m_iNextFeedCheck = now + 100;

		BaseWeaponManagerComponent weapons = turret.GetWeaponManager();
		if (!weapons)
			return;
		BaseWeaponComponent weapon = weapons.GetCurrentWeapon();
		if (!weapon)
			return;
		BaseMagazineComponent mag = weapon.GetCurrentMagazine();
		if (!mag || mag.GetAmmoCount() > 0)
			return;
		BaseMuzzleComponent muzzle = weapon.GetCurrentMuzzle();
		if (!muzzle || !muzzle.IsChamberingPossible() || !muzzle.IsCurrentBarrelChambered())
			return;
		ETurretReloadState state = turret.GetReloadingState();
		if (state == ETurretReloadState.BEFORE_RELOADING || state == ETurretReloadState.RELOADING)
			return;

		array<IEntity> own = {};
		CollectItems(turret.GetOwner(), own);
		if (CountSpares(mag, own) > 0)
			return;

		m_iNextFeedCheck = now + 1000;	// sem reserva: nao procura de novo a cada 0,1 s
		TurretReload(player, true);
	}

	//------------------------------------------------------------------------------------------------
	protected int CountSpares(BaseMagazineComponent mag, array<IEntity> items)
	{
		int n;
		foreach (IEntity item : items)
		{
			BaseMagazineComponent spare = BaseMagazineComponent.Cast(item.FindComponent(BaseMagazineComponent));
			if (spare && spare != mag && spare.GetAmmoCount() > 0 && SameMagazine(mag, spare))
				n++;
		}
		return n;
	}

	//------------------------------------------------------------------------------------------------
	//! R na torre: completa o carregador da arma atual com a municao dos reservas do veiculo.
	//! quiet (FALLBACK): sem a mensagem de carregador cheio, que seria ruido junto da recarga do jogo.
	//! 09/12/2026: com o carregador vazio ou o cano sem cartucho na camara, troca o carregador pela recarga
	//! nativa da torre (DoReloadWeaponWith). So mexer na contagem deixava o canhao do Kurganets-25 sem atirar.
	protected void TurretReload(IEntity player, bool quiet = false)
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

		bool chambered = true;
		BaseMuzzleComponent muzzle = weapon.GetCurrentMuzzle();
		if (muzzle && muzzle.IsChamberingPossible())
			chambered = muzzle.IsCurrentBarrelChambered();

		// junta os reservas compativeis guardados no veiculo e na torre
		array<IEntity> items = {};
		CollectItems(CompartmentAccessComponent.GetVehicleIn(player), items);
		CollectItems(turret.GetOwner(), items);

		ARC_Log.Info("VEH", string.Format("Turret reload: ammo=%1/%2 chambered=%3 spares=%4 quiet=%5 state=%6 overridden=%7", mag.GetAmmoCount(), mag.GetMaxAmmoCount(), chambered, CountSpares(mag, items), quiet, turret.GetReloadingState(), turret.GetIsOverridden()));

		if (!chambered)
		{
			if (SwapMagazine(turret, mag, items))
				return;
		}

		int need = mag.GetMaxAmmoCount() - mag.GetAmmoCount();
		if (need <= 0)
		{
			if (!quiet)
				Msg(ARC_Loc.T("legacy.reload_full"), 2500);
			return;
		}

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
	//! Recarga nativa da torre com o reserva compativel mais cheio. Devolve false se nao houve troca.
	protected bool SwapMagazine(TurretControllerComponent turret, BaseMagazineComponent mag, array<IEntity> items)
	{
		BaseMagazineComponent best;
		foreach (IEntity item : items)
		{
			BaseMagazineComponent spare = BaseMagazineComponent.Cast(item.FindComponent(BaseMagazineComponent));
			if (!spare || spare == mag || spare.GetAmmoCount() <= 0 || !SameMagazine(mag, spare))
				continue;
			if (!best || spare.GetAmmoCount() > best.GetAmmoCount())
				best = spare;
		}

		if (!best)
			return false;

		int count = best.GetAmmoCount();
		int max = best.GetMaxAmmoCount();

		// DoReloadWeaponWith so aceita carregador que esteja no inventario da propria torre (SCR_AISwitchMagazine).
		// Torres sem inventario proprio (Kurganets-25 do RHS): troca a caixa da arma pela do casco.
		bool ok;
		string how = "none";
		InventoryStorageManagerComponent turretInv = turret.GetInventoryManager();
		if (turretInv && turretInv.Contains(best.GetOwner()))
		{
			ok = turret.DoReloadWeaponWith(best.GetOwner());
			how = "DoReloadWeaponWith";
		}
		else
		{
			IEntity vehicle = turret.GetOwner().GetRootParent();
			InventoryStorageManagerComponent vehInv = InventoryStorageManagerComponent.Cast(vehicle.FindComponent(InventoryStorageManagerComponent));
			if (vehInv)
			{
				ok = vehInv.TrySwapItemStorages(mag.GetOwner(), best.GetOwner());
				how = "TrySwapItemStorages";
			}
		}
		ARC_Log.Info("VEH", string.Format("Turret reload: swap via %1 ok=%2 turretInv=%3", how, ok, turretInv != null));
		if (!ok)
			return false;

		Msg(string.Format(ARC_Loc.T("legacy.reload_done"), count, count, max), 3000);
		return true;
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
