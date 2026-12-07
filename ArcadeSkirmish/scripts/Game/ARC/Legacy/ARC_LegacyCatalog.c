// ArcadeSkirmish - ARC_LegacyCatalog.c
// Requisitos: LEG-T5 (EM F4, D-40). Copia de CLD_RIS_Catalog.c (42 veiculos fixos ate a Fase 4); trocas: prefixo.
// Gerado automaticamente: lista de veiculos da loja (categoria, nome, preco, prefab)
class ARC_LegacyCatalog
{
	static void Fill(notnull array<ref ARC_ShopItem> items)
	{
		items.Insert(new ARC_ShopItem("Leves", "UAZ-469 (jipe)", 50, "{259EE7B78C51B624}Prefabs/Vehicles/Wheeled/UAZ469/UAZ469.et"));
		items.Insert(new ARC_ShopItem("Leves", "M151A2 (jipe)", 50, "{47D94E1193A88497}Prefabs/Vehicles/Wheeled/M151A2/M151A2_transport.et"));
		items.Insert(new ARC_ShopItem("Leves", "Humvee M998", 100, "{B55C6990A6A9411B}Prefabs/Vehicles/Wheeled/M998/M998_covered.et"));
		items.Insert(new ARC_ShopItem("Leves", "UAZ-469 PKM", 200, "{0B4DEA8078B78A9B}Prefabs/Vehicles/Wheeled/UAZ469/UAZ469_PKM.et"));
		items.Insert(new ARC_ShopItem("Leves", "Humvee M2", 300, "{3EA6F47D95867114}Prefabs/Vehicles/Wheeled/M998/M1025_armed_M2HB.et"));
		items.Insert(new ARC_ShopItem("Leves", "Humvee M1151 MK19", 400, "{A35A4AE2AD56643E}Prefabs/Vehicles/Wheeled/M998/M1151_armed_MK19.et"));
		items.Insert(new ARC_ShopItem("Leves", "Tigr KORD", 400, "{AC12E5669B411D57}Prefabs/Vehicles/Wheeled/TIGR/KORD/GAZ_TIGR_v2_KORD.et"));
		items.Insert(new ARC_ShopItem("Leves", "M-ATV", 450, "{D9AC0E3578809137}Prefabs/Vehicles/Wheeled/M1240A1_MATV/M1240A1_MATV_Turret_Green.et"));
		items.Insert(new ARC_ShopItem("Leves", "MRAP Maxxpro M134", 500, "{23D2B8AEA404D55D}Prefabs/Vehicles/M1224/M1224_OD_M134.et"));
		items.Insert(new ARC_ShopItem("Leves", "JLTV M2", 450, "{E49B4C9AEA70BE3F}Prefabs/Vehicles/Wheeled/JLTV/OGPK/M2HB/JLTV_OGPK_M2HB.et"));
		items.Insert(new ARC_ShopItem("Leves", "UAZ Kornet (AT)", 600, "{E8D254FC24B032C2}Prefabs/Vehicles/Wheeled/UAZ469/UAZ469_Kornet.et"));
		items.Insert(new ARC_ShopItem("Leves", "Humvee TOW (AT)", 700, "{08DC83258B558A9E}Prefabs/Vehicles/Wheeled/M998/M1167_armed_TOW.et"));
		items.Insert(new ARC_ShopItem("Leves", "JLTV Javelin (AT)", 800, "{9B906EE7402FDA06}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/Javelin/JLTV_CROWS_II_Javelin.et"));
		items.Insert(new ARC_ShopItem("Caminhoes", "Ural transporte", 100, "{D9B91FAB817A6033}Prefabs/Vehicles/Wheeled/Ural4320/Ural4320_transport_covered.et"));
		items.Insert(new ARC_ShopItem("Caminhoes", "M923 transporte", 100, "{81FDAD5EB644CC3D}Prefabs/Vehicles/Wheeled/M923A1/M923A1_transport_covered.et"));
		items.Insert(new ARC_ShopItem("Caminhoes", "Ural municao", 250, "{3336BE330C4F355B}Prefabs/Vehicles/Wheeled/Ural4320/Ural4320_ammo.et"));
		items.Insert(new ARC_ShopItem("Caminhoes", "Ural reparo", 250, "{A5647958579A4149}Prefabs/Vehicles/Wheeled/Ural4320/Ural4320_repair.et"));
		items.Insert(new ARC_ShopItem("Caminhoes", "M1083 com M2", 350, "{BE134ED7F4CCB5B9}Prefabs/Vehicles/Wheeled/M1083/Armed/M1083_Transport_M2HB.et"));
		items.Insert(new ARC_ShopItem("Blindados", "BRDM-2", 600, "{254289B9C09904AB}Prefabs/Vehicles/Wheeled/BRDM2/BRDM2.et"));
		items.Insert(new ARC_ShopItem("Blindados", "BTR-70", 800, "{C012BB3488BEA0C2}Prefabs/Vehicles/Wheeled/BTR70/BTR70.et"));
		items.Insert(new ARC_ShopItem("Blindados", "LAV-25", 1000, "{0FBF8F010F81A4E5}Prefabs/Vehicles/Wheeled/LAV25/LAV25.et"));
		items.Insert(new ARC_ShopItem("Blindados", "Stryker CROWS", 900, "{E3DD72FD06BA2320}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Stryker_CROWS.et"));
		items.Insert(new ARC_ShopItem("Blindados", "Stryker Dragoon 30mm", 1300, "{45DDFA40E1CB6B82}Prefabs/Vehicles/Wheeled/Stryker/M1296/Stryker_Dragoon.et"));
		items.Insert(new ARC_ShopItem("Blindados", "Stryker MGS 105mm", 1600, "{A6783FAA5D516D68}Prefabs/Vehicles/Wheeled/Stryker/M1128/Stryker_MGS.et"));
		items.Insert(new ARC_ShopItem("Blindados", "K-17 Bumerang KORD", 900, "{137518B322EAA4D6}Prefabs/Vehicles/Wheeled/K17/APC_K17_Kord.et"));
		items.Insert(new ARC_ShopItem("Blindados", "K-17 Bumerang Epoch", 1400, "{F86AB1BD36B33407}Prefabs/Vehicles/Wheeled/K17/APC_K17_Epoch.et"));
		items.Insert(new ARC_ShopItem("Blindados", "BMP-1", 1000, "{6307F39383D2EEB9}Prefabs/Vehicles/Tracked/BMP1/BMP1_Green.et"));
		items.Insert(new ARC_ShopItem("Blindados", "BMP-3", 1500, "{3EE9E16403FE0354}Prefabs/Vehicles/Tracked/BMP3/BMP3_Green.et"));
		items.Insert(new ARC_ShopItem("Blindados", "M2A2 Bradley", 1500, "{24223D0679CDD612}Prefabs/Vehicles/Tracked/M2A2/M2A2_OD.et"));
		items.Insert(new ARC_ShopItem("Blindados", "M2A3 Bradley BUSK", 1800, "{B15B8D3E31D43639}Prefabs/Vehicles/Tracked/M2A2/M2A3/M2A3_BUSK_OD.et"));
		items.Insert(new ARC_ShopItem("Blindados", "Kurganets-25 57mm", 1800, "{B73C7716E00B4BC3}Prefabs/Vehicles/Tracked/Kurganets25/Kurganets25_57mm.et"));
		items.Insert(new ARC_ShopItem("Pesados", "T-14 Armata", 3000, "{48BB423641D40E77}Prefabs/Vehicles/Tracked/T14/Tank_T14.et"));
		items.Insert(new ARC_ShopItem("Pesados", "2S1 Gvozdika (artilharia)", 1500, "{D8136D90BE12445F}Prefabs/Vehicles/Tracked/2S1/Tank_2S1.et"));
		items.Insert(new ARC_ShopItem("Pesados", "BM-21 Grad (foguetes)", 1500, "{753091E32C4E2EE3}Prefabs/Vehicles/Wheeled/Ural_4320_Grad/BM 21-1_9M22.et"));
		items.Insert(new ARC_ShopItem("Pesados", "2B9 Vasilek (morteiro)", 1000, "{A78D786EFFDDC8FD}Prefabs/Vehicles/Wheeled/2B9/TF_Wheeled_2B9.et"));
		items.Insert(new ARC_ShopItem("Aereos", "UH-1H transporte", 800, "{70BAEEFC2D3FEE64}Prefabs/Vehicles/Helicopters/UH1H/UH1H.et"));
		items.Insert(new ARC_ShopItem("Aereos", "UH-1H armado", 1800, "{CB4D4CF7E887B2D0}Prefabs/Vehicles/Helicopters/UH1H/UH1H_armed_gunship_HEDP.et"));
		items.Insert(new ARC_ShopItem("Aereos", "Mi-8 transporte", 900, "{DF5CCB7C0FF049F4}Prefabs/Vehicles/Helicopters/Mi8MT/Mi8MT_unarmed_transport.et"));
		items.Insert(new ARC_ShopItem("Aereos", "Mi-8 armado", 2000, "{DBEC63C9DEE4358C}Prefabs/Vehicles/Helicopters/Mi8MT/Mi8MT_armed_gunship_HEDP.et"));
		items.Insert(new ARC_ShopItem("Aereos", "UH-60 Black Hawk", 1500, "{48F288F5BFF10D8B}Prefabs/Vehicles/Helicopters/AUS_MH60/AUS_UH60_armed.et"));
		items.Insert(new ARC_ShopItem("Aereos", "UH-60 foguetes Hydra", 2500, "{1529FD2C6A8162A1}Prefabs/Vehicles/Helicopters/AUS_MH60/AUS_UH60_Pylon_Quad_Hydra.et"));
		items.Insert(new ARC_ShopItem("Aereos", "Mi-8MTT-A (RHS)", 2500, "{4A465E25A866520E}Prefabs/Vehicles/Helicopters/Mi8MT/Mi8MTT-A_Black.et"));
	}
}
