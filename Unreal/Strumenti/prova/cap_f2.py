def capitolo():
    import math as m
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(35,4); yield from g.scatto("01_vetro"); g.guarda(10,10); yield from g.scatto("02_loro")
    P=m.radians(24)
    def vetro(s,y): return 600+s*m.cos(P),y
    def ang():
        r=pezzi("vetro_tergi")[1].get_actor_rotation(); f=unreal.MathLibrary.get_forward_vector(r); return m.degrees(m.atan2(m.hypot(f.x,f.z),f.y))
    def passata():
        """Aspetta che la spazzola sia passata tutta e si sia fermata: il vetro e asciutto adesso."""
        f=g.ora()+12
        while g.ora()<f:
            a=ang(); yield from g.aspetta(.1)
            if abs(ang()-a)>.5: break
        while g.ora()<f:
            a=ang(); yield from g.aspetta(.1)
            if abs(ang()-a)<.05: return
    def tappa(s,y,nome):
        x,_=vetro(s,y)
        for n in range(6):
            yield from passata(); yield from g.cammina(x,y,60,4.2); yield from g.aspetta(.3)
            if m.hypot(x-g.pos().x,y-g.pos().y)<200: return esito(True,f"{nome}, prove {n+1}")
            yield from g.finche(lambda:not g.cade(),3)
        esito(False,f"{nome}: {g.pos().to_tuple()}"); g.e.set_actor_location(V(x,y,s*m.sin(P)+120),False,True); yield from g.aspetta(.4)
    yield from g.cammina(300,-2360,30,5); yield from g.cammina(460,-2360,25,5); g.guarda(0,0); yield from g.tieni(3.2,"03_dado"); g.guarda(20,12); yield from g.scatto("04_sara")
    yield from g.cammina(420,-1600,60,5); yield from tappa(760,-1500,"al bollo"); g.guarda(30,8); yield from g.scatto("05_bollo")
    yield from tappa(1380,-620,"all'adesivo"); yield from g.cammina(vetro(1395,0)[0],-620,20,3); g.guarda(0,0); yield from g.tieni(3.4,"06_rametto"); g.guarda(-160,10); yield from g.aspetta(1.2); yield from g.scatto("07_getto")
    t=g.ora()
    while g.ora()<t+10.5: yield from g.cammina(vetro(1380,0)[0]-110,-720,30,1.2); yield from g.aspetta(1.0); yield from g.cammina(vetro(1380,0)[0]+100,-520,30,1.2); yield from g.aspetta(.9)
    yield from tappa(1700,420,"al secondo bollo"); g.guarda(10,-10); yield from g.scatto("08_sotto")
    yield from tappa(2300,1080,"allo specchietto"); yield from g.cammina(vetro(2335,0)[0],1080,20,3); g.guarda(0,0); yield from g.tieni(3.6,"09_specchietto"); g.guarda(10,-14); yield from g.aspetta(3); yield from g.scatto("10_galleria"); g.guarda(180,8); yield from g.scatto("11_volta")
    yield from g.aspetta(6.5); yield from g.cammina(330,1500,60,8); yield from g.cammina(300,2560,40,6); g.guarda(90,0); yield from g.scatto("12_varco"); yield from g.esci("a7")
