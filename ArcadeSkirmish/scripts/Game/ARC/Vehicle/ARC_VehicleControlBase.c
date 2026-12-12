//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_VehicleControlBase.c
// Requisitos: AER-T1 (fase-2/E1, D-35 revista)
// Base comum de quem assume um veiculo: guarda o veiculo e o estado ativo, troca de veiculo e soltura
// idempotente. A leitura de entrada nao fica aqui. Herdeiros: ARC_Drive (EM) e ARC_HeliSession (Fase 2).
//------------------------------------------------------------------------------------------------
class ARC_VehicleControlBase
{
	protected IEntity m_Vehicle;
	protected bool m_bActive;

	//------------------------------------------------------------------------------------------------
	//! Chamado depois de assumir 'vehicle'.
	protected void OnAcquire(IEntity vehicle) { }

	//------------------------------------------------------------------------------------------------
	//! Chamado ao soltar. 'vehicle' pode ser nulo (apagado): nunca falhar.
	protected void OnRelease(IEntity vehicle) { }

	//------------------------------------------------------------------------------------------------
	//! Assume 'vehicle'. Devolve true se mudou (outro veiculo ou estava inativo); false se ja era o atual.
	bool Acquire(IEntity vehicle)
	{
		if (m_bActive && vehicle == m_Vehicle)
			return false;
		Release();
		m_Vehicle = vehicle;
		m_bActive = true;
		OnAcquire(vehicle);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Idempotente.
	void Release()
	{
		if (m_bActive)
			OnRelease(m_Vehicle);
		m_bActive = false;
		m_Vehicle = null;
	}

	//------------------------------------------------------------------------------------------------
	bool IsActive() { return m_bActive; }

	//------------------------------------------------------------------------------------------------
	IEntity GetVehicle() { return m_Vehicle; }
}
