def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.2); g.guarda(0,0); yield from g.scatto("01_buio")
    def eco(n=None):
        yield from g.tocca("F"); yield from g.aspetta(.45)
        if n: g.foto(n)
        yield from g.aspetta(.6)
    def foro(x,y,verso,nome):
        for n in range(4):
            yield from g.cammina(x-verso*150,y,30,8); g.guarda(0 if verso>0 else 180,0); yield from g.salta(x+verso*160,y,True,3); yield from g.finche(lambda:not g.cade(),3)
            if (g.pos().x-x)*verso>30: return esito(True,f"{nome} al tentativo {n+1}")
        return esito(False,f"{nome}: {g.pos().to_tuple()}")
    yield from eco("02_eco"); 
    for x,y in ((420,-300),(480,-500),(720,-500),(980,-330),(1040,0)): yield from g.cammina(x,y,40,6)
    g.guarda(0,5); yield from eco("03_paratia"); yield from foro(1200,0,1,"foro della prima paratia"); yield from eco("04_dopo")
    # Un colpo nel vapore deve ributtarlo indietro.
    yield from g.cammina(1450,-250,50,5); yield from g.cammina(1780,-420,50,6); q=g.pos().x; yield from g.tocca("F"); yield from g.aspetta(.12); g.foto("05_vampata"); yield from g.aspetta(2.2); esito(g.pos().x<q-150,f"la scintilla lo ributta indietro: {g.pos().to_tuple()}")
    # Prima il filtro e il perno, oltre la seconda paratia; poi si torna indietro alla guarnizione.
    for x,y in ((1450,-60),(1750,60),(2300,60),(2380,170),(2570,130),(2640,0)): yield from g.cammina(x,y,45,7)
    yield from foro(2800,0,1,"foro della seconda paratia"); g.guarda(-20,5); yield from eco("08_pompa"); yield from g.cammina(3080,-330,40,7); g.guarda(0,-15); yield from g.tieni(3.3,"09_filtro"); yield from g.aspetta(.6)
    yield from g.cammina(3080,-700,45,6); yield from g.cammina(3300,-900,40,6); g.guarda(-90,5); yield from g.tieni(3.5,"10_perno"); yield from g.aspetta(.6)
    for x,y in ((3080,-700),(3080,-200),(2960,0)): yield from g.cammina(x,y,45,7)
    yield from foro(2800,0,-1,"ritorno dalla seconda paratia")
    for x,y in ((2640,0),(2570,130),(2380,170),(2330,560),(2380,960)): yield from g.cammina(x,y,45,7)
    g.guarda(90,0); yield from g.scatto("06_goccia"); yield from g.tieni(3.1,"07_preme"); g.guarda(165,30); yield from g.aspetta(4.6); g.foto("11_occhio"); yield from g.aspetta(1.5); g.foto("12_sole"); yield from g.aspetta(4); g.foto("13_becco"); yield from g.aspetta(1)
    for x,y in ((2330,560),(2380,170),(2570,130),(2640,0)): yield from g.cammina(x,y,45,7)
    yield from foro(2800,0,1,"di nuovo la seconda paratia")
    for x,y in ((3080,60),(3500,130),(3680,320)): yield from g.cammina(x,y,50,8)
    for n in range(4):
        yield from g.salta(4060,320,True,3); yield from g.finche(lambda:not g.cade(),3)
        if g.piedi()>140: break
        yield from g.cammina(3680,320,40,5)
    esito(g.piedi()>140,f"sul galleggiante {g.pos().to_tuple()}"); g.guarda(185,-5); yield from g.aspetta(4); g.foto("14_sale"); yield from g.aspetta(9); g.foto("15_ambra"); yield from g.finche(lambda:g.piedi()>930,25); yield from g.aspetta(1.5); g.guarda(0,0); yield from g.cammina(4230,320,30,4); yield from g.scatto("16_varco"); yield from g.esci("a6")
