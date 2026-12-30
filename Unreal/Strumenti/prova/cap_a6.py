def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.2); g.guarda(0,2); yield from g.scatto("01_citta")
    I=lambda i:1300*i
    def auto(x):
        return [a.get_actor_location() for a in pezzi("imp_faro") if abs(a.get_actor_location().x-x)<5 and not a.get_editor_property("hidden")]
    def libera(x,y): return all(abs(p.y-y)>330 for p in auto(x))
    def strada(x,y,verso,nome):
        for n in range(6):
            yield from g.cammina(x-verso*150,y,28,5); yield from g.finche(lambda:libera(x,y),5); t=g.ora()
            while (g.pos().x-x)*verso<130 and g.ora()<t+1.6: g.spingi(verso,(y-g.pos().y)/200); yield
            yield from g.finche(lambda:not g.cade(),3)
            if (g.pos().x-x)*verso>95: return esito(True,f"{nome} al tentativo {n+1}")
            yield from g.aspetta(.4)
        return esito(False,f"{nome}: {g.pos().to_tuple()}")
    def ponte(i,nome):
        """Aspetta che il braccio sia giu, poi passa. Se Bruno sfila il fusibile a meta, riprova."""
        nomi="imp_braccio_b" if i%2 else "imp_braccio_a"; b=min(pezzi(nomi),key=lambda a:abs(a.get_actor_location().x-I(i)-800))
        for n in range(6):
            yield from g.cammina(I(i)+735,0,30,6); giu=0; f=g.ora()+16
            while g.ora()<f:
                if abs(b.get_actor_rotation().pitch)<1: giu+=1
                else: giu=0
                if giu>12: break
                yield
            g.guarda(0,0); t=g.ora()
            while g.pos().x<I(i+1)+60 and g.ora()<t+3 and g.pos().z>-60: g.spingi(1,-g.pos().y/200); yield
            yield from g.finche(lambda:not g.cade(),4)
            if g.pos().x>I(i+1): return esito(True,f"{nome} al tentativo {n+1}")
            yield from g.aspetta(.5)
        return esito(False,f"{nome}: {g.pos().to_tuple()}")
    # Senza corrente il ponte e su: chi salta cade e torna.
    yield from g.cammina(700,0,40,6); yield from g.salta(1150,0,False,3); yield from g.finche(lambda:g.pos().z<-100,3); yield from g.finche(lambda:not g.cade() and g.pos().z>60,5); esito(g.pos().z>60 and g.pos().x<900,f"chi cade viene riportato: {g.pos().to_tuple()}")
    yield from g.cammina(480,-260,30,6); yield from g.aspetta(.8); g.guarda(35,-5); yield from g.scatto("02_ponte"); yield from g.cammina(700,-120,40,5); yield from ponte(0,"primo ponte"); g.guarda(10,-8); yield from g.scatto("03_strada")
    # Una scintilla addosso deve ributtarlo.
    yield from g.cammina(I(1)+200,0,25,4); ok=yield from g.finche(lambda:g.cade(),4); g.foto("04_scossa"); esito(ok,"la scintilla ributta"); yield from g.finche(lambda:not g.cade(),4)
    yield from strada(I(1)+200,0,1,"prima strada"); yield from g.cammina(I(1)+400,600,40,7); g.guarda(90,0); yield from g.scatto("05_morsetto"); yield from g.tieni(3.5,"06_stringe"); yield from g.aspetta(.5)
    yield from g.cammina(I(1)+410,-330,30,7); yield from g.aspetta(.6); yield from strada(I(1)+620,-100,1,"seconda strada"); yield from ponte(1,"secondo ponte"); g.guarda(40,30); yield from g.aspetta(2.5); g.foto("07_apre"); yield from g.aspetta(1.5); g.foto("08_bruno")
    yield from strada(I(2)+190,0,1,"terza strada"); yield from g.cammina(I(2)+400,-590,40,7); g.guarda(-90,0); yield from g.scatto("09_contatto"); yield from g.tieni(3.1,"10_spinge"); g.guarda(60,18)
    for n in "abcd": yield from g.aspetta(1.3); g.foto(f"11{n}_fusibili")
    # Fermo in vista: le dita devono venire a prenderlo.
    yield from g.cammina(I(2)+400,0,40,6); g.guarda(60,30); ok=yield from g.finche(lambda:g.cade(),22); g.foto("12_preso"); esito(ok,"chi sta fermo viene preso"); yield from g.finche(lambda:not g.cade(),5); yield from g.aspetta(.4)
    yield from strada(I(2)+190,0,1,"terza strada di nuovo"); yield from g.cammina(I(2)+410,330,30,7); yield from g.aspetta(.5); yield from strada(I(2)+620,60,1,"quarta strada"); yield from ponte(2,"terzo ponte")
    yield from strada(I(3)+180,0,1,"quinta strada"); yield from g.cammina(I(3)+380,570,40,7); g.guarda(90,-5); yield from g.scatto("13_guaina"); yield from g.tieni(3.3,"14_strappa"); yield from g.aspetta(.6)
    yield from g.cammina(I(3)+410,-330,30,7); yield from g.aspetta(.5); yield from strada(I(3)+620,-60,1,"sesta strada"); yield from ponte(3,"quarto ponte"); g.guarda(0,5); yield from g.scatto("15_radio")
    yield from g.cammina(5700,0,40,8); yield from g.aspetta(1.2); g.foto("16_spento"); yield from g.aspetta(5); g.foto("17_tratteggio"); yield from g.cammina(6260,0,30,7); yield from g.aspetta(1); yield from g.scatto("18_varco"); yield from g.esci("f1")
