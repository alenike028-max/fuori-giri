def capitolo():
    g=G(); yield from g.aspetta(2.5); yield from g.scatto("01_inizio"); g.guarda(60,18); yield from g.aspetta(.4); yield from g.scatto("02_lui")
    def vai(P,nome,lim=26):
        n=0
        for x,y in P:
            t=g.ora(); u=g.ora()
            while math.hypot(x-g.pos().x,y-g.pos().y)>70 and g.ora()<t+lim:
                if not g.cade(): g.spingi(x-g.pos().x,y-g.pos().y)
                if g.ora()>u+2.6 and n<7: u=g.ora(); g.foto(f"{nome}_{n}"); n+=1
                yield
            esito(math.hypot(x-g.pos().x,y-g.pos().y)<110,f"{nome} {x},{y}: fermo a {g.pos().to_tuple()}")
    g.guarda(-20,6); yield from vai(((900,-900),(1300,-1500),(2400,-1500),(3140,-1270)),"03_strada"); g.guarda(-90,0); yield from g.tieni(2.8,"04_chiave"); g.guarda(70,24)
    for k in range(9): yield from g.aspetta(1.5); g.foto(f"05_scena_{k}")
    yield from g.aspetta(5); g.guarda(0,5); yield from vai(((4500,-1180),(5000,-1330),(6500,-1500),(7260,-1450)),"06_dietro"); g.guarda(-90,0); yield from g.tieni(3.2,"07_filo"); yield from g.aspetta(2)
    g.guarda(60,20); yield from g.aspetta(3); g.foto("08_buio"); yield from vai(((7700,-700),(8180,-300)),"09_telefono"); g.guarda(0,8)
    for x in (8310,8450,8590,8730): yield from g.salta(x,-300)
    yield from g.cammina(8760,-300,40,4); g.guarda(0,0); yield from g.tieni(2.6,"10_cornetta")
    for k in range(4): yield from g.aspetta(2.4); g.foto(f"11_fine_{k}")
    yield from g.cammina(8950,430,60,8); g.guarda(0,0); yield from g.aspetta(4); yield from g.scatto("12_uscita"); yield from g.esci("c4")
