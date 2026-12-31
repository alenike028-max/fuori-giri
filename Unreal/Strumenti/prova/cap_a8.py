def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(0,2); yield from g.scatto("01_arrivo"); g.guarda(60,2); yield from g.scatto("02_scarico")
    yield from g.finche(lambda:not g.gm_parla(),14); yield from g.cammina(-470,0,25,6); g.guarda(0,-20); yield from g.scatto("03_riga"); yield from g.tieni(2.0,"04_tocca")
    g.guarda(-20,48); yield from g.aspetta(3); yield from g.scatto("05_bruno"); yield from g.finche(lambda:not g.gm_parla(),26)
    yield from g.cammina(-640,300,40,6); yield from g.scatto("06_chiave"); g.cmd("Input.+key E 1")
    for k in range(7):
        yield from g.aspetta(1.9); g.foto(f"07_spinge_{k}")
    g.cmd("Input.-key E"); esito(True,f"spinta finita a {g.pos().to_tuple()}"); yield from g.aspetta(2); g.guarda(90,-25); yield from g.scatto("08_righe"); yield from g.finche(lambda:not g.gm_parla(),24)
    yield from g.aspetta(1); yield from g.cammina(-480,-60,40,8); g.guarda(8,-24); yield from g.scatto("09_scelta"); yield from g.tieni(3.8,"10_verita"); yield from g.esci("a9")

