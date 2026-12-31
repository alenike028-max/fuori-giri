def capitolo():
    # Ombre a scalini: la stessa inquadratura con impostazioni diverse.
    g=G(); yield from g.aspetta(2.5); g.e.set_actor_location(V(3990,-300,100),False,True); g.guarda(0,2)
    prove=[("0_base",[]),("1_lod",["r.Shadow.Virtual.ResolutionLodBiasLocal -3"]),("2_mosse",["r.Shadow.Virtual.ResolutionLodBiasLocal -0.7","r.Shadow.Virtual.ResolutionLodBiasLocalMoving -2"]),
        ("3_lontane",["r.Shadow.Virtual.DistantLightMode 0"]),("4_pagine",["r.Shadow.Virtual.MaxPhysicalPages 16384"]),("5_smrt",["r.Shadow.Virtual.SMRT.RayCountLocal 0"]),("6_senza",["r.Shadow.Virtual.Enable 0"])]
    for n,c in prove:
        for k in c: g.cmd(k)
        yield from g.aspetta(2.0); g.foto(n); yield from g.aspetta(.6)
