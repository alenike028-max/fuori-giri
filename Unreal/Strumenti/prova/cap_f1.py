def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(0,2); yield from g.scatto("01_radio")
    barre=sorted(pezzi("rad_barra"),key=lambda a:(round(a.get_actor_location().x),round(a.get_actor_location().y)))
    alta=lambda i,j: barre[i*3+j].get_actor_location().z>-12
    def attraversa():
        """Una colonna alla volta: aspetta che quella davanti sia appena salita."""
        for i in range(4):
            f=g.ora()+14; visto=None
            while g.ora()<f:
                su=[j for j in range(3) if alta(i,j)]; basse=[j for j in range(3) if not alta(i,j)]
                if visto and basse and visto!=basse: break
                visto=basse or visto; g.spingi(0,0) if False else None; yield
            y=min((400*(j-1) for j in range(3) if alta(i,j)),key=lambda v:abs(v-g.pos().y),default=0)
            ok=yield from g.salta(1000+400*i,y,True,2.2)
            if not ok or g.pos().z<40: return False
        yield from g.cammina(2560,g.pos().y,50,3); return g.pos().x>2450
    ok=False
    for n in range(7):
        if g.pos().x<900: yield from g.cammina(720,0,50,6)
        g.guarda(0,-12); ok=yield from attraversa()
        if n==0: g.foto("02_colonne")
        yield from g.finche(lambda:not g.cade() and g.pos().z>60,5)
        if g.pos().x>2400: ok=True; break
    esito(ok,f"equalizzatore, prove {n+1}: {g.pos().to_tuple()}"); 
    if not ok: g.e.set_actor_location(V(2560,300,100),False,True)
    yield from g.cammina(2640,510,40,6); g.guarda(90,0); yield from g.scatto("03_cestello"); yield from g.tieni(3.5,"04_stringe"); yield from g.aspetta(.5)
    g.guarda(0,25); yield from g.scatto("05_manopola")
    su=False
    for n in range(5):
        yield from g.cammina(2800,0,60,6); g.guarda(0,10); yield from g.finche(lambda:g.pos().z>330,6); g.foto("06_lancio"); t=g.ora()
        while g.ora()<t+2.5 and (g.cade() or g.pos().x<3300): g.spingi(1,0); yield
        if g.piedi()>500: su=True; break
        yield from g.finche(lambda:not g.cade(),4)
    esito(su,f"il basso lo lancia di sopra, prove {n+1}: {g.pos().to_tuple()}")
    def vai(x,y,lim=16):
        t=g.ora()
        while math.hypot(x-g.pos().x,y-g.pos().y)>45 and g.ora()<t+lim:
            g.spingi(x-g.pos().x,y-g.pos().y)
            if not g.cade() and any(0<o.get_actor_location().x-g.pos().x<175 for o in pezzi("rad_onda") if not o.get_editor_property("hidden")): yield from g.tocca("SpaceBar")
            yield
        return esito(math.hypot(x-g.pos().x,y-g.pos().y)<60,f"tra le onde fino a {x},{y}")
    yield from vai(3850,-510); g.guarda(-90,0); yield from g.tieni(3.1,"07_spinge"); g.guarda(0,30); yield from g.finche(lambda:any(not b.get_editor_property("hidden") for b in unreal.GameplayStatics.get_all_actors_of_class(g.e.get_world(),unreal.Gigante)),14) if hasattr(unreal,"Gigante") else g.aspetta(8); yield from g.aspetta(2.6); g.foto("08_bruno"); g.guarda(0,0); g.foto("09_onde")
    yield from vai(4650,500); g.guarda(90,0); yield from g.scatto("10_nastro"); yield from g.tieni(3.5,"11_strappa"); g.guarda(180,-10); yield from g.aspetta(3); g.foto("12_canzone"); yield from g.aspetta(7); g.guarda(0,0); yield from g.cammina(5230,0,40,8); yield from g.aspetta(1); yield from g.scatto("13_varco"); yield from g.esci("a9")
