# Gioca i copioni di Unreal/Strumenti/prova senza Unreal, in un mondo semplificato: scatole, gravita, vento, sbarramenti, battute.
# Serve a trovare gli errori dei copioni prima di occupare il PC per un'ora. Non prova il gioco: le misure qui sotto sono copiate a mano dal C++.
#   python test/prova_copioni.py e1 a5 c1 f3        (altro giocatore: GIOCATORE=percorso; copioni altrove: COPIONI=cartella)
import sys, os, re, math, types, wave, random
QUI=os.path.dirname(os.path.abspath(__file__)); RADICE=os.path.dirname(QUI)
PROVA=os.environ.get("COPIONI") or os.path.join(RADICE,"Unreal","Strumenti","prova"); GIOCATORE=os.environ.get("GIOCATORE") or os.path.join(RADICE,"Unreal","Strumenti","prova","giocatore.py")
CODICE=os.path.join(RADICE,"Unreal","Source","FuoriGiri"); DT=1/60; RAGGIO=35; MEZZO=90; GRADINO=45
def morbido(a,b,t): k=max(0,min(1,(t-a)/(b-a))); return k*k*(3-2*k)
def durata(testo):
    """Quanto dura davvero la battuta, dal file della voce."""
    n="".join(c for c in testo.replace(" (davanti):",":").lower() if "a"<=c<="z")[:40]
    try:
        w=wave.open(os.path.join(RADICE,"modelli","suoni",f"voce_{n}.wav")); return w.getnframes()/w.getframerate()+.25
    except Exception: return 2.5
class V:
    def __init__(s,x=0,y=0,z=0): s.x,s.y,s.z=float(x),float(y),float(z)
    def to_tuple(s): return (round(s.x),round(s.y),round(s.z))
class Scatola:
    def __init__(s,c,m,tondo=False): s.c=list(c); s.m=m; s.tondo=tondo; s.vivo=True
    def alto(s): return s.c[2]+s.m[2]/2
    def basso(s): return s.c[2]-s.m[2]/2
    def tocca(s,x,y,r):
        if s.tondo: return math.hypot(x-s.c[0],y-s.c[1])<s.m[0]/2+r
        dx=max(0,abs(x-s.c[0])-s.m[0]/2); dy=max(0,abs(y-s.c[1])-s.m[1]/2); return math.hypot(dx,dy)<r
class Pezzo:
    def __init__(s,nome,c): s.nome=nome; s.c=V(*c); s.su=(0,0,1); s.nascosto=False; s.static_mesh_component=s; s.static_mesh=s
    def get_name(s): return s.nome
    def get_world(s): return True
    def get_actor_location(s): return s.c
    def get_actor_up_vector(s): return V(*s.su)
    def get_editor_property(s,n): return s.nascosto
