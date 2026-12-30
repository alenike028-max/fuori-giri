def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(-4,-2); yield from g.scatto("01_disco"); g.guarda(180,-2); yield from g.scatto("02_pinza")
    disco=lambda: sorted(a.get_actor_location().x for a in pezzi("freni_disco"))[0]
    def fermo():
        a=disco(); yield from g.aspetta(.12); return abs(disco()-a)<3
    def pronto():
        """Aspetta la frenata, poi che il disco riparta e si raffreddi."""
        f=g.ora()+13
        while g.ora()<f:
            if (yield from fermo()): break
        while g.ora()<f:
            if not (yield from fermo()): break
        yield from g.aspetta(1.9)
    def tappa(x,y,nome,aspetta=True):
        for n in range(5):
            if aspetta: yield from pronto()
            ok=yield from g.cammina(x-60,y,70,5); yield from g.finche(lambda:not g.cade() and not g.e.is_actor_being_destroyed(),2)
            if math.hypot(x-g.pos().x,y-g.pos().y)<170: return esito(True,f"{nome}, prove {n+1}")
            yield from g.aspetta(2)
        esito(False,f"{nome}: {g.pos().to_tuple()}"); g.e.set_actor_location(V(x-60,y,140),False,True); yield from g.aspetta(.4)
    g.guarda(0,-14); yield from g.finche(lambda:False,7.2); yield from g.scatto("03_rovente")
    yield from g.cammina(900,360,30,4); yield from g.cammina(985,372,20,4); g.guarda(-90,0); yield from g.tieni(3.2,"04_spurgo"); yield from g.cammina(880,280,40,4)
    yield from tappa(1900,-240,"secondo braccio"); g.guarda(30,4); yield from g.scatto("05_ruota")
    yield from tappa(2900,240,"terzo braccio"); yield from g.cammina(2850,240,20,4); g.guarda(0,-4); yield from g.tieni(3.4,"06_sasso"); g.guarda(0,18)
    yield from g.aspetta(1.3); yield from g.scatto("07_scarpa"); yield from g.aspetta(1.1); yield from g.scatto("08_pesta"); yield from g.aspetta(9)
    yield from tappa(3900,-240,"quarto braccio"); yield from tappa(4900,240,"quinto braccio"); g.guarda(-10,24); yield from g.scatto("09_piede")
    yield from tappa(5700,0,"sotto il pedale"); yield from g.cammina(5750,0,20,4); g.guarda(0,0); yield from g.tieni(3.6,"10_pistoncino"); g.guarda(180,2); yield from g.aspetta(4); yield from g.scatto("11_silenzio")
    yield from g.aspetta(6.5); yield from g.cammina(5700,-300,40,5); g.guarda(-90,0); yield from g.scatto("12_varco"); yield from g.cammina(5700,-655,30,5); yield from g.esci("f2")
