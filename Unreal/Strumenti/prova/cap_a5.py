def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(0,5); yield from g.scatto("01_corridoio")
    def salto(x,y,zmin,nome,da=None):
        for n in range(5):
            if da: yield from g.cammina(da[0],da[1],45,10)
            yield from g.salta(x,y,True,6); yield from g.finche(lambda:not g.cade(),5)
            if g.piedi()>zmin: return esito(True,f"{nome} al tentativo {n+1}")
            yield from g.aspetta(.8)
        return esito(False,f"{nome}: {g.pos().to_tuple()}")
    # Ogni sette secondi la pompa spinge indietro per due e mezzo: si aspetta dietro una canna, poi si va.
    def al_riparo(x,y): yield from g.cammina(x,y,40,14); yield from g.finche(lambda:g.ora()%7<1,8)
    yield from g.cammina(520,120,50); g.guarda(20,25); yield from g.aspetta(.6); yield from g.scatto("02_bolle"); yield from g.cammina(1050,-60,50,12); g.guarda(0,0); yield from g.scatto("03_canne")
    yield from g.cammina(850,170,40,6); yield from g.zitti(); yield from al_riparo(850,170)
    yield from g.cammina(1500,-270,40,12); g.guarda(-90,0); yield from g.scatto("04_tappo"); yield from g.tieni(3.1,"05_preme"); yield from g.aspetta(.5); g.guarda(0,8); yield from g.cammina(1700,190,50,10); yield from g.aspetta(2); yield from al_riparo(1900,-180)
    yield from salto(2620,250,190,"primo ripiano",(2380,230)); g.guarda(-40,15); yield from g.scatto("06_ripiani"); 
    def secondo(k):
        alto=0
        if g.piedi()<190: yield from al_riparo(1900,-180); yield from salto(2620,200,190,f"primo ripiano {k}",(2380,230))
        yield from g.cammina(2680,185,25,2); yield from g.salta(2980,-215,True,6); yield from g.finche(lambda:not g.cade(),5)
        return esito(g.piedi()>320,f"secondo ripiano {k}: {g.pos().to_tuple()}")
    for k in range(5):
        if (yield from secondo(k)): break
    g.guarda(-90,0); yield from g.aspetta(.4); yield from g.tieni(3.5,"07_fascetta"); yield from g.aspetta(.5)
    fatto=False
    for n in range(4):
        if g.piedi()<300: yield from secondo(f"di nuovo {n}")
        yield from g.cammina(3100,-190,35,4); yield from g.salta(3650,-40,True,6); yield from g.finche(lambda:not g.cade(),5)
        if g.piedi()>440: fatto=True; break
    esito(fatto,f"sopra il gradino, prove {n+1}: {g.pos().to_tuple()}")
    yield from g.aspetta(.1); g.guarda(0,-10); yield from g.scatto("08_vaschetta"); yield from g.cammina(3850,0,50,6); yield from g.finche(lambda:not g.cade(),8); yield from g.cammina(4500,0,50,14); g.guarda(0,60)
    for n in "abcd": yield from g.aspetta(1.8); g.foto(f"09{n}_bruno")
    # Fuori dall'acqua Bruno lo deve vedere.
    for n in range(3): yield from g.salta(4700,0,True,6); g.foto(f"10_{n}_pelo"); yield from g.finche(lambda:not g.cade(),6); yield from g.aspetta(1.2)
    g.guarda(0,55); g.foto("11_dito"); yield from g.cammina(5700,540,40,18); g.guarda(90,0); yield from g.tieni(3.3,"12_crepa"); g.guarda(-20,5); yield from g.aspetta(1); g.foto("13_dopo")
    ok=yield from g.cammina(6420,0,60,16); esito(ok,"entra nel manicotto"); g.guarda(0,0); yield from g.scatto("14_manicotto"); yield from g.aspetta(7); g.foto("15_caldo"); yield from g.cammina(6900,0,60,10); yield from g.aspetta(6); g.foto("16_apre")
    yield from g.finche(lambda:g.pos().x>7100,12); g.foto("17_varco"); log("al termostato",g.pos().to_tuple()); yield from g.esci("d3")
