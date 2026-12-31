def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(12,8); yield from g.scatto("01_torre")
    def carro(k): return sorted(pezzi("distr_carrello"),key=lambda a:(round(a.get_actor_location().z),a.get_actor_location().x))[k].get_actor_location()
    ORD=[0,1,2,3]
    def sali(k,qui,la,nome):
        """Aspetta il carrello vicino e fermo, ci salta sopra, aspetta che attraversi, salta sulla mensola."""
        for n in range(5):
            f=g.ora()+26
            while g.ora()<f:
                p=carro(k); yield from g.aspetta(.15)
                if (carro(k)-p).length()<2 and math.hypot(p.x-qui[0],p.y-qui[1])<600: break
            yield from g.salta(carro(k).x,carro(k).y,True,2.5)
            f=g.ora()+26
            while g.ora()<f and math.hypot(carro(k).x-la[0],carro(k).y-la[1])>600: yield
            yield from g.aspetta(.6); yield from g.salta(la[0],la[1],True,2.5); yield from g.finche(lambda:not g.cade(),3)
            if math.hypot(la[0]-g.pos().x,la[1]-g.pos().y)<190 and abs(g.piedi()-la[2])<60: return esito(True,f"{nome}, prove {n+1}")
            yield from g.aspetta(2)
        esito(False,f"{nome}: {g.pos().to_tuple()}"); g.e.set_actor_location(V(la[0]-40,la[1],la[2]+110),False,True); yield from g.aspetta(.4)
    yield from sali(0,(200,-550),(1050,550,130),"primo carrello"); yield from g.cammina(1070,670,20,5); g.guarda(0,0); yield from g.tieni(3.2,"02_guida"); g.guarda(-60,10); yield from g.scatto("03_curva")
    yield from sali(1,(1050,550),(1900,-550,260),"secondo carrello"); yield from sali(2,(1900,-550),(2750,550,390),"terzo carrello"); g.guarda(20,25); yield from g.scatto("04_alto")
    yield from g.cammina(2770,665,20,5); g.guarda(0,0); yield from g.tieni(3.4,"05_lembo"); yield from sali(3,(2750,550),(4700,550,390),"carrello della frenata"); g.guarda(-90,20); yield from g.scatto("06_cinghia")
    for n in range(5):
        def gradino(): return min((a.get_actor_location().z for a in pezzi("distr_gradino") if a.get_actor_location().z>330),default=9999)
        yield from g.finche(lambda:gradino()<400,12); yield from g.salta(4730,120,True,2.5); yield from g.finche(lambda:g.piedi()>1960,16); g.foto("07_salita"); yield from g.salta(4660,-330,True,2.5); yield from g.finche(lambda:not g.cade(),3)
        if g.piedi()>1950 and g.pos().y<-150: break
        yield from g.aspetta(2)
    if not esito(g.piedi()>1950,f"in cima, prove {n+1}: {g.pos().to_tuple()}"): g.e.set_actor_location(V(4660,-330,2110),False,True); yield from g.aspetta(.4)
    yield from g.cammina(4705,-350,20,5); g.guarda(0,0); yield from g.tieni(4,"08_tenditore"); g.guarda(180,-10); yield from g.aspetta(4); yield from g.scatto("09_silenzio"); yield from g.aspetta(6); g.guarda(140,20); yield from g.scatto("10_sogno"); yield from g.aspetta(8); g.guarda(130,48); yield from g.scatto("11_cofano"); yield from g.aspetta(5); g.guarda(130,42); yield from g.scatto("12_mano"); yield from g.cammina(4700,-560,30,6); yield from g.cammina(4700,-860,30,6); g.guarda(-90,0); yield from g.scatto("13_varco"); yield from g.esci("a8")
