//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Module.c
// Requisitos: CORE-T3, RNF-05
// Classe-base dos modulos da escaramuca e registro com verificacao de dependencias.
//------------------------------------------------------------------------------------------------
class ARC_Module
{
	//------------------------------------------------------------------------------------------------
	//! Identificador curto do modulo, igual ao codigo da especificacao: "ESC", "TRC", "INF", "PRG", ...
	string GetId() { return ""; }

	//------------------------------------------------------------------------------------------------
	//! Identificadores dos modulos dos quais este depende (RNF-05).
	void GetDependencies(notnull array<string> outIds) { }

	//------------------------------------------------------------------------------------------------
	//! Intervalo de tick em segundos.
	float GetTickInterval() { return 1.0; }

	//------------------------------------------------------------------------------------------------
	//! Chamado uma vez, depois que a configuracao foi carregada e as dependencias verificadas.
	void Init(ARC_Core core) { }

	//------------------------------------------------------------------------------------------------
	//! Chamado ao iniciar a escaramuca.
	void OnSkirmishStart(ARC_SkirmishSetup setup) { }

	//------------------------------------------------------------------------------------------------
	//! Chamado no tick (somente com o core em RUNNING).
	void Tick(float dt) { }

	//------------------------------------------------------------------------------------------------
	//! Chamado ao encerrar a escaramuca ou destruir o core. Deve remover CallLater e widgets.
	void OnSkirmishEnd() { }

	//------------------------------------------------------------------------------------------------
	void Shutdown() { }
}

//------------------------------------------------------------------------------------------------
class ARC_ModuleRegistry
{
	protected ref array<ref ARC_Module> m_aModules = {};

	//------------------------------------------------------------------------------------------------
	//! Instancia os modulos ligados na ordem fixa e descarta os que tem dependencia faltando.
	//! Nao resolve cadeias de dependencia; na Fase 1 a unica e TRC -> ESC.
	void Build(ARC_Config cfg, ARC_Core core)
	{
		array<ref ARC_Module> candidates = {};
		if (cfg.modules.esc)
			candidates.Insert(new ARC_DirectorModule());
		if (cfg.modules.trc)
			candidates.Insert(new ARC_BodySwapModule());
		if (cfg.modules.inf)
			candidates.Insert(new ARC_SquadCommandModule());
		if (cfg.modules.prg)
			candidates.Insert(new ARC_AssistsModule());
		if (cfg.modules.art)
			candidates.Insert(new ARC_FireSupportModule());   // E11 (D-60): depois do PRG

		foreach (ARC_Module m : candidates)
		{
			array<string> deps = {};
			m.GetDependencies(deps);
			bool ok = true;
			foreach (string dep : deps)
			{
				if (!HasCandidate(candidates, dep))
				{
					ok = false;
					ARC_Log.Error("CORE", string.Format("Module %1 disabled: missing dependency %2", m.GetId(), dep));
					core.GetNotify().Show(string.Format(ARC_Loc.T("core.module_missing_dep"), m.GetId(), dep));
				}
			}
			if (ok)
				m_aModules.Insert(m);
		}

		foreach (ARC_Module m2 : m_aModules)
		{
			m2.Init(core);
			ARC_Log.Info("CORE", "Module initialized: " + m2.GetId());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasCandidate(array<ref ARC_Module> list, string id)
	{
		foreach (ARC_Module m : list)
		{
			if (m.GetId() == id)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	ARC_Module Find(string id)
	{
		foreach (ARC_Module m : m_aModules)
		{
			if (m.GetId() == id)
				return m;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	array<ref ARC_Module> GetAll() { return m_aModules; }
}
