def capitolo():
    g=G(); Su=V(math.cos(math.radians(24)),0,math.sin(math.radians(24)))
    def vetro(s,y,h=0): return (600+Su.x*s-math.sin(math.radians(24))*h,y,Su.z*s+math.cos(math.radians(24))*h)
    def angolo(w):
        L=sorted(pezzi("vetro_tergi"),key=lambda a:-a.get_actor_location().y); f=L[w].get_actor_forward_vector(); return math.degrees(math.atan2(f.x*Su.x+f.z*Su.z,-f.y))
    yield from g.aspetta(2); yield from g.scatto("01_inizio"); yield from g.cammina(360,2500,40,6); yield from g.cammina(400,2370,30,5); g.guarda(0,0); yield from g.finche(lambda:not g.gm_parla(),20); yield from g.aspetta(.6); yield from g.tieni(3.4,"02_dado"); yield from g.finche(lambda:not g.gm_parla(),12); yield from g.aspetta(1)
    def sali(w,y,nome):
        yield from g.cammina(560,y,60,14); g.guarda(0,12)
        ok=yield from g.finche(lambda: angolo(w)<7,16); esito(ok,f"spazzola {w} giu"); yield from g.scatto(nome+"_a_attesa")
        g.cmd("Input.+key E 1"); yield from g.aspetta(1.2); log("appeso",g.e.get_actor_location().to_tuple(),"angolo",angolo(w))
        for k in range(4):
            yield from g.finche(lambda: angolo(w)>20+22*k,8); g.foto(f"{nome}_b_su{k}"); yield from g.aspetta(.2)
        yield from g.finche(lambda: angolo(w)>95,8); yield from g.aspetta(.6); g.foto(nome+"_c_alto"); g.cmd("Input.-key E"); yield from g.aspetta(1.0); log("lasciato a",g.pos().to_tuple())
    yield from sali(0,620,"03"); x,y,z=vetro(1610,1990); yield from g.cammina(x,y,60,6); g.guarda(0,0); yield from g.finche(lambda:not g.gm_parla(),12); yield from g.tieni(3.4,"04_rametto"); yield from g.aspetta(2); yield from g.finche(lambda:not g.gm_parla(),14)
    yield from g.cammina(420,1000,80,12); yield from sali(1,-1780,"05"); x,y,z=vetro(1880,-130); yield from g.cammina(x,y,60,6); g.guarda(0,8); yield from g.aspetta(1.5); yield from g.scatto("06_sara"); yield from g.finche(lambda:not g.gm_parla(),12); yield from g.tieni(3.6,"07_bussa")
    for k in range(6): yield from g.aspetta(2.2); g.foto(f"08_galleria_{k}")
    yield from g.aspetta(9); g.foto("09_colpi"); yield from g.cammina(230,-620,60,14); g.guarda(180,-5); yield from g.scatto("10_uscita"); yield from g.finche(lambda: not g.gm_parla(),20); yield from g.esci("a1")