class Elia:
    def __init__(s,m,p): s.m=m; s.p=list(p); s.v=[0,0,0]; s.cade_=True; s.salti=0; s.spinta=[0,0]; s.aria=(0,0); s.terra=(0,0); s.peso=1.; s.salto=630.; s.passo=650.; s.volo=None; s.lavora=None; s.character_movement=s; s.base=None; s.inaria=0
    get_name=lambda s:"EliaCharacter_0"
    get_world=get_controller=lambda s:True
    is_falling=lambda s:s.cade_
    get_actor_location=lambda s:V(*s.p)
    get_velocity=lambda s:V(*s.v)
    def add_movement_input(s,v,q=1,f=False): s.spinta[0]+=v.x; s.spinta[1]+=v.y
    def set_actor_location(s,p,a=False,b=True): s.p=[p.x,p.y,p.z]; s.v=[0,0,0]; s.cade_=True
    def libero(s,x,y,z):
        return not any(b.vivo and b.tocca(x,y,RAGGIO-1) and b.basso()<z+MEZZO-1 and b.alto()>z-MEZZO+1 for b in s.m.solidi)
    def sposta(s,dx,dy):
        """Come la capsula di Unreal: contro uno spigolo scivola, su un gradino basso sale."""
        x,y,z=s.p[0]+dx,s.p[1]+dy,s.p[2]; piedi=z-MEZZO; sale=0
        for _ in range(3):
            for b in s.m.solidi:
                if not b.vivo or not b.tocca(x,y,RAGGIO) or b.basso()>=z+MEZZO-1 or b.alto()<=piedi+1: continue
                if not s.cade_ and b.alto()-piedi<=GRADINO: sale=max(sale,b.alto()-piedi); continue
                if s.cade_ and b.alto()-piedi<=25: continue # un piano che gli sale sotto i piedi non lo butta di lato
                if b.tondo: px,py=x-b.c[0],y-b.c[1]; d=math.hypot(px,py) or 1; nx,ny=px/d,py/d; fuori=b.m[0]/2+RAGGIO-d
                else:
                    cx=max(b.c[0]-b.m[0]/2,min(b.c[0]+b.m[0]/2,x)); cy=max(b.c[1]-b.m[1]/2,min(b.c[1]+b.m[1]/2,y)); d=math.hypot(x-cx,y-cy)
                    if d>.001: nx,ny,fuori=(x-cx)/d,(y-cy)/d,RAGGIO-d
                    else: fuori,nx,ny=min((x-(b.c[0]-b.m[0]/2)+RAGGIO,-1,0),(b.c[0]+b.m[0]/2-x+RAGGIO,1,0),(y-(b.c[1]-b.m[1]/2)+RAGGIO,0,-1),(b.c[1]+b.m[1]/2-y+RAGGIO,0,1))
                x+=nx*fuori; y+=ny*fuori; q=s.v[0]*nx+s.v[1]*ny
                if q<0: s.v[0]-=q*nx; s.v[1]-=q*ny
        s.p=[x,y,z+sale]
    def suolo(s):
        """Il piano sotto i piedi: il bordo tiene finche il corpo non sporge di 25 cm."""
        piedi=s.p[2]-MEZZO; b=[b for b in s.m.solidi if b.vivo and b.tocca(s.p[0],s.p[1],25) and b.alto()<=piedi+3]
        return max(b,key=lambda q:q.alto()) if b else None
    def salta(s):
        if s.lavora or s.volo: return
        if not s.cade_ or s.inaria<.15 or s.salti<2:
            s.salti=1 if not s.cade_ else max(2,s.salti+1); s.v[2]=s.salto; s.cade_=True; s.base=None; s.inaria=1
    def trasporta(s,a,via,t): s.volo=[0,t,list(s.p),via,a]; s.lavora=None; s.m.tasto_e=False; s.base=None
    def passo_(s):
        m=s.m
        if s.volo:
            w=s.volo; w[0]+=DT; k=morbido(0,1,min(1,w[0]/w[1])); s.p=[(1-k)**2*w[2][i]+2*k*(1-k)*w[3][i]+k*k*w[4][i] for i in range(3)]; s.cade_=True; s.spinta=[0,0]
            if w[0]>=w[1]: s.volo=None; s.v=[120,0,-150]; s.salti=2; s.inaria=.4
            return
        if s.lavora:
            pt,us=s.lavora; q=(pt[0]+us[0]*47,pt[1]+us[1]*47,s.zl+max(-56,min(30,pt[2]-(s.zl-MEZZO)-120)))
            for i in range(3): s.p[i]+=(q[i]-s.p[i])*min(1,7*DT)
            s.v=[0,0,0]; s.spinta=[0,0]; return
        if s.base and not s.cade_: dz=s.base.alto()-s.piano; s.p[2]+=dz; s.vb=dz/DT # il piattello lo porta con se
        l=math.hypot(*s.spinta); vx,vy=(s.spinta[0]/l*s.passo,s.spinta[1]/l*s.passo) if l>.01 else (0,0); q=(3500*.7 if s.cade_ else 3500 if l>.01 else 3000+16*math.hypot(s.v[0],s.v[1]))*DT
        if not s.cade_ or l>.01:
            dx,dy=vx-s.v[0],vy-s.v[1]; d=math.hypot(dx,dy); k=min(1,q/d) if d else 0; s.v[0]+=dx*k; s.v[1]+=dy*k
        s.spinta=[0,0]; w=s.aria if s.cade_ else s.terra; f=math.hypot(*w)
        if s.cade_ and f>1:
            ux,uy=w[0]/f,w[1]/f; manca=f-(s.v[0]*ux+s.v[1]*uy)
            if manca>0: a=min(manca,4000*DT); s.v[0]+=ux*a; s.v[1]+=uy*a
        s.sposta(s.v[0]*DT,s.v[1]*DT)
        if not s.cade_ and f>1: s.sposta(w[0]*DT,w[1]*DT)
        if s.cade_:
            s.inaria+=DT; s.v[2]-=1568*s.peso*DT; z=s.p[2]+s.v[2]*DT
            if s.v[2]>0 and not s.libero(s.p[0],s.p[1],z): s.v[2]=0
            else: s.p[2]=z
        g=s.suolo() if s.v[2]<=0 or not s.cade_ else None
        sotto=[b for b in m.solidi if b.vivo and b.tocca(s.p[0],s.p[1],25) and b.basso()<s.p[2]-MEZZO<b.alto()+3 and b.alto()-(s.p[2]-MEZZO)<GRADINO] if s.v[2]<=0 or not s.cade_ else []
        if sotto: g=max(sotto,key=lambda q:q.alto())
        if g and s.p[2]-MEZZO<=g.alto()+(GRADINO if not s.cade_ else 0): s.p[2]=g.alto()+MEZZO; s.cade_=False; s.v[2]=0; s.salti=0; s.inaria=0; s.base=g; s.piano=g.alto()
        elif not s.cade_: s.cade_=True; s.inaria=0; s.salti=1; s.base=None
