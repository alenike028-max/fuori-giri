def capitolo():
    # Ombre a scalini: luci e oggetti fermi, una cosa cambiata per volta, con il tempo di assestarsi.
    g=G(); yield from g.aspetta(3); g.e.set_actor_location(V(395,2360,100),False,True); g.guarda(0,-6); yield from g.aspetta(6); g.foto("0_base"); yield from g.aspetta(.8)
    prove=[("1_pagine16k",["r.Shadow.Virtual.MaxPhysicalPages 16384"]),("2_senza_calo",["r.Shadow.Virtual.DynamicRes.MaxResolutionLodBias 0"]),("3_lod4",["r.Shadow.Virtual.ResolutionLodBiasLocal -4"]),
        ("4_grossolane0",["r.Shadow.Virtual.MarkCoarsePagesLocal 0"]),("5_cache0",["r.Shadow.Virtual.Cache 0"]),("6_dither",["r.Shadow.Virtual.SMRT.TexelDitherScaleLocal 0","r.Shadow.Virtual.SMRT.MaxSlopeBiasLocal 10"]),("7_senza",["r.Shadow.Virtual.Enable 0"])]
    for n,c in prove:
        for k in c: g.cmd(k)
        yield from g.aspetta(5.0); g.foto(n); yield from g.aspetta(.8)
