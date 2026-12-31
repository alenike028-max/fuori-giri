def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple())
    def giro(): return next(iter(pezzi("bloc_contatti"))).get_actor_rotation().roll
    def fermo(gradi): return lambda: abs(giro()-gradi)<1
    yield from g.aspetta(2.5); yield from g.scatto("01_arrivo"); yield from g.aspetta(4.5); yield from g.scatto("02_occhio"); yield from g.aspetta(4.2); yield from g.scatto("03_soffio"); yield from g.finche(lambda:not g.gm_parla(),26)
    g.guarda(0,2); yield from g.scatto("04_corridoio"); yield from g.cammina(1080,-185,30,8); g.guarda(0,-30); yield from g.ripara(0,"05_fermo")
    # Si aspetta il quarto di giro vicino alla parete di destra, poi si passa la prima porta.
    yield from g.cammina(1450,150,40,6); g.guarda(0,5); ok=yield from g.finche(lambda:giro()>30,26); esito(ok,"la stanza gira"); g.foto("06_gira"); yield from g.finche(fermo(90),12); yield from g.scatto("07_girata"); log("dopo il giro",g.pos().to_tuple())
    yield from g.cammina(1560,180,30,4); yield from g.cammina(1860,180,40,5); esito(g.pos().x>1750,f"oltre il primo disco {g.pos().to_tuple()}")
    yield from g.cammina(1980,0,40,4); yield from g.salta(2330,0,True,2.2); yield from g.cammina(2480,0,40,4); yield from g.salta(2880,0,True,2.2); esito(g.pos().x>2790,f"oltre le fessure {g.pos().to_tuple()}")
    n=0
    while n<4:
        ok=yield from g.finche(fermo(90),24); yield from g.cammina(2980,-150,40,6); g.guarda(0,-20)
        if giro()>89: break
        n+=1
    yield from g.ripara(1,"08_secondo",30)
    yield from g.cammina(3180,0,60,5); ok=yield from g.finche(fermo(0),26); yield from g.scatto("09_diritta"); yield from g.cammina(3240,-180,35,6); yield from g.cammina(3560,-180,40,5); esito(g.pos().x>3450,f"oltre il secondo disco {g.pos().to_tuple()}")
    yield from g.finche(fermo(0),26); yield from g.cammina(4570,190,35,10); g.guarda(0,-30)
    if giro()>1: yield from g.finche(fermo(0),26); yield from g.cammina(4570,190,35,6)
    yield from g.ripara(2,"10_terzo",30); g.guarda(180,0)
    for k in range(9): yield from g.aspetta(1.6); g.foto(f"11_fine_{k}")
    yield from g.finche(lambda:not g.gm_parla(),20); g.guarda(0,0); yield from g.cammina(5020,0,40,8); yield from g.scatto("12_varco"); yield from g.cammina(5080,0,35,4); yield from g.esci("c4")