class Capitolo:
    """Quello che fanno CapitoloGameMode e ogni capitolo: battute in fila, un guasto per volta, sbarramenti."""
    inizio=(0,0,100)
    def __init__(s): s.t=0; s.solidi=[]; s.pezzi=[]; s.punti=[]; s.fatti=0; s.acceso=-1; s.attesa=0; s.copione=[]; s.testo=0; s.pausa=0; s.sbarre=[]; s.ob=""; s.tasto_e=False; s.uscita=None; s.finito=False; s.costruisci(); s.e=Elia(s,s.inizio)
    def solido(s,c,m,tondo=False): b=Scatola(c,m,tondo); s.solidi.append(b); return b
    def punto(s,p,verso,durata_,compito): s.punti.append([p,verso,durata_,0.,compito])
    def sbarra(s,k,c,m): s.sbarre.append([k,s.solido(c,m),0.])
    def recita(s,*b): s.copione+=[list(q) for q in b]
    def di(s,b): s.copione.insert(0,[.12,b])
    def recitando(s): return bool(s.copione) or s.testo>0
    def attivo(s,k): return True
    def riparato(s,k): pass
    def regole(s): pass
    def riporta(s,a,via,t):
        if not s.e.volo: print(f"      [{s.t:5.1f}s] riportato da {s.e.get_actor_location().to_tuple()} a {tuple(round(q) for q in a)}"); s.e.trasporta(a,via,t)
    def passo(s):
        s.t+=DT; s.testo-=DT
        if s.copione and s.testo<=0:
            s.pausa+=DT
            if s.pausa>=s.copione[0][0]: s.testo=durata(s.copione.pop(0)[1]); s.pausa=0
        s.e.passo_(); e=s.e
        k=next((i for i,p in enumerate(s.punti) if p[3]<1),-1)
        if k!=s.acceso:
            s.attesa+=DT
            if k<0 or (s.attivo(k) and (not s.recitando() or s.attesa>=16)): s.acceso=k; s.attesa=0; s.ob=s.punti[k][4] if k>=0 else s.ob
        else: s.attesa=0
        e_lavora=False
        if s.acceso>=0 and s.punti[s.acceso][3]<1 and s.attivo(s.acceso) and s.tasto_e and not e.volo:
            p=s.punti[s.acceso]
            if math.dist(e.p,p[0])<230:
                p[3]+=DT/p[2]
                if e.lavora or not e.cade_:
                    if not e.lavora: e.zl=e.p[2]
                    e.lavora=(p[0],p[1]); e_lavora=True
                if p[3]>=1: print(f"      [{s.t:5.1f}s] riparato {s.acceso}: {p[4]}"); s.fatti+=1; e_lavora=False; s.riparato(s.acceso)
        if e.lavora and not e_lavora: e.p[2]=e.zl; e.lavora=None; e.cade_=True; e.v=[0,0,0]
        for q in s.sbarre:
            if q[1].vivo and s.punti[q[0]][3]>=1:
                q[2]+=DT
                if not s.recitando() or q[2]>14: q[1].vivo=False; print(f"      [{s.t:5.1f}s] sbarramento {q[0]} aperto, {q[2]:.1f} s dopo la riparazione")
        if s.uscita and s.tasto_e and math.dist(e.p,s.uscita)<230 and not s.recitando(): s.finito=True
        s.regole()
    def ruota(s,p,a): p.su=(0,-math.sin(a),math.cos(a))
