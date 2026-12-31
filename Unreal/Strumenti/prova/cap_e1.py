def capitolo():
    g=G(); log("mappa",g.mappa,"parte da",g.pos().to_tuple()); yield from g.aspetta(1.2); g.guarda(0,2); yield from g.scatto("01_collettore")
    ist=lambda i:(g.ora()-.22*i)%5
    def angolo(a): u=a.get_actor_up_vector(); return math.atan2(-u.y,u.z)
    def colpisce(A,dx,y,z):
        if abs(dx)>125: return False
        b=432-z; R=math.hypot(y,b); P=2*math.pi/7; d=(math.atan2(y,b)-A-.0006*dx)%P; d=min(d,P-d); return d*R<52
    def passa(nome,posto,verso,tentativi=8):
        w=pezzi(nome)[0]
        for n in range(tentativi):
            yield from g.cammina(posto-verso*300,0,30); g.guarda(0 if verso>0 else 180,3); yield from g.aspetta(.3); a0=angolo(w); t=g.ora(); f=t+25; via=False
            while g.ora()<f:
                a=angolo(w); dt=g.ora()-t
                if dt>.05:
                    om=((a-a0+math.pi)%(2*math.pi)-math.pi)/dt; a0=a; t=g.ora()
                    if om<.6 and not any(colpisce(a+om*(rit+.12+max(0,x-(g.pos().x-posto)*verso)/650),verso*x,0,z) for rit in (0,.12) for x in range(-130,140,20) for z in (30,95,165,225)): via=True; break
                yield
            if not via: log(nome,'nessun varco'); continue
            x0=g.pos().x; t=g.ora()
            while (g.pos().x-posto)*verso<230 and g.ora()<t+2 and (g.pos().x-x0)*verso>-60: g.spingi(verso,-g.pos().y/200); yield
            if (g.pos().x-posto)*verso>150: return esito(True,f"{nome} attraversata verso {verso} al tentativo {n+1}")
            log(nome,'preso a',g.pos().to_tuple()); yield from g.finche(lambda:not g.cade(),4); yield from g.aspetta(1.5)
        esito(False,f"{nome} non attraversata: {g.pos().to_tuple()}"); g.e.set_actor_location(V(posto+verso*300,0,100),False,True)
    # Prima si prova a restare a terra: deve scottare
    yield from g.cammina(760,0); ok=yield from g.finche(lambda:g.pos().x<560,9); g.foto("02_scotta"); esito(ok,"sul pavimento rovente si viene ributtati"); yield from g.finche(lambda:not g.cade(),4); yield from g.aspetta(.5)
    def scudo(da,x,i,nome):
        for n in range(5):
            yield from g.finche(lambda:.2<ist(i-1)<.9,7); yield from g.cammina(x-230,0,40,4); ok=yield from g.salta(x,0,False)
            if ok and g.piedi()>50: return esito(True,f"{nome} al tentativo {n+1}")
            yield from g.finche(lambda:not g.cade(),4)
        return esito(False,nome+f" {g.pos().to_tuple()}")
    yield from scudo(420,1050,3,"primo scudo"); g.guarda(10,35)
    for n in "abc": yield from g.aspetta(1.6); g.foto(f"03{n}_mano")
    g.guarda(0,0); yield from g.finche(lambda:ist(4)>4.3,6); g.foto("04_rovente"); yield from scudo(1050,1850,4,"secondo scudo"); g.guarda(180,25)
    for n in "abcd": yield from g.aspetta(1.7); g.foto(f"05{n}_mano")
    yield from scudo(1850,2650,6,"terzo scudo"); g.guarda(-90,0); yield from g.finche(lambda:.05<ist(6)<.5,7); yield from g.cammina(2600,-230,30,3); yield from g.tieni(2.3,"06_fascetta")
    # Finito di riparare si e a terra, di fianco allo scudo: per risalirci si salta. Lo sbarramento si apre quando smettono di parlare.
    log("riparati",1); yield from g.finche(lambda:not g.cade(),4); g.guarda(0,5); yield from g.salta(2650,0,False); yield from g.zitti(); yield from g.aspetta(1); g.foto("07_girante")
    yield from passa("turbina_girante",2950,1); g.guarda(5,8); yield from g.cammina(3250,-60); yield from g.scatto("08_albero"); yield from g.cammina(3700,0); g.guarda(90,0); yield from g.scatto("09_scarico"); g.guarda(0,5); yield from g.scatto("10_fredda")
    yield from passa("turbina_compressore",4450,1); g.guarda(0,8); yield from g.scatto("11_gelo"); t=g.ora()
    while math.hypot(6340-g.pos().x,300-g.pos().y)>45 and g.ora()<t+45:
        g.spingi(6340-g.pos().x,300-g.pos().y)
        if int((g.ora()-t)*2)==4 and "gh" not in st: st["gh"]=1; g.guarda(5,25); g.foto("12_ghiaccioli")
        yield
    esito(g.pos().x>6250,f"arrivato al dado in {g.ora()-t:.0f} s"); g.guarda(90,0); yield from g.aspetta(.8); yield from g.tieni(3.2,"13_dado"); yield from g.aspetta(.5); g.guarda(180,5); yield from g.scatto("14_ritorno")
    yield from g.cammina(4800,0,50,12); yield from g.finche(lambda:False,3); g.foto("15_gas"); yield from passa("turbina_compressore",4450,-1)
    yield from g.cammina(3700,290,30); g.guarda(90,0); yield from g.aspetta(.5); g.foto("16_morchia"); yield from g.tieni(2.8,"17_strappa"); yield from g.aspetta(5); g.guarda(120,10); g.foto("18_ricordo"); yield from g.aspetta(9); g.guarda(90,0); yield from g.cammina(3700,310,30); yield from g.aspetta(1); g.foto("19_varco"); yield from g.esci("a4")
