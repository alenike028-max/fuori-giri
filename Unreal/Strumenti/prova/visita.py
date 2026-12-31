# Percorre i capitoli da solo e fotografa cio che di solito non si guarda: come si arriva, ogni gesto delle mani, ogni uscita da lontano e da vicino.
# CAPITOLI="a2 a3 ..." per farne solo alcuni. Si lancia con visita.ps1.
import unreal, os, math, traceback, time
O=os.environ["FOTO_USCITA"]; SL=unreal.SystemLibrary; GS=unreal.GameplayStatics; V=unreal.Vector
MAPPE=["a2_aspirazione","a3_cilindri","c1_testata","e1_turbina","a4_coppa_dell_olio","a5_raffreddamento","d3_ventola","c2_serbatoio","a6_impianto_elettrico","f1_radio","a9_autostrada","d4_il_banco","d6_blocchetto","c4_abitacolo","d1_cambio","d2_freni","d5_sospensioni","f2_parabrezza","a7_distribuzione","a8_il_bullone_e_lo_scarico"]
SOLO=os.environ.get("CAPITOLI","").split() or [m[:2] for m in MAPPE[:16]]
# Dove mettersi perche il capitolo faccia succedere quello che manca: prima di un guasto (indice) o alla fine ("fine").
POSTI={("a2","fine"):(25400,0,120),("a3","fine"):(0,0,1330),("c1",2):(6700,0,110),("e1",1):(5200,0,110),("a5","fine"):(7050,0,140),("d3","fine"):(0,-690,2900),("c2","fine"):(4060,320,300),("a6","fine"):(5700,0,100),("a9",1):(6050,0,110),("d4",2):(4700,-100,120),("a4","fine"):(3000,-300,215)}
st={"reale":0.0}
def log(*a): unreal.log("GIOCO "+" ".join(str(x) for x in a))
def elia():
    return next((p for p in unreal.ObjectIterator(unreal.Character) if p.get_name().startswith("EliaCharacter") and p.get_world() and "Default__" not in p.get_name() and GS.get_player_controller(p,0) and p.get_controller()),None)
def livello():
    try:
        e=elia(); return GS.get_current_level_name(e) if e else ""
    except Exception: return ""
def reale(t):
    f=st["reale"]+t
    while st["reale"]<f: yield
class G:
    def __init__(s): s.e=elia(); s.pc=GS.get_player_controller(s.e,0); s.gm=GS.get_game_mode(s.e)
    def cmd(s,c): SL.execute_console_command(s.e,c)
    def ora(s): return GS.get_time_seconds(s.e)
    def aspetta(s,t):
        f=s.ora()+t; lim=st["reale"]+t*3+20
        while s.ora()<f and st["reale"]<lim: yield
    def foto(s,n): s.cmd(f'HighResShot 960x540 filename="{O}/{n}.png"')
    def guarda(s,p):
        o=s.e.get_actor_location(); d=V(p.x-o.x,p.y-o.y,p.z-o.z-68); s.pc.set_control_rotation(unreal.Rotator(roll=0,pitch=max(-70,min(70,math.degrees(math.atan2(d.z,math.hypot(d.x,d.y))))),yaw=math.degrees(math.atan2(d.y,d.x))))
    def terra(s,p,su=70,giu=520):
        h=SL.line_trace_single(s.e,V(p.x,p.y,p.z+su),V(p.x,p.y,p.z-giu),unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[s.e],unreal.DrawDebugTrace.NONE,True)
        if h:
            t=h.to_tuple(); return t[4].z if t[0] else None
        return None
    def metti(s,p,vola=False):
        z=s.terra(p); m=s.e.character_movement
        if z is None or vola: s.e.set_actor_location(V(p.x,p.y,p.z-25),False,True); m.set_movement_mode(unreal.MovementMode.MOVE_FLYING); m.set_editor_property("velocity",V(0,0,0)); return False
        s.e.set_actor_location(V(p.x,p.y,z+94),False,True); m.set_movement_mode(unreal.MovementMode.MOVE_WALKING); return True