class Turbina(Capitolo):
    mappa="e1_turbina"; dopo="a4_coppa"; inizio=(230,0,100)
    def costruisci(s):
        s.solido((1400,0,-25),(2860,760,50))
        for x in (1050,1850,2650): s.solido((x,0,46),(232,292,32))
        for X in (2950,4450):
            s.solido((X,0,-25),(320,400,50))
            for l in (-1,1): s.solido((X,l*360,300),(300,400,600))
        s.solido((3700,0,-25),(1220,760,50)); s.solido((5600,0,-28),(2020,780,50)); s.solido((-20,0,500),(80,1300,1200)); s.solido((6660,0,500),(80,1300,1200))
        for l in (-1,1): s.solido((3300,l*410,400),(6800,60,900))
        for x in (3330,4070):
            for l in (-1,1): s.solido((x,l*212,150),(120,100,300))
        s.punto((2600,-372,150),(0,1),2.2,"Stringi la fascetta"); s.punto((6340,372,130),(0,-1),3.,"Sblocca il dado gelato"); s.punto((3700,342,107),(0,-1),2.6,"Libera lo scarico")
        s.sbarra(0,(2775,0,330),(50,740,660)); s.calda=Pezzo("turbina_girante",(2950,0,432)); s.fredda=Pezzo("turbina_compressore",(4450,0,432)); s.pezzi=[s.calda,s.fredda]
        s.a=0; s.giro=0; s.preso=0; s.fase=0; s.tf=3; s.mano=-1; s.f=dict.fromkeys("pale centro freddo ricordo".split(),False)
        s.recita((2.4,"ELIA: Lo scarico. Qui il ferro diventa rosso."),(1.2,"ELIA: Quando il pavimento si accende, su, sugli scudi."))
    def attivo(s,k): return k==s.fatti and (k!=1 or s.f["freddo"])
    def riparato(s,k):
        if k==0: s.recita((.5,"ELIA: Non sfiata più. E adesso le pale.")); s.ob="Passa tra le pale"
        elif k==1: s.recita((.5,"ELIA: Dado gelato. Un quarto di giro, e cede."),(.8,"BRUNO: Dagli un po' di gas, che si scalda.")); s.fase=0; s.tf=3
        else: s.f["ricordo"]=True; s.recita((2,"VERA: Quando è freddo, batte. Poi si scalda, e smette."),(1.4,"ELIA: Le dissi che era normale."))
    def colpisce(s,dx,y,z):
        if abs(dx)>125: return False
        b=432-z; r=math.hypot(y,b); p=2*math.pi/7; d=(math.atan2(y,b)-s.a-.0006*dx)%p; return min(d,p-d)*r<46
    def regole(s):
        e=s.e; x,y,z=e.p; gas=s.fatti>1 and not s.f["ricordo"]
        if gas:
            s.tf+=DT
            if s.tf>=(8,1.4,4.5)[s.fase]: s.tf=0; s.fase=(s.fase+1)%3
        vuole=0 if s.f["ricordo"] else 2.6 if gas and s.fase==2 else .55*.42 if s.preso>=3 else .42
        s.giro+=max(-1.8*DT,min(1.8*DT,vuole-s.giro)); s.a+=s.giro*DT
        for p in s.pezzi: s.ruota(p,s.a)
        sv=min(1,s.giro/2.6); tira=-(90+260*sv)*max(.2,min(1,1.4-(x-4600)/1800)) if x>4600 else 60+120*sv if x<2800 else 0; e.aria=(tira,0); e.terra=(tira*.5,0)
        if not e.volo:
            for X in (2950,4450):
                if s.giro>.1 and any(s.colpisce(x-X,y,z+q) for q in (-70,0,70)):
                    prima=e.v[0]>0; s.preso+=1; s.riporta((X+(-330 if prima else 330),0,155 if X<3000 and prima else 100),(x,y,z+190),1.3); break
            for i in range(2,7):
                if (s.t-.22*i)%5>=4.1 and abs(x-200-400*i)<200 and z<118 and not e.volo and not s.f["ricordo"]:
                    q=[k for k in (1050,1850,2650) if x>k-116]; s.riporta((q[-1],0,155) if q else (420,0,100),(x,0,z+190),1.3)
                    if not s.f.get("scotta"): s.f["scotta"]=True; s.di("ELIA: Scotta! Devo stare sugli scudi.")
        if s.mano<0:
            if x>=800 and not s.fatti: s.mano=0; s.di("BRUNO: Qui soffia. Aspetta, che tolgo la sonda.")
        else:
            p=s.mano; s.mano+=DT
            if p<8<=s.mano: s.di("BRUNO: C'è una perdita, la sento sulle dita.")
            if p<16.4<=s.mano: s.di("BRUNO: Ahia! Scotta, 'sto coso.")
        if not s.f["pale"] and s.fatti and x>2350: s.f["pale"]=True; s.recita((.2,"ELIA: Centomila giri al minuto, quando corre. Adesso dorme."))
        if not s.f["centro"] and x>3250: s.f["centro"]=True; s.recita((0,"ELIA: Un albero solo. Di là il fuoco, di qua il ghiaccio."))
        if x>4750: s.f["freddo"]=True
        if s.f["ricordo"] and not s.uscita and not s.recitando(): s.uscita=(3700,392,107); s.recita((1.2,"ELIA: Più giù. Dove finisce l'olio."))
