# Base comune per giocare da solo un capitolo: muove Elia davvero, fotografa, controlla. Il copione sta in cap_<codice>.py.
import unreal, os, math, traceback, time
O=os.environ["FOTO_USCITA"]; CAP=os.environ["CAPITOLO"]; SL=unreal.SystemLibrary; GS=unreal.GameplayStatics; V=unreal.Vector
SOLO=os.environ.get("SOLO","")
st={"reale":0.0}
def log(*a): unreal.log("GIOCO "+" ".join(str(x) for x in a))
def esito(ok,cosa): log("OK    " if ok else "ERRORE",cosa); return ok
def elia():
    return next((p for p in unreal.ObjectIterator(unreal.Character) if p.get_name().startswith("EliaCharacter") and p.get_world() and "Default__" not in p.get_name() and GS.get_player_controller(p,0) and p.get_controller()),None)
def livello():
    try:
        e=elia(); return GS.get_current_level_name(e) if e else ""
    except Exception: return ""
def pezzi(nome):
    r=[]
    for a in unreal.ObjectIterator(unreal.StaticMeshActor):
        if "Default__" in a.get_name() or not a.get_world(): continue
        m=a.static_mesh_component.static_mesh
        if m and m.get_name()==nome: r.append(a)
    return r
class G:
    def __init__(s): s.e=elia(); s.pc=GS.get_player_controller(s.e,0); s.mappa=GS.get_current_level_name(s.e)
    def ora(s): return GS.get_time_seconds(s.e)
    def pos(s): return s.e.get_actor_location()
    def piedi(s): return s.pos().z-90
    def cade(s): return s.e.character_movement.is_falling()
    def cmd(s,c): SL.execute_console_command(s.e,c)
    def foto(s,n): s.cmd(f'HighResShot 1280x720 filename="{O}/{CAP}_{n}.png"')
    def scatto(s,n): s.foto(n); yield from s.aspetta(.3)
    def guarda(s,g,p=-10): s.pc.set_control_rotation(unreal.Rotator(roll=0,pitch=p,yaw=g))
    def spingi(s,x,y):
        l=max(1,math.hypot(x,y)); s.e.add_movement_input(V(x/l,y/l,0),1.0,True)
    def aspetta(s,t):
        f=s.ora()+t
        while s.ora()<f: yield
    def finche(s,cond,limite=20):
        f=s.ora()+limite
        while not cond():
            if s.ora()>f: return False
            yield
        return True
    def tocca(s,k):
        s.cmd(f"Input.+key {k} 1"); yield from s.aspetta(.05); s.cmd(f"Input.-key {k}")
    def cammina(s,x,y,vicino=40,limite=8):
        t=s.ora()
        while math.hypot(x-s.pos().x,y-s.pos().y)>vicino:
            if s.ora()>t+limite: esito(False,f"non arriva a {x:.0f},{y:.0f}: fermo a {s.pos().to_tuple()}"); return False
            s.spingi(x-s.pos().x,y-s.pos().y); yield
        return True
    def salta(s,x,y,doppio=True,limite=3):
        """Salta verso un punto, e raddoppia in cima. Vero se atterra vicino."""
        yield from s.tocca("SpaceBar"); t=s.ora(); due=not doppio
        while s.ora()<t+limite:
            d=math.hypot(x-s.pos().x,y-s.pos().y)
            if d>25: s.spingi(x-s.pos().x,y-s.pos().y)
            if not due and s.e.get_velocity().z<20: due=True; yield from s.tocca("SpaceBar")
            if s.ora()>t+.25 and not s.cade(): break
            yield
        return math.hypot(x-s.pos().x,y-s.pos().y)<170
    def tieni(s,t,n=None):
        """Tiene premuto. Se e una riparazione aspetta che nessuno parli, e molla quando il turno passa al guasto dopo."""
        lunga=t>=2 and hasattr(GS.get_game_mode(s.e),"turno_prova")
        if lunga: yield from s.finche(lambda: not s.gm_parla(),22); yield from s.finche(lambda: GS.get_game_mode(s.e).turno_prova()>=0,4)
        n0=GS.get_game_mode(s.e).turno_prova() if lunga else None
        s.cmd("Input.+key E 1"); yield from s.aspetta(t*.6)
        if n: s.foto(n)
        if lunga and n0>=0:
            ok=yield from s.finche(lambda: GS.get_game_mode(s.e).turno_prova()!=n0,t*.4+6); esito(ok,f"riparato {n0} ({n or ''})"+("" if ok else f": {s.obiettivo()[:90]} {s.pos().to_tuple()}")); yield from s.aspetta(.2)
        else: yield from s.aspetta(t*.4+.3)
        s.cmd("Input.-key E")
    def gm_parla(s): return GS.get_game_mode(s.e).parla_prova()
    def obiettivo(s): return str(GS.get_game_mode(s.e).obiettivo_prova())
    def ripara(s,n,nome,t=16):
        """Aspetta che il guasto n sia il suo turno, poi tiene premuto finche non e riparato."""
        ok=yield from s.finche(lambda: GS.get_game_mode(s.e).turno_prova()==n,28)
        if not ok: esito(False,f"il guasto {n} non si accende: turno {GS.get_game_mode(s.e).turno_prova()}, {s.obiettivo()[:80]}, {s.pos().to_tuple()}"); return False
        s.cmd("Input.+key E 1"); yield from s.aspetta(1.1); s.foto(nome)
        ok=yield from s.finche(lambda: GS.get_game_mode(s.e).turno_prova()!=n,t); yield from s.aspetta(.25); s.cmd("Input.-key E"); return esito(ok,f"riparato {n}, {nome}")
    def esci(s,prossima):
        s.cmd("Input.+key E 1"); f=st["reale"]+25; a=st["reale"]; n=0
        while livello()==s.mappa and st["reale"]<f:
            if n<5 and st["reale"]>a+.5+.8*n: s.foto(f"99{'abcde'[n]}_uscita"); n+=1
            yield
        esito(prossima in livello(),f"il passaggio porta a {livello() or 'nessuna mappa'}")
g=None
def tick(dt):
    global g
    st["reale"]+=dt; st.setdefault("dt",[]).append(dt); w=time.perf_counter(); st["fr"]=st.get("fr",0)+1
    if w-st.setdefault("w",w)>2:
        f=st["fr"]/(w-st["w"]); st["w"]=w; st["fr"]=0
        if f<45: log(f"LENTO {f:.0f} fps a {st['reale']:.0f} s", elia().get_actor_location().to_tuple() if elia() else "")
    try:
        if g is None:
            if not elia():
                if st["reale"]>120: raise RuntimeError("Elia non trovato")
                return
            g=capitolo()
        next(g)
    except StopIteration:
        d=sorted(st["dt"][200:]) or [1]; log("fine; fluidita: media %.0f fps, 1%% peggiore %.0f"%(len(d)/sum(d),1/d[int(len(d)*.99)])); unreal.unregister_slate_post_tick_callback(h); SL.execute_console_command(None,"quit")
    except Exception:
        unreal.log_error("GIOCO errore "+traceback.format_exc()); unreal.unregister_slate_post_tick_callback(h); SL.execute_console_command(None,"quit")
exec(open(os.path.join(os.environ["COPIONI"],f"cap_{CAP}.py"),encoding="utf-8").read())
h=unreal.register_slate_post_tick_callback(tick); log("script avviato",CAP)
