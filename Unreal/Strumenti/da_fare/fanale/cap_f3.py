# Copione del fanale: la ghiera, la ragnatela, il registro, poi davanti alla lampada finche Sara lo vede. BOZZA: giocato solo nel simulatore (test/prova_copioni.py f3).
def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.5); g.guarda(60,5); yield from g.scatto("01_dietro")
    def salto(x,y,z,nome):
        """Un salto solo da un piano all'altro; se cade ci riporta il gioco, e riprova."""
        for n in range(4):
            yield from g.salta(x,y,False,2.5); yield from g.finche(lambda:not g.cade() and g.piedi()>z-40,4)
            if math.hypot(x-g.pos().x,y-g.pos().y)<190 and abs(g.piedi()-z)<40: return esito(True,f"{nome}, prove {n+1}")
            yield from g.aspetta(1)
        esito(False,f"{nome}: fermo a {g.pos().to_tuple()}"); g.e.set_actor_location(V(x,y,z+100),False,True); yield from g.aspetta(.4)
    def obiettivo(parola,t): ok=yield from g.finche(lambda: parola in g.obiettivo(),t); return esito(ok,f"obiettivo: {g.obiettivo()[:60]}")
    yield from g.cammina(180,-640); yield from salto(200,-360,280,"connettore"); yield from g.cammina(200,-300,25); yield from salto(200,40,360,"centralina"); yield from g.cammina(200,100,25); yield from salto(200,480,440,"staffa")
    yield from salto(520,420,520,"portalampada"); yield from g.cammina(500,212,25); g.guarda(-90,0); yield from g.ripara(0,"02_ghiera"); g.guarda(0,5); yield from g.scatto("03_luce_ferma"); yield from g.zitti()
    yield from g.cammina(1080,300); yield from g.cammina(1200,60); yield from g.cammina(1480,0,25); g.guarda(0,5); yield from g.scatto("04_falena"); yield from g.ripara(1,"05_ragnatela"); yield from g.aspetta(2.5); g.guarda(0,-12); yield from g.scatto("06_ombra_a_terra"); yield from g.zitti()
    yield from g.cammina(1900,205,25); yield from salto(1900,560,560,"mensola"); yield from g.cammina(1900,650,25); yield from salto(1900,980,600,"registro"); yield from g.cammina(1900,1055,20); g.guarda(90,0); yield from g.ripara(2,"07_registro"); yield from g.zitti()
    yield from g.cammina(1900,930,25); yield from salto(1900,600,560,"ritorno alla mensola"); yield from g.cammina(1900,460,25); yield from salto(1900,150,520,"ritorno alla lamina"); yield from obiettivo("davanti alla lampada",12)
    yield from g.cammina(1300,0,30); g.guarda(0,8); yield from g.scatto("08_ombra_grande"); yield from obiettivo("Tieniti",8); yield from g.scatto("09_frenata"); yield from obiettivo("Guarda fuori",12); g.guarda(24,8); yield from g.aspetta(2); yield from g.scatto("10_fiori")
    yield from obiettivo("Bruno",70); g.guarda(-10,3); yield from g.aspetta(4); yield from g.scatto("11_viso"); yield from g.aspetta(4); yield from g.scatto("12_nocche"); yield from obiettivo("tubo",40)
    yield from g.cammina(2250,-200,25); yield from salto(2250,-600,560,"verso il tubo"); yield from g.cammina(2250,-740,25); yield from salto(2250,-1060,600,"davanti al tubo"); yield from g.zitti(30); yield from g.cammina(2250,-1150,25); g.guarda(-90,0); yield from g.scatto("13_uscita"); yield from g.esci("f2_parabrezza")
