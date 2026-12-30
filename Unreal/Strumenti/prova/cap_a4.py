def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.2); g.guarda(15,-3); yield from g.scatto("01_lago")
    piano=lambda si: g.cmd("Input.+key LeftControl 1" if si else "Input.-key LeftControl")
    def battito():
        for a in pezzi("coppa_battito_0"): return a.get_actor_location()
    def su(x,y,nome):
        """Sale sulla paratia dalla nervatura che le passa sotto."""
        for n in range(4):
            lato=-1 if g.pos().x<x else 1
            yield from g.cammina(x+lato*200,y,45,10); g.guarda(0 if lato<0 else 180,-5); yield from g.salta(x,y)
            yield from g.finche(lambda:not g.cade(),4)
            if abs(g.pos().x-x)<90 and g.piedi()>100: return esito(True,f"{nome} al tentativo {n+1}")
            yield from g.aspetta(1)
        return esito(False,f"{nome}: {g.pos().to_tuple()}")
    def lungo(x,y,nome):
        """Cammina piano lungo la nervatura; se il Battito lo riporta via, lo dice."""
        piano(True); ok=yield from g.cammina(x,y,50,20); piano(False); return esito(ok,nome)
    # Prima si fa rumore apposta: il Battito deve arrivare e prenderlo.
    t=g.ora(); preso=False; k=1
    while g.ora()<t+28 and not preso:
        g.spingi(k,0)
        if g.pos().x>620: k=-1
        if g.pos().x<300: k=1
        b=battito()
        if b and int(g.ora()-t) in (6,9,12) and int(g.ora()-t) not in st: st[int(g.ora()-t)]=1; g.guarda(math.degrees(math.atan2(b.y-g.pos().y,b.x-g.pos().x)),-10); g.foto(f"02_battito_{int(g.ora()-t):02d}")
        preso=g.piedi()>60; yield
    esito(preso,f"chi fa rumore viene preso dopo {g.ora()-t:.0f} s"); g.foto("03_preso"); yield from g.finche(lambda:not g.cade(),5); yield from g.aspetta(1)
    if g.piedi()<100: yield from su(1500,-700,"prima paratia")
    log("sulla paratia",g.pos().to_tuple())
    yield from g.cammina(1500,-300,45,12); g.guarda(0,-20); yield from g.tieni(.8,"04_vite"); yield from g.aspetta(1.4); g.guarda(130,-10); g.foto("05_tonfo")
    yield from g.cammina(1500,-1330,40,14); g.guarda(-90,5); yield from g.scatto("06_bocca"); yield from g.tieni(3.4,"07_strappa"); yield from g.aspetta(.6)
    yield from g.cammina(1500,500,45,16); g.guarda(0,-15); yield from g.tieni(.8); yield from g.aspetta(1.5); yield from g.cammina(1500,700,40,8); yield from g.cammina(1660,700,40,4); yield from g.finche(lambda:not g.cade(),3)
    yield from lungo(2780,700,"nervatura tra le paratie"); yield from su(3000,700,"seconda paratia"); g.guarda(-30,-8); yield from g.scatto("08_pescante")
    yield from g.cammina(3000,900,40,6); yield from g.tieni(.8); yield from g.aspetta(1.5); yield from g.cammina(3000,700,40,6); yield from g.cammina(3160,700,40,4); yield from g.finche(lambda:not g.cade(),3)
    yield from lungo(4280,700,"nervatura verso il fondo"); yield from su(4500,700,"terza paratia"); yield from g.cammina(4500,1330,40,10); g.guarda(90,5); yield from g.tieni(3.4,"09_stringe"); yield from g.aspetta(.6)
    yield from g.cammina(4500,700,40,10); yield from g.tieni(.8); yield from g.aspetta(1.5); yield from g.cammina(4340,700,40,4); yield from g.finche(lambda:not g.cade(),3); yield from lungo(3750,640,"davanti al pescante")
    for n in range(4):
        g.guarda(-90,-5); yield from g.salta(3750,140); yield from g.finche(lambda:not g.cade(),4)
        if g.piedi()>40 and abs(g.pos().y)<280: break
        yield from g.aspetta(1.5); yield from g.cammina(3750,640,40,10)
    esito(g.piedi()>40,f"sul pescante {g.pos().to_tuple()}"); yield from g.cammina(3600,150,30,4); yield from g.cammina(3565,0,30,4); g.guarda(0,5); yield from g.tieni(3.4,"10_pompa")
    g.guarda(188,-20); yield from g.aspetta(11); g.foto("11_gorgo"); yield from g.aspetta(8); g.foto("12_scende"); yield from g.aspetta(8.5); g.foto("13_luce"); yield from g.aspetta(4); g.foto("14_dito"); yield from g.aspetta(9)
    yield from g.cammina(3300,0,60,6); yield from g.finche(lambda:not g.cade(),4); yield from g.aspetta(2); b=battito(); g.guarda(math.degrees(math.atan2(b.y-g.pos().y,b.x-g.pos().x)),-5); g.foto("15_battito"); log("fondo",g.pos().to_tuple(),"battito",b.to_tuple()); yield from g.aspetta(9); g.foto("16_addio"); yield from g.aspetta(14)
    log("adesso a",g.pos().to_tuple()); g.guarda(0,0); yield from g.scatto("17_uscita")
    # Dal fondo si risale sulle paratie con le nervature.
    for x in (3000,4500):
        if g.pos().x<x:
            yield from g.cammina(x-420,480,60,10); yield from g.salta(x-420,700); yield from g.finche(lambda:not g.cade(),4); yield from su(x,700,f"dal fondo vuoto sulla paratia {x}"); yield from g.cammina(x+170,700,40,4); yield from g.finche(lambda:not g.cade(),3)
    yield from g.cammina(5700,480,60,10); yield from g.cammina(5830,200,40,6); g.guarda(0,0); yield from g.scatto("18_varco"); yield from g.esci("a5")
