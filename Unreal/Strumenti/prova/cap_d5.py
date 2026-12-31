def capitolo():
    g=G(); R=620; log("mappa",g.mappa,"parte da",g.pos().to_tuple())
    def P(a,r=R): a=math.radians(a+200); return (r*math.cos(a),r*math.sin(a))
    def zitti(t=16): return g.finche(lambda:not g.gm_parla(),t)
    def obiettivo(): return str(GS.get_game_mode(g.e).obiettivo_prova())
    def lungo(da,a):
        for k in range(1,1+max(1,round(abs(a-da)/14))):
            x,y=P(da+(a-da)*k/max(1,round(abs(a-da)/14))); yield from g.cammina(x,y,48,3)
    def lancio(sopra,t,nome):
        ok=yield from g.finche(lambda:g.piedi()>sopra,t); g.foto(nome+"_volo"); yield from g.aspetta(1.9); return esito(ok,f"{nome}: {g.pos().to_tuple()}")
    yield from g.aspetta(2); g.guarda(0,14); yield from g.scatto("01_arrivo"); g.guarda(-30,34); yield from g.scatto("02_alto"); yield from zitti()
    yield from g.cammina(-760,0,50,6)
    for a in (-20,-5): x,y=P(a,420); yield from g.cammina(x,y,45,5)
    x,y=P(30,400); yield from g.cammina(x,y,45,5); g.guarda(230,-20); x,y=P(30); yield from g.salta(x,y,True,2.2); yield from g.scatto("03_segno"); yield from lancio(500,34,"04_lancio")
    x,y=P(750,950); yield from g.cammina(x,y,30,5); g.guarda(230,0); yield from g.ripara(0,"05_biella"); yield from zitti(); g.guarda(20,-10); yield from g.scatto("06_ruota")
    x,y=P(750); yield from g.salta(x,y,False,1.6); yield from lungo(750,880); yield from g.scatto("07_molla"); yield from lungo(880,1030); yield from g.aspetta(4); yield from lungo(1030,990); yield from g.scatto("08_segno")
    ok=yield from g.finche(lambda:g.piedi()>1400,40); esito(ok,f"secondo lancio {g.pos().to_tuple()}"); yield from g.aspetta(1.9)
    x,y=P(1710,960); yield from g.cammina(x,y,30,5); g.guarda(110,0); yield from g.ripara(1,"10_gomma")
    x,y=P(1710); yield from g.salta(x,y,False,1.6); yield from lungo(1710,1854); g.guarda(74,8); yield from g.scatto("11_nascosto")
    for k in range(6): yield from g.aspetta(1.8); g.foto(f"12_torcia_{k}")
    ok=yield from g.finche(lambda:"ultimo segno" in obiettivo().lower(),24); esito(ok,"se ne va"); yield from zitti(); yield from lungo(1854,1760); yield from g.scatto("13_segno"); yield from lancio(1850,46,"14_lancio")
    a=math.radians(160); lx,ly=-math.sin(a),math.cos(a); yield from g.cammina(1000*math.cos(a)-30*lx,1000*math.sin(a)-30*ly,30,5); g.guarda(250,0); yield from g.ripara(2,"15_dado"); yield from g.aspetta(1); yield from zitti(20)
    x,y=1300*math.cos(a),1300*math.sin(a); yield from g.cammina(x,y,40,5); g.guarda(160,0); yield from g.scatto("16_varco"); x,y=1590*math.cos(a),1590*math.sin(a); yield from g.cammina(x,y,35,5); yield from g.esci("f2")