class Raffreddamento(Capitolo):
    mappa="a5_raffreddamento"; dopo="d3_ventola"; inizio=(220,0,100)
    BOLLE=((520,120),(1700,190),(2760,-150),(3420,170),(6420,0))
    def costruisci(s):
        s.solido((1800,0,-25),(3800,900,50)); s.solido((1800,0,920),(3800,900,60)); s.solido((-50,0,450),(80,900,960))
        for l in (-1,1): s.solido((1800,l*425,450),(3800,80,960)); s.solido((4900,l*700,550),(2400,80,1200)); s.solido((3650,l*560,680),(100,330,460)); s.solido((6120,l*540,370),(60,360,760)); s.solido((6830,l*385,370),(1460,60,800))
        s.solido((1050,540,450),(645,645,900),True); s.solido((2150,-540,450),(645,645,900),True); s.solido((2620,270,190),(330,250,50)); s.solido((2980,-270,315),(330,250,50)); s.solido((3650,0,230),(100,1400,460)); s.solido((3650,0,1130),(100,1400,470))
        s.solido((4900,0,-25),(2440,1500,50)); s.solido((6120,0,950),(60,1500,430)); s.solido((6830,0,760),(1460,800,60)); s.solido((7390,0,370),(40,800,800))
        for x,h in ((0,12),(140,36),(200,70),(250,108),(290,150)):
            for l in (-1,1): s.solido((6830,l*(x+40),h-100),(1460,90 if x else 240,200))
        s.punto((1500,-366,126),(0,1),2.6,"Chiudi il tappo che perde"); s.punto((2980,-372,452),(0,1),3.,"Sali e stringi la fascetta"); s.punto((5700,646,126),(0,-1),2.8,"Chiudi la crepa")
        s.aria=1; s.spinta=0; s.caldo=-1; s.bruno=-1; s.ultima=0; s.preso=False; s.recita((2.2,"ELIA: Acqua. Gira attorno ai cilindri, e porta via il calore."),(1,"ELIA: L'aria è nelle bolle. Da una colonna all'altra."))
    def attivo(s,k): return k==s.fatti
    def riparato(s,k):
        if k==0: s.recita((.6,"SARA: Bruno, qui c'è un segno giallo. È quello di Elia."),(.8,"BRUNO: L'ha già vista, allora."),(.8,"ELIA: Non la ricordo."))
        elif k==1: s.recita((.7,"ELIA: Ho detto che non la ricordo!"))
        else: s.caldo=0; s.ob="Lascia scaldare l'acqua"; s.recita((.6,"BRUNO: La lancetta sale. Lasciala andare un attimo."),(.5,"ELIA: Un attimo per te."))
    def sotto(s,x,z): return not (3600<x<6100 and z>620)
    def regole(s):
        e=s.e; x,y,z=e.p; corpo=s.sotto(x,z); testa=s.sotto(x,z+72); e.peso=.27 if corpo else 1; e.salto=630*(.74 if corpo else 1); e.passo=650*(.68 if corpo else 1)
        if corpo and e.v[2]<-230 and not e.volo: e.v[2]+=(-230-e.v[2])*min(1,6*DT)
        T=s.t%7-4.4; riparo=(640<x<1050 and y>130) or (1740<x<2150 and y<-130); v=-math.sin(math.pi*T/2.6)*(.12 if z>270 else 1) if T>0 and x<3600 and not riparo else 0
        ap=morbido(18,21,s.caldo) if s.caldo>=0 else 0; v=1.5*ap if ap>0 else v; s.spinta+=(v-s.spinta)*min(1,4*DT); cy=-.9*y*ap if ap>0 and x>3700 else 0; e.aria=(620*s.spinta,cy); e.terra=(620*.62*s.spinta,cy*.62)
        d=next((i for i,b in enumerate(s.BOLLE) if math.hypot(x-b[0],y-b[1])<120),-1)
        if d>=0: s.ultima=d
        if not testa or d>=0 or s.uscita or e.volo or s.recitando(): s.aria=min(1,s.aria+(0 if testa and d<0 else 1.4)*DT)
        else: s.aria-=DT/27
        if s.aria<=0: s.aria=.35; b=s.BOLLE[s.ultima]; print("      senza fiato"); s.riporta((*b,110),((x+b[0])/2,(y+b[1])/2,z/2+260),2)
        if s.bruno<0:
            if x>=3900: s.bruno=0; s.di("BRUNO: Fammi vedere il livello.")
        else:
            p=s.bruno; s.bruno+=DT; fuori=not s.sotto(x,z+72) and 3700<x<6100; scende=morbido(5,7,s.bruno)*(1-morbido(22,24,s.bruno))
            if p<8<=s.bruno: s.di("BRUNO: Manca acqua. E questa, da dove esce?")
            if fuori and scende>.9 and not s.preso and math.hypot(x-4900,y)<700: s.preso=True; s.di("BRUNO: Oh! C'è qualcosa che galleggia.")
            q=(max(4600,min(5200,x)),max(-300,min(300,y)),640)
            if s.preso and scende>.9 and fuori and math.dist(q,e.p)<110: s.riporta((3960,0,110),(4600,0,940),2.2)
            if p<22<=s.bruno: s.di("BRUNO: Vabbè. Richiudi.")
        if s.caldo>=0:
            p=s.caldo; s.caldo+=DT
            if p<9<=s.caldo: s.di("ELIA: Il termostato si apre solo col caldo. Ancora un po'.")
            if p<18<=s.caldo: s.ob="La valvola è aperta: vai in fondo al tubo"
            if s.caldo>21 and not s.uscita and x>6880: s.uscita=(7350,0,125); s.recita((.4,"ELIA: Signora, è un rumore da niente. Viaggi tranquilla."),(1.4,"ELIA: Così le dissi."))
