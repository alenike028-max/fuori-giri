def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(0,4); yield from g.scatto("01_banco"); g.guarda(50,32); yield from g.aspetta(.4); yield from g.scatto("02_lui")
    lid=lambda: abs(pezzi("banco_coperchio")[0].get_actor_rotation().roll)
    yield from g.cammina(800,-250,25,8); g.guarda(0,0); yield from g.aspetta(2.2); yield from g.cammina(1300,330,25,6); g.guarda(-150,-5)
    for n in range(4): yield from g.aspetta(1.3); g.foto(f"03{'abcd'[n]}_ombra")
    yield from g.finche(lambda:lid()>80,6); esito(lid()>60,f"l'ombra apre la custodia: {lid():.0f} gradi")
    yield from g.cammina(1140,-225,25,8); g.guarda(-90,-8); yield from g.scatto("04_chiave"); yield from g.tieni(3.1,"05_spinge"); yield from g.aspetta(.6)
    su=False
    for n in range(4):
        yield from g.cammina(2380,-520,30,10); yield from g.salta(2580,-520,True,4); yield from g.aspetta(2.0)
        yield from g.cammina(2360,-420,40,3); yield from g.cammina(2360,320,40,5); yield from g.salta(2580,320,True,4); g.guarda(-90,5); yield from g.scatto(f"06_altalena_{n}") if n==0 else g.aspetta(.1)
        yield from g.finche(lambda:g.piedi()>200,8); yield from g.aspetta(.3); g.foto("07_su"); yield from g.salta(2960,320,True,5); yield from g.finche(lambda:not g.cade(),4)
        if g.piedi()>400: su=True; break
        yield from g.aspetta(1)
    esito(su,f"sul catalogo, prove {n+1}: {g.pos().to_tuple()}")
    if not su: g.e.set_actor_location(V(3000,0,540),False,True); yield from g.aspetta(1)
    yield from g.cammina(3400,-100,40,6); g.guarda(35,22); yield from g.scatto("08_gigante"); yield from g.cammina(3720,-150,40,6); yield from g.finche(lambda:not g.cade(),4)
    def attraversa(x,y,lim=40):
        """Si muove a scatti: quando la mano si alza sta fermo e la lascia all'ombra."""
        t=g.ora(); f=0
        while math.hypot(x-g.pos().x,y-g.pos().y)>45 and g.ora()<t+lim:
            r=[a for a in unreal.ObjectIterator(unreal.PointLight) if a.get_world() and "Default__" not in a.get_name() and a.point_light_component.get_editor_property("attenuation_radius")==420.0]
            su_=any(a.point_light_component.get_editor_property("intensity")>1 for a in r)
            if su_:
                if f<3: f+=1; g.foto(f"09_mano_{f}")
                yield from g.aspetta(.4); continue
            g.spingi(x-g.pos().x,y-g.pos().y); yield
        return esito(math.hypot(x-g.pos().x,y-g.pos().y)<70,f"sotto la mano fino a {x},{y} in {g.ora()-t:.0f} s")
    yield from attraversa(4180,-535); g.guarda(-90,-25); yield from g.tieni(3.5,"10_filo"); yield from g.aspetta(.8); g.foto("11_buio"); yield from attraversa(4740,-300)
    for x in (4910,5050,5190,5310): yield from g.salta(x,-300,True,3)
    g.guarda(0,5); yield from g.scatto("12_telefono"); yield from g.tieni(2.9,"13_cornetta"); yield from g.aspetta(1.2); g.foto("14_cade"); yield from g.cammina(5310,330,50,5); yield from g.finche(lambda:not g.cade(),4); g.guarda(180,30); yield from g.aspetta(2); g.foto("15_lui"); g.guarda(0,5); yield from g.aspetta(7); yield from g.cammina(5630,330,30,8); yield from g.scatto("16_varco"); yield from g.esci("c4")
