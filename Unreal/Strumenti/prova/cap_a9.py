def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(0,3); yield from g.scatto("01_statale")
    import unreal as u
    ok=False
    def auto(): return [a.get_actor_location() for n in ("vera_berlina","vera_coupe") for a in pezzi(n) if not a.get_editor_property("hidden") and a.get_actor_location().z>-50]
    def schiva(fino,lim):
        """Va avanti scegliendo ogni volta la striscia piu libera."""
        t=g.ora(); foto=0
        while g.pos().x<fino and g.ora()<t+lim:
            q=g.pos(); L=[p for p in auto() if -200<p.x-q.x<1500]
            peso=lambda y: sum(3000/(200+max(0,p.x-q.x)) for p in L if abs(p.y-y)<210)+abs(y-q.y)/900
            y=min((-290,0,290) if fino>1900 or q.x<1300 else (-290,0,290),key=peso); g.spingi(1 if abs(y-q.y)<60 or not L else .55,max(-1,min(1,(y-q.y)/90))); 
            if L and foto<2 and min(p.x-q.x for p in L)<700: foto+=1; g.foto(f"02_auto_{foto}")
            yield
        return g.pos().x>=fino-30
    ok=yield from schiva(1500,25); esito(ok,f"prima metà della strada: {g.pos().to_tuple()}"); yield from g.cammina(1700,-430,40,8); g.guarda(0,-8); yield from g.scatto("03_sos"); yield from g.tieni(3,"04_risponde")
    ok=yield from schiva(3050,30); esito(ok,f"seconda metà: {g.pos().to_tuple()}"); yield from g.cammina(3290,0,40,6); g.guarda(0,-12); yield from g.scatto("05_vuoto")
    nomi=("notte_cofano","notte_porta","notte_vetro","notte_ruota"); fatto=False
    for n in range(5):
        S_=sorted((a for k in nomi for a in pezzi(k)),key=lambda a:a.get_actor_location().x)
        if g.pos().x<3400: yield from g.cammina(3340,S_[0].get_actor_location().y*.5,25,5)
        for i,a in enumerate(S_):
            p=a.get_actor_location(); yield from g.salta(p.x,p.y,True,4); yield from g.finche(lambda:not g.cade(),3)
            if n==0 and i==2: g.guarda(0,-10); g.foto("06_sospeso")
            if g.pos().x<3400 or g.piedi()<-250: break
            yield from g.aspetta(.3)
        else:
            yield from g.salta(5330,0,True,5); yield from g.finche(lambda:not g.cade(),4)
        if g.pos().x>5180 and g.piedi()>-20: fatto=True; break
        yield from g.finche(lambda:g.pos().x<3500 and not g.cade(),6); yield from g.aspetta(1.2)
    esito(fatto,f"il vuoto, prove {n+1}: {g.pos().to_tuple()}")
    if not fatto: g.e.set_actor_location(u.Vector(5400,-200,100),False,True)
    yield from g.cammina(6300,-330,40,10); g.guarda(35,-3); yield from g.scatto("07_auto_vera"); yield from g.cammina(6900,-330,40,10); g.guarda(20,-3); g.foto("08_sbanda"); yield from g.cammina(7200,-150,40,10)
    for k in range(6): yield from g.cammina(7180,-250 if k%2 else -60,30,3)
    g.guarda(0,-5); yield from g.scatto("09_traverso"); yield from g.cammina(7330,168,30,8); g.guarda(0,-25); yield from g.tieni(3.6,"10_dado"); yield from g.cammina(7310,20,30,6); g.guarda(0,0); yield from g.tieni(2.4,"11_dentro"); yield from g.aspetta(4)
    yield from g.cammina(7250,-400,40,6); yield from g.cammina(7750,-380,50,8); g.guarda(35,25); yield from g.aspetta(2); g.foto("12_specchio"); g.guarda(0,8); yield from g.aspetta(8); g.foto("13_banco"); yield from g.cammina(8900,0,40,10); yield from g.aspetta(1); g.foto("14_varco"); yield from g.esci("d4")
