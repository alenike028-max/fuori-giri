def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.2); g.guarda(-90,25); yield from g.scatto("01_pozzo")
    M=[(200,480),(262,1000),(325,1560),(20,2120),(270,2800)]
    d=lambda a,r:(r*math.cos(math.radians(a)),r*math.sin(math.radians(a)))
    col=lambda i:(0,-230) if i==4 else d(M[i][0],385)
    giri={"a":None,"t":0,"v":0}
    def velo():
        p=pezzi("vent_pale")[0].get_actor_rotation().yaw; t=g.ora()
        if giri["a"] is not None and t>giri["t"]: giri["v"]=abs((p-giri["a"]+180)%360-180)/(t-giri["t"])
        giri["a"]=p; giri["t"]=t; return giri["v"]
    def parte():
        """Aspetta che la ventola si spenga e riparta: cosi c'e tutto il tempo."""
        yield from g.finche(lambda:velo()<120,20); yield from g.finche(lambda:velo()>380,9)
    def sali(i,foto=None):
        a,z=M[i]; cx,cy=col(i); mx,my=d(a,680)
        for n in range(4):
            yield from parte(); q=g.pos()
            if g.piedi()<130: yield from g.cammina(cx,cy,60,6)
            else: yield from g.salta(cx,cy,True,2.2)
            f=g.ora()+8
            while g.pos().z<z+190 and g.ora()<f:
                if math.hypot(cx-g.pos().x,cy-g.pos().y)>40: g.spingi(cx-g.pos().x,cy-g.pos().y)
                if foto and g.pos().z>z-150 and foto not in st: st[foto]=1; g.foto(foto)
                yield
            f=g.ora()+4
            while g.ora()<f and not (g.pos().z<z+110 and not g.cade()):
                if math.hypot(mx-g.pos().x,my-g.pos().y)>30: g.spingi(mx-g.pos().x,my-g.pos().y)
                yield
            if abs(g.piedi()-z)<40 and not g.cade(): return esito(True,f"mensola {i+1} al tentativo {n+1}")
            log("riprovo mensola",i+1,g.pos().to_tuple()); yield from g.finche(lambda:not g.cade(),5); yield from g.aspetta(1)
        esito(False,f"mensola {i+1}: {g.pos().to_tuple()}"); g.e.set_actor_location(V(mx,my,z+100),False,True); yield from g.aspetta(.5)
    x,y=d(195,560); yield from g.cammina(x,y,35,8); g.guarda(195,0); yield from g.scatto("02_spinotto"); yield from g.tieni(2.3,"03_preme"); yield from g.aspetta(3); g.guarda(200,45); g.foto("04_gira")
    yield from sali(0,"05_corrente"); g.guarda(262,20); yield from g.scatto("06_mensola"); yield from sali(1); g.guarda(262,10); x,y=d(262,700); yield from g.cammina(x,y,30,4); yield from g.scatto("07_foglia"); yield from g.tieni(3.1); yield from g.aspetta(.8); g.guarda(60,30); g.foto("08_vola")
    yield from sali(2); x,y=d(325,700); yield from g.cammina(x,y,30,4); g.guarda(325,5); yield from g.scatto("09_staffa"); yield from g.tieni(3.5); yield from g.aspetta(3); g.guarda(100,55)
    for n in "abcd": g.foto(f"10{n}_sara"); yield from g.aspetta(2.2)
    yield from sali(3); g.guarda(180,-60); yield from g.scatto("11_giu"); g.guarda(120,60); yield from g.aspetta(2); g.foto("12_sara"); yield from sali(4); g.guarda(-90,0); yield from g.scatto("13_varco"); yield from g.aspetta(10); g.guarda(90,-50); yield from g.scatto("14_pozzo"); g.guarda(-90,0); yield from g.cammina(0,-770,30,4); yield from g.esci("c2")
