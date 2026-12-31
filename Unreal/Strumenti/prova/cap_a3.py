def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(3); yield from g.scatto("01_arrivo")
    for k in range(4): g.guarda(90*k,4); yield from g.aspetta(1); g.foto(f"02_giro_{k}"); yield from g.aspetta(.5)