class Testata(Capitolo):
    mappa="c1_testata"; dopo="e1_turbina"; inizio=(160,0,100); CAV=(300,2500,4700,6900)
    def costruisci(s):
        s.solido((3600,750,100),(8000,100,2300)); s.solido((3600,-750,100),(8000,100,2300)); s.solido((3600,0,-945),(8000,1500,60)); s.solido((-45,0,500),(60,1500,3000))
        for x in s.CAV:
            s.solido((x,0,-80),(600,1400,160))
            for l in (-1,1): s.solido((x,l*230,300),(150,200,600))
        s.dischi=[]
        for c in range(3):
            for i in range(4):
                for f in (0,1): b=s.solido((800+2200*c+400*i,230 if f else -230,-15),(300,300,30),True); p=Pezzo("testata_piattello",(b.c[0],b.c[1],0)); s.pezzi.append(p); s.dischi.append([b,p,i+4*c,f,0.])
        s.solido((3950,-590,382),(1000,220,35)); s.colata=Pezzo("testata_colata",(5620,0,-950)); s.colata.nascosto=True; s.pezzi.append(s.colata)
        s.punto((2500,-655,118),(0,1),3.,"Stringi il cappello"); s.punto((3890,-665,512),(0,1),3.,"Sali alla mensola"); s.punto((6900,660,118),(0,-1),2.4,"Strappa il fango")
        s.sbarra(0,(2830,0,330),(60,1360,660)); s.sbarra(1,(4780,0,330),(60,1360,660)); s.fase=0; s.tf=0; s.ang=0; s.giro=1.35; s.gas=0; s.sara=-1; s.fuori=-1; s.fondo=0; s.versa=0; s.ricordo=False
        s.recita((2.6,"ELIA: L'albero a camme. Sembra il soffitto di una cattedrale."),(1.5,"ELIA: Le molle salgono e scendono. Devo prendere il ritmo."))
    def attivo(s,k): return k!=2 or s.fuori>10.4
    def riparato(s,k):
        if k==0: s.recita((.6,"ELIA: Il cappello ballava. Adesso no."),(1.2,"ELIA: Il prossimo è lassù. Da solo non ci arrivo."))
        elif k==1: s.recita((.5,"ELIA: Un quarto di giro. Basta un quarto di giro, e cambia tutto.")); s.ob="Prosegui verso il fondo"
        else: s.ricordo=True; s.recita((2.2,"VERA: Lei sente i motori, vero? Mi hanno detto che li sente."),(1.6,"ELIA: Li sentivo."))
    def regole(s):
        e=s.e; x,y,z=e.p
        if s.ricordo: pass
        elif s.sara>=0: q=max(0,math.sin(s.t*1.9))**2; s.fase=0; s.tf=0; s.giro=2.1*q; s.ang+=DT*s.giro
        else:
            vuole=4.2 if s.fase==2 else 1.35; s.giro+=max(-4*DT,min(4*DT,vuole-s.giro)); s.ang+=s.giro*DT; s.tf+=DT
            if s.tf>=(7,1.4,5)[s.fase]:
                s.tf=0; s.fase=(s.fase+1)%3
                if s.fase==1:
                    s.gas+=1
                    if s.gas==1: s.di("BRUNO: Adesso un po' di gas. Senti come canta.")
                    if s.gas==3: s.di("BRUNO: Ancora un filo.")
        for d in s.dischi:
            a=s.ang-.9*d[2]+(1.6 if d[3] else 0); c=math.cos(a); h=-200*c*c*(3-2*c) if c>0 else 0; vel=1200*c*(1-c)*math.sin(a)*s.giro if c>0 else 0; d[0].c[2]=h-15; d[1].c.z=h; d[4]-=DT
            if e.base is d[0] and not e.cade_ and d[4]<=0 and s.fase==2 and vel>600: d[4]=1; e.p[2]=h+MEZZO; e.v[2]=1250; e.cade_=True; e.base=None; e.salti=1; e.inaria=1; print(f"      [{s.t:5.1f}s] lanciato da {e.get_actor_location().to_tuple()}")
        if z<-690 and not e.volo:
            s.fondo+=DT
            if s.fondo>.6: q=max([300]+[c for c in s.CAV if x>c]); s.fondo=0; s.riporta((q,0,110),((x+q)/2,y*.4,520),1.9)
        else: s.fondo=0
        if s.sara<0:
            if s.fatti>=2 and x>=4420 and z<=380: s.sara=0; s.ob="Passa oltre la colata"; s.recita((.3,"SARA: Il ticchettio è diminuito. Ma non lo sta toccando nessuno."),(.4,"BRUNO: È secco, mettici un goccio d'olio. Io lo giro a mano."))
        else:
            s.sara+=DT; T=s.sara
            if s.fuori<0 and x>6620 and T>14: s.fuori=0
            if s.fuori>=0:
                p=s.fuori; s.fuori+=DT
                for q,b in ((1.4,"SARA: Aspetta. Ti ho visto."),(6.2,"BRUNO: Sara, chiudi. Ci va dentro la polvere."),(10.4,"ELIA: Lei guarda. Lui no. È sempre stato così.")):
                    if p<q<=s.fuori: s.di(b)
            v=T>12.5 and s.fuori<0 and (T-12.5)%9.5<6.5; s.versa+=max(-2.6*DT,min(1.8*DT,(1 if v else 0)-s.versa)); s.colata.nascosto=s.versa<.02
            if s.versa>.6 and not e.volo and math.hypot(x-5620-170*math.sin(T*.55),y-250*math.sin(T*.8))<105 and x<6560: s.riporta((4700,0,110),(x,y*.5,520),2)
        if s.ricordo and not s.uscita and not s.recitando(): s.uscita=(7200,0,108); s.recita((1.4,"ELIA: Viene da sotto. Dallo scarico."))
