def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(-8,-4); yield from g.scatto("01_cambio"); g.guarda(-10,20); yield from g.scatto("02_alto")
    def fermi():
        """Aspetta che i bracci siano fermi: e il momento di passare."""
        a=lambda:pezzi("cambio_braccio")[0].get_actor_rotation().yaw
        t=g.ora()
        while g.ora()<t+14:
            x=a(); yield from g.aspetta(.15)
            if abs(a()-x)<.35: return
    def tappa(tappe,arrivo,nome):
        for n in range(6):
            yield from fermi()
            for x,y in tappe: yield from g.salta(x,y,True,3)
            yield from g.finche(lambda:not g.cade(),4)
            if math.hypot(arrivo[0]-g.pos().x,arrivo[1]-g.pos().y)<230: return esito(True,f"{nome}, prove {n+1}")
            yield from g.aspetta(1.5); yield from g.cammina(g.pos().x+40,g.pos().y,30,1)
        esito(False,f"{nome}: {g.pos().to_tuple()}"); g.e.set_actor_location(V(arrivo[0],arrivo[1],110),False,True); yield from g.aspetta(.5)
    yield from tappa(((560,140),(1010,60),(1480,-60),(1870,-120),(2230,-200)),(2300,-230),"prime due giostre")
    yield from g.cammina(2235,-385,25,5); g.guarda(0,0); yield from g.tieni(3.2,"03_forcella"); g.guarda(60,30); yield from g.scatto("04_bruno"); yield from g.cammina(2180,-60,40,3); yield from g.aspetta(7)
    yield from tappa(((2700,-20),(3150,60),(3600,240),(4010,250),(4390,150)),(4440,100),"terza e quarta giostra")
    yield from g.cammina(4370,50,25,5); g.guarda(-90,-8); yield from g.tieni(3.5,"05_scheggia"); g.guarda(0,-6); yield from g.scatto("06_ultima")
    yield from tappa(((4850,210),(5290,190),(5660,60)),(5710,0),"ultima giostra")
    yield from g.cammina(5670,-110,25,5); g.guarda(0,0); yield from g.tieni(3.5,"07_folle"); g.guarda(180,0); yield from g.scatto("08_silenzio"); yield from g.aspetta(8); yield from g.cammina(5760,120,30,5); g.guarda(0,0); yield from g.scatto("09_varco"); yield from g.esci("d2")
