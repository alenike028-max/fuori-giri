def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(0,3); yield from g.scatto("01_cruscotto"); g.guarda(60,22); yield from g.aspetta(.5); yield from g.scatto("02_loro")
    prove={"n":0}
    def vai(x,y,nome,lim=45):
        """Riprova finche arriva: se la mano lo scaccia, riparte dall'ultimo riparo."""
        t=g.ora()
        while math.hypot(x-g.pos().x,y-g.pos().y)>50 and g.ora()<t+lim:
            if g.cade(): yield; continue
            g.spingi(x-g.pos().x,y-g.pos().y); yield
        return esito(math.hypot(x-g.pos().x,y-g.pos().y)<70,f"{nome} in {g.ora()-t:.0f} s: {g.pos().to_tuple()}")
    yield from vai(1400,60,"dietro gli strumenti"); g.guarda(90,20); yield from g.aspetta(1.5); g.foto("03_riparo"); yield from vai(2560,60,"dietro la bocchetta"); yield from vai(2990,130,"alla manopola"); g.guarda(-90,0)
    for n in range(4):
        yield from g.tieni(2.9,f"04_manopola_{n}"); yield from g.aspetta(.3)
        if g.pos().x<2900 or g.cade(): yield from g.finche(lambda:not g.cade(),4); yield from vai(2990,130,"di nuovo alla manopola"); g.guarda(-90,0)
        else: break
    yield from vai(2760,-420,"dietro la radio",20); yield from vai(3300,-480,"al riparo",12); g.guarda(60,25); yield from g.aspetta(4); g.foto("05_cercano"); yield from g.aspetta(5); yield from vai(4050,-300,"alle frecce")
    g.guarda(0,0); yield from g.tieni(2.1,"06_frecce"); yield from g.aspetta(.4); yield from g.cammina(4080,-480,40,4); yield from g.cammina(4360,-480,40,4); yield from vai(4760,-420,"dietro i fazzoletti",25); yield from g.aspetta(5)
    yield from vai(5450,-600,"al vetro"); g.guarda(-90,6)
    for n in range(9):
        yield from g.tieni(2.2,f"07_scrive_{n}" if n<4 else None); yield from g.aspetta(.2); yield from g.finche(lambda:not g.cade(),4)
        if math.hypot(5450-g.pos().x,-600-g.pos().y)>90: yield from vai(5450,-600,"di nuovo al vetro",20); g.guarda(-90,6)
    yield from g.cammina(5450,-250,40,5); g.guarda(-90,14); yield from g.scatto("08_bullone"); g.guarda(100,22); yield from g.aspetta(1.5); g.foto("09_leggono"); yield from g.aspetta(9)
    yield from vai(3300,200,"davanti alla radio",25); g.guarda(90,-25); yield from g.scatto("10_giu"); yield from g.cammina(3300,980,40,8); yield from g.finche(lambda:not g.cade(),4); g.guarda(90,0); yield from g.scatto("11_cuffia"); yield from g.esci("d1")
