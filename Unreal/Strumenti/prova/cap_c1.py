def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.2); g.guarda(0,0); yield from g.scatto("01_navata")
    D=sorted(pezzi("testata_piattello"),key=lambda a:(a.get_actor_location().x,a.get_actor_location().y)); log("piattelli",len(D))
    def disco(x,y): return min(D,key=lambda a:abs(a.get_actor_location().x-x)+abs(a.get_actor_location().y-y))
    def attraversa(xs,lato,dopo,nome):
        """Da un cavalletto al prossimo, sui piattelli di una fila, tenendosi di lato allo stelo."""
        y=lato*230-lato*88
        for giro in range(5):
            yield from g.cammina(xs[0]-235,y)
            for i,x in enumerate(xs):
                d=disco(x,lato*230)
                yield from g.finche(lambda:-150<d.get_actor_location().z-g.piedi()<70,6)
                if i==1 and giro==0: yield from g.scatto(nome)
                ok=yield from g.salta(x,y)
                if not ok or g.piedi()<-320: break
            else:
                yield from g.finche(lambda:g.piedi()>-90,5); ok=yield from g.salta(dopo,y)
                if ok and g.piedi()>-20: yield from g.cammina(dopo+30,y,40,2) # dall'ultimo piattello alla terra ferma
                if ok and g.piedi()>-20 and g.pos().x>dopo-50: return esito(True,f"{nome}: attraversata al tentativo {giro+1}")
            yield from g.finche(lambda:g.piedi()>-20 and not g.cade(),8); yield from g.aspetta(.4)
        return esito(False,f"{nome}: non attraversata, fermo a {g.pos().to_tuple()}")
    # cadere: la molla riporta su
    yield from g.cammina(560,0); t=g.ora()
    while g.ora()<t+1.2: g.spingi(1,0); yield
    b=yield from g.finche(lambda:g.pos().z<-560,4); g.foto("02_fondo"); yield from g.aspetta(.9); g.foto("03_risale")
    ok=yield from g.finche(lambda:g.piedi()>-20 and not g.cade() and g.pos().x<620,8); esito(b and ok,"chi cade viene riportato sul cavalletto")
    yield from attraversa([800,1200,1600,2000],1,2260,"04_piattelli")
    yield from g.cammina(2500,-560); g.guarda(-90,-5); yield from g.aspetta(.5); g.foto("05_cappello"); yield from g.tieni(3.2,"06_stringe"); yield from g.zitti(); yield from g.aspetta(.5) # finche parlano la strada e sbarrata a x 2800
    g.guarda(0,0)
    for giro in range(6):
        yield from g.cammina(2765,-318)
        for x in (3000,3400,3800):
            d=disco(x,-230); yield from g.finche(lambda:-150<d.get_actor_location().z-g.piedi()<70,6)
            ok=yield from g.salta(x,-318)
            if not ok: break
        if not ok or g.piedi()<-320: yield from g.finche(lambda:g.piedi()>-20 and not g.cade(),8); yield from g.aspetta(.4); continue
        g.guarda(-60,10); s=yield from g.finche(lambda:g.e.get_velocity().z>1000,18)
        if not s: log("NOTA nessun lancio"); continue
        g.foto("07_lancio"); due=False; t=g.ora()
        while g.ora()<t+3:
            if g.piedi()>250 or due: g.spingi(3860-g.pos().x,-590-g.pos().y)
            if not due and g.e.get_velocity().z<30: due=True; yield from g.tocca("SpaceBar")
            if due and not g.cade(): break
            yield
        if g.piedi()>380: break
        log("NOTA lancio mancato, piedi a",round(g.piedi())); yield from g.finche(lambda:g.piedi()>-20 and not g.cade(),8)
    if not esito(g.piedi()>380,f"sulla canalina alta al tentativo {giro+1}"): g.e.set_actor_location(V(3860,-590,500),False,True); yield from g.aspetta(.5)
    yield from g.cammina(3890,-600,30); g.guarda(-90,-5); yield from g.aspetta(.4); g.foto("08_registro"); yield from g.tieni(3.2,"09_quarto"); yield from g.aspetta(.6)
    g.guarda(0,-5); yield from g.scatto("10_canalina"); yield from g.cammina(4600,-560); yield from g.finche(lambda:not g.cade(),3); yield from g.cammina(4520,-300); yield from g.cammina(4560,0); yield from g.cammina(4700,0) # attorno alla gamba del cavalletto
    g.guarda(0,38); t=g.ora()
    for n,q in (("a",3),("b",8),("c",10.5),("d",12.4),("e",14),("f",16)):
        while g.ora()<t+q: yield
        g.foto(f"11{n}_sara")
    g.guarda(0,0); yield from g.scatto("12_colata")
    # si passa quando smette di versare
    for giro in range(6):
        C=pezzi("testata_colata")[0]
        yield from g.finche(lambda:not C.get_editor_property("hidden"),12); yield from g.finche(lambda:C.get_editor_property("hidden"),12)
        if (yield from attraversa([5200,5600,6000,6400],1,6680,"13_olio")): break
    yield from g.cammina(6750,0); g.guarda(180,35); t=g.ora()
    for n,q in (("a",1.5),("b",3),("c",4.5),("d",6)):
        while g.ora()<t+q: yield
        g.foto(f"14{n}_mano")
    yield from g.aspetta(4); yield from g.cammina(6900,555,30); g.guarda(90,-5); yield from g.aspetta(.5); g.foto("15_fango"); yield from g.tieni(2.6,"16_strappa"); g.guarda(0,0)
    yield from g.aspetta(4); g.foto("17_ricordo"); yield from g.aspetta(7); yield from g.cammina(7140,0,30); yield from g.aspetta(1.5); g.foto("18_varco"); yield from g.esci("e1")