class Fanale(Capitolo):
    """Il capitolo in Unreal/Strumenti/da_fare/fanale: piani, guasti e numeri si leggono da LogicaFanale.h, non sono copiati."""
    cartella=os.path.join(RADICE,"Unreal","Strumenti","da_fare","fanale"); mappa="f3_fanale"; dopo="f2_parabrezza"; inizio=(110,-860,300)
    def costruisci(s):
        t=open(os.path.join(s.cartella,"LogicaFanale.h"),encoding="utf-8").read(); num=lambda q:[float(x) for x in re.findall(r"-?\d+(?:\.\d+)?",q)]
        s.n={k:float(v) for k,v in re.findall(r"(\w+) = (-?[\d.]+)f?[,;]",t)}; s.piani=[num(q)[:5] for q in re.findall(r"^\t\t\{ (.+?) \},\s+// \d",t,re.M)]; assert len(s.piani)==10
        for x,y,z,lx,ly in s.piani: s.solido((x,y,z-20),(lx,ly,40))
        for y in (-1260,1260): s.solido((1300,y,750),(3000,60,2300))
        for x in (-130,2730): s.solido((x,0,750),(60,2600,2300))
        s.solido((500,0,620),(220,220,260)); s.solido((810,0,620),(420,130,130)); s.tela=s.solido((1580,0,900),(40,2460,1500))
        g=[num(q)[:6] for q in re.findall(r"^\t\t\{ (.+?) \},\s+// l?[ai]",t[t.index("Guasto Guasti"):],re.M)][:3]; assert len(g)==3
        for q,d,c in zip(g,(3.,2.6,3.),("Stringi la ghiera","Libera la falena","Raddrizza il fascio")): s.punto(tuple(q[:3]),tuple(q[3:5]),d,c)
        s.sicuro=(150,-800,300); s.calore=s.visto=s.tb=0.; s.fase="ripara"; s.frena=-1; s.colpi=-1; s.massimo=0.; s.recita((1.4,"ELIA: Il fanale."),(1.,"BRUNO: Il faro balla."))
    def riparato(s,k):
        if k==0: s.recita((.7,"BRUNO: Oh."),(1.,"SARA: Cos'e?"),(.7,"BRUNO: Una falena."))
        elif k==1: s.tela.vivo=False; s.recita((.8,"ELIA: Vai."),(1.8,"ELIA: Sono io."))
        else: s.recita((.9,"VERA: Da lontano."),(1.2,"ELIA: Stavolta."))
        s.ob=""
    def regole(s):
        e=s.e; x,y,z=e.p; d=x-s.n["LampadaX"]; fascio=60<d and x<2700 and abs(y)<s.n["Largo"]*d and abs(z-620)<260
        if not e.volo:
            for q in s.piani:
                if abs(x-q[0])<q[3]/2 and abs(y-q[1])<q[4]/2 and abs(z-92-q[2])<20: s.sicuro=(max(q[0]-max(0,q[3]/2-80),min(q[0]+max(0,q[3]/2-80),x)),max(q[1]-max(0,q[4]/2-80),min(q[1]+max(0,q[4]/2-80),y)),q[2]+100)
            if z-92<s.sicuro[2]-480 or z-92<-60: s.riporta(s.sicuro,((x+s.sicuro[0])/2,(y+s.sicuro[1])/2,s.sicuro[2]+420),1.5); return
            luce=.45 if s.fatti<1 else 1; q=.45*max(0,1-d/s.n["Caldo"])*luce if fascio and s.fase in("ripara","mostrati") else 0
            s.calore=min(1,s.calore+q*DT) if q>0 else max(0,s.calore-.35*DT); s.massimo=max(s.massimo,s.calore)
            if s.calore>=1: s.calore=0; s.riporta((620,430,620),(x,y+160,z+260),1.2)
        if s.fase=="ripara" and s.fatti==3 and not s.recitando(): s.fase="mostrati"; s.calore=min(s.calore,s.n["CalorePartenza"]); s.ob="Fai vedere la tua ombra: mettiti davanti alla lampada"
        elif s.fase=="mostrati":
            s.visto=min(1,s.visto+DT*640/d/s.n["Accorge"]) if fascio and d<=640 and not e.volo else max(0,s.visto-.15*DT)
            if s.visto>=1: s.fase="frenata"; s.frena=0; s.ob="Tieniti"; s.recita((0,"SARA: Frena!")); print(f"      [{s.t:5.1f}s] visto; calore massimo finora {s.massimo:.2f}")
        elif s.fase=="frenata":
            s.frena+=DT
            if s.frena>.8+5.5/4.5+1 and not s.recitando(): s.fase="fiori"; s.ob="Guarda fuori, oltre il vetro"; s.recita(*[(q,"BRUNO: Dove?") for q in (.6,.6,.9,.8,2.,.8,1.4,1.6)])
        elif s.fase=="fiori" and not s.recitando(): s.fase="bussa"; s.ob="Aspetta: Bruno è sceso"
        elif s.fase=="bussa":
            p=s.tb; s.tb+=DT
            if p<4.4<=s.tb: s.recita((0,"BRUNO (davanti): Vieni."))
            if s.tb>4.5 and s.colpi<0 and not s.recitando(): s.colpi=0
            if s.colpi>=0:
                p=s.colpi; s.colpi+=DT
                if p<3.2<=s.colpi: s.recita((0,"BRUNO (davanti): Niente."),(1.2,"ELIA: Tre colpi."))
                if s.colpi>3.3 and not s.recitando(): s.colpi=3.3; s.via=getattr(s,"via",0)+DT
                if getattr(s,"via",0)>2.6: s.fase="uscita"; s.ob="Segui il tubo dell'acqua, fino al vetro"; s.uscita=(2250,-1215,707); s.recita((.6,"BRUNO: Una falena."),(1.,"ELIA: Il tubo."))