def giro():
    for m in [m for m in MAPPE if m[:2] in SOLO]:
        c=m[:2]; e=elia(); prima=livello()
        SL.execute_console_command(e,f"open /Game/Mappe/{m}?subito?dalbuio?da=/Game/Mappe/a1_officina"); t0=st["reale"]
        yield from reale(1.0)
        while not (livello()==m and GS.get_time_seconds(elia())>0.2):
            if st["reale"]>t0+150: log("ERRORE",m,"non si apre"); break
            yield
        if livello()!=m: continue
        try:
            g=G(); log(f"=== {m} aperta in {st['reale']-t0:.0f} s")
            yield from g.aspetta(1.5); g.foto(f"{c}_01_arrivo"); yield from g.aspetta(.5); g.foto(f"{c}_02_arrivo"); yield from g.aspetta(1.6)
            g.foto(f"{c}_03_davanti"); yield from g.aspetta(.3); r=g.pc.get_control_rotation(); g.pc.set_control_rotation(unreal.Rotator(roll=0,pitch=0,yaw=r.yaw+180)); yield from g.aspetta(.4); g.foto(f"{c}_04_dietro"); yield from g.aspetta(.3)
            fatti=0
            for i in range(6):
                gu=list(g.gm.guasti_prova())
                if (c,i) in POSTI: p=POSTI[(c,i)]; g.metti(V(*p)); yield from g.aspetta(1.0); g.cmd("slomo 4"); yield from g.aspetta(9 if c!="c1" else 34); g.cmd("slomo 1"); gu=list(g.gm.guasti_prova())
                if i>=len(gu) or not gu[i]:
                    if i>=len(gu): break
                    continue
                P=list(g.gm.punti_prova())[i]; U=list(g.gm.versi_prova())[i]; d=V(P.x+U.x*118,P.y+U.y*118,P.z)
                aterra=g.metti(d); g.guarda(P); yield from g.aspetta(.5); g.guarda(P); log(c,"guasto",i,"a terra" if aterra else "SOSPESO",P.to_tuple(),"|",g.gm.obiettivo_prova())
                g.cmd("Input.+key E 1"); yield from g.aspetta(.55); g.foto(f"{c}_1{i}_gesto_a"); yield from g.aspetta(.6); g.foto(f"{c}_1{i}_gesto_b"); yield from g.aspetta(.25); g.cmd("Input.-key E"); g.gm.completa_prova(i); fatti+=1; yield from g.aspetta(.4)
                g.e.character_movement.set_movement_mode(unreal.MovementMode.MOVE_FALLING)
            if (c,"fine") in POSTI: g.metti(V(*POSTI[(c,"fine")]))
            g.cmd("slomo 5"); t1=st["reale"]
            while g.gm.varco_prova().length()<1 and st["reale"]<t1+26:
                if (c,"fine") in POSTI and int((st["reale"]-t1)*2)%8==0: g.metti(V(*POSTI[(c,"fine")]))
                yield
            g.cmd("slomo 1"); W=g.gm.varco_prova()
            if W.length()<1: log("ERRORE",c,"l'uscita non si apre dopo",fatti,"guasti;",g.gm.obiettivo_prova()); continue
            D=g.gm.varco_verso_prova(); log(c,"uscita",W.to_tuple(),"verso",D.to_tuple(),"|",g.gm.obiettivo_prova())
            for n,q in (("80_uscita_lontano",420),("81_uscita_vicino",170)):
                g.metti(V(W.x-D.x*q,W.y-D.y*q,W.z)); g.guarda(W); yield from g.aspetta(1.0); g.guarda(W); yield from g.aspetta(.15); g.foto(f"{c}_{n}"); yield from g.aspetta(.3)
            lim=st["reale"]+30; g.cmd("slomo 4")
            while g.gm.parla_prova() and st["reale"]<lim: yield
            g.cmd("slomo 1"); g.guarda(W); g.cmd("Input.+key E 1"); yield from g.aspetta(1.25); g.foto(f"{c}_82_entra"); yield from g.aspetta(.45); g.foto(f"{c}_83_entra"); yield from g.aspetta(.4); g.cmd("Input.-key E")
        except Exception: unreal.log_error("GIOCO errore in "+m+" "+traceback.format_exc())
g=None
def tick(dt):
    global g
    st["reale"]+=min(dt,.25)
    try:
        if g is None:
            if not elia():
                if st["reale"]>150: raise RuntimeError("Elia non trovato")
                return
            g=giro()
        next(g)
    except StopIteration:
        log("visita finita"); unreal.unregister_slate_post_tick_callback(h); SL.execute_console_command(None,"quit")
    except Exception:
        unreal.log_error("GIOCO errore "+traceback.format_exc()); unreal.unregister_slate_post_tick_callback(h); SL.execute_console_command(None,"quit")
h=unreal.register_slate_post_tick_callback(tick); log("visita avviata",SOLO)
