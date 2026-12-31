def capitolo():
    g=G(); R=620; log("mappa",g.mappa,"parte da",g.pos().to_tuple())
    def P(a,r=R): a=math.radians(a); return (r*math.cos(a),r*math.sin(a))
    def zitti(t=16): return g.finche(lambda:not g.gm_parla(),t)
    def obiettivo(): return str(GS.get_game_mode(g.e).obiettivo_prova())
    def lungo(da,a):
        for k in range(1,1+max(1,round(abs(a-da)/14))):
            x,y=P(da+(a-da)*k/max(1,round(abs(a-da)/14))); yield from g.cammina(x,y,48,3)
    def lancio(sopra,t,nome):
        ok=yield from g.finche(lambda:g.piedi()>sopra,t); g.foto(nome+"_volo"); yield from g.aspetta(1.9); return esito(ok,f"{nome}: {g.pos().to_tuple()}")
    yield from g.aspetta(2); g.guarda(0,14); yield from g.scatto("01_arrivo"); g.guarda(-30,34); yield from g.scatto("02_alto"); yield from zitti()
    yield from g.cammina(-560,0,50,6)
    for a in (180,150,122,100): x,y=P(a,400); yield from g.cammina(x,y,45,5)
    g.guarda(100,-20); x,y=P(100); yield from g.salta(x,y,True,2.2); yield from g.scatto("03_segno"); yield from lancio(500,34,"04_lancio")
    x,y=P(100,950); yield from g.cammina(x,y,30,5); g.guarda(100,0); yield from zitti(); yield from g.aspetta(.6); yield from g.tieni(3.3,"05_biella"); yield from zitti(); g.guarda(-60,-10); yield from g.scatto("06_ruota")
    x,y=P(100); yield from g.salta(x,y,False,1.6); yield from lungo(820,900); yield from g.scatto("07_molla"); yield from g.finche(lambda:"" if g.gm_parla() else True,3); yield from lungo(900,970); yield from g.scatto("08_segno"); yield from lancio(1400,40,"09_lancio")
    x,y=P(250,960); yield from g.cammina(x,y,30,5); g.guarda(250,0); yield from zitti(); yield from g.aspetta(.6); yield from g.tieni(3.5,"10_gomma")
    x,y=P(250); yield from g.salta(x,y,False,1.6); yield from lungo(1690,1545); g.guarda(-75,8); yield from g.scatto("11_nascosto")
    for k in range(6): yield from g.aspetta(1.8); g.foto(f"12_torcia_{k}")
    ok=yield from g.finche(lambda:"ultimo segno" in obiettivo().lower(),24); esito(ok,"se ne va"); yield from zitti(); yield from lungo(1545,1600); yield from g.scatto("13_segno"); yield from lancio(2000,46,"14_lancio")
    a=math.radians(160); lx,ly=-math.sin(a),math.cos(a); yield from g.cammina(1000*math.cos(a)-30*lx,1000*math.sin(a)-30*ly,30,5); g.guarda(250,0); yield from zitti(); yield from g.aspetta(.6); yield from g.tieni(4.0,"15_dado"); yield from g.aspetta(1); yield from zitti(20)
    x,y=P(160,1300); yield from g.cammina(x,y,40,5); g.guarda(160,0); yield from g.scatto("16_varco"); x,y=P(160,1590); yield from g.cammina(x,y,35,5); yield from g.esci("f2")