def gioca(cls,codice,limite=420):
    c=cls(); u=types.ModuleType("unreal"); chiama=[]; fine=[None]; mappa=[c.mappa]; errori=[]; righe=[]
    u.Vector=V; u.Character="c"; u.StaticMeshActor="s"; u.ObjectIterator=lambda k:[c.e] if k=="c" else c.pezzi; u.Rotator=lambda **k:None
    def scrivi(m):
        if "LENTO" in m or "script avviato" in m: return
        if "ERRORE" in m: errori.append(m)
        print(f"  [{c.t:5.1f}s] {m[:230]}")
    u.log=scrivi; u.log_error=lambda m:(errori.append(m),print("  "+m))
    def comando(_,t):
        if t.startswith("Input.+key E"): c.tasto_e=True
        elif t.startswith("Input.-key E"): c.tasto_e=False
        elif t.startswith("Input.+key SpaceBar"): c.e.salta()
        elif t=="quit": fine[0]=True
    ctl=types.SimpleNamespace(set_control_rotation=lambda r:None,get_control_rotation=lambda:None)
    gm=types.SimpleNamespace(parla_prova=c.recitando,obiettivo_prova=lambda:c.ob,riparati_prova=lambda:c.fatti,turno_prova=lambda:c.acceso)
    u.SystemLibrary=types.SimpleNamespace(execute_console_command=comando); u.GameplayStatics=types.SimpleNamespace(get_time_seconds=lambda e:c.t,get_player_controller=lambda e,i:ctl,get_current_level_name=lambda e:mappa[0],get_game_mode=lambda e:gm)
    u.register_slate_post_tick_callback=lambda f:chiama.append(f) or 1; u.unregister_slate_post_tick_callback=lambda h:None
    sys.modules["unreal"]=u; os.environ.update(FOTO_USCITA="",CAPITOLO=codice,COPIONI=getattr(cls,"cartella",PROVA)); exec(compile(open(GIOCATORE,encoding="utf-8").read(),GIOCATORE,"exec"),{"__name__":"giocatore"})
    while not fine[0] and c.t<limite:
        c.passo()
        if c.finito: mappa[0]=cls.dopo
        chiama[0](DT)
    if not fine[0]: errori.append("tempo scaduto"); print("  ERRORE tempo scaduto a",c.e.get_actor_location().to_tuple(),c.ob)
    return errori
if __name__=="__main__":
    TUTTI={"e1":Turbina,"a5":Raffreddamento,"c1":Testata,"f3":Fanale}; male=0
    for k in sys.argv[1:] or TUTTI: print("==",k); e=gioca(TUTTI[k],k); male+=bool(e); print("  ->",f"{len(e)} errori" if e else "arriva in fondo")
    sys.exit(male)
