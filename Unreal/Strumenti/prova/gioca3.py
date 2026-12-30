# Gioca il capitolo camminando e saltando davvero: solo le misure iniziali usano il teletrasporto.
import unreal, os, math, traceback
O = os.environ["FOTO_USCITA"]; SL = unreal.SystemLibrary; GS = unreal.GameplayStatics
V = unreal.Vector
st = {"reale": 0.0, "attesa": 0.0}
def log(*a): unreal.log("GIOCO " + " ".join(str(x) for x in a))
def _(): pass
def esito(ok, cosa): log("OK    " if ok else "ERRORE", cosa)
def elia():
    return next((p for p in unreal.ObjectIterator(unreal.Character) if p.get_name().startswith("EliaCharacter") and p.get_world() and "Default__" not in p.get_name()), None)
def pol(g, r, z=0.0): a = math.radians(g); return V(r * math.cos(a), r * math.sin(a), z)
def gioco():
    e = elia(); pc = GS.get_player_controller(e, 0)
    ora = lambda: GS.get_time_seconds(e)
    pos = e.get_actor_location
    piedi = lambda: pos().z - 90
    raggio = lambda: math.hypot(pos().x, pos().y)
    cade = lambda: e.character_movement.is_falling()
    cmd = lambda c: SL.execute_console_command(e, c)
    foto = lambda n: log("momento", n, round(ora(), 1)) if os.environ.get("SENZA_FOTO") else cmd(f'HighResShot 1280x720 filename="{O}/cil_{n}.png"')
    guarda = lambda g, p=-12: pc.set_control_rotation(unreal.Rotator(roll=0, pitch=p, yaw=g))
    def spingi(d): e.add_movement_input(d, 1.0, True)
    def aspetta(s):
        t = ora()
        while ora() < t + s: yield
    def tocca(k):
        cmd(f"Input.+key {k} 1"); yield from aspetta(.05); cmd(f"Input.-key {k}")
    def a_terra(limite=4):
        t = ora()
        while cade() and ora() < t + limite: yield
    def cammina(x, y, vicino=40, limite=6):
        t = ora()
        while math.hypot(x - pos().x, y - pos().y) > vicino:
            if ora() > t + limite: esito(False, f"non arriva a {x:.0f},{y:.0f}: fermo a {pos().to_tuple()}"); return
            spingi(V(x - pos().x, y - pos().y, 0)); yield
    def ripara(n):
        cmd("Input.+key E 1"); yield from aspetta(2); foto(n); yield from aspetta(2.5); cmd("Input.-key E")
    corpo = e.mesh.get_skeletal_mesh_asset() if hasattr(e.mesh, "get_skeletal_mesh_asset") else "?"
    if "Manny" in str(corpo): e.mesh.set_skeletal_mesh_asset(unreal.load_asset("/Game/Characters/Elia/SKM_Elia"))
    log("corpo:", e.mesh.get_skeletal_mesh_asset().get_name(), "anim:", e.mesh.get_anim_instance())
    L = unreal.AudioMixerLibrary; L.start_recording_output(e, 100.0); inizio = ora(); log("registro da", round(inizio, 2))
    yield from aspetta(1); guarda(180); yield from aspetta(.5); foto("01_arrivo")
    esito(raggio() > 1000, "si parte dalla nicchia sicura")
    # Misure
    e.set_actor_location(V(0, 0, 95), False, True); yield from a_terra(); base = piedi()
    yield from aspetta(1.5); base = piedi(); yield from tocca("SpaceBar"); t = ora()
    while not cade() and ora() < t + .5: yield
    alto = piedi(); secondo = False; t = ora()
    while cade() and ora() < t + 4:
        alto = max(alto, piedi())
        if not secondo and e.get_velocity().z < 30: secondo = True; yield from tocca("SpaceBar")
        yield
    esito(200 <= alto - base <= 300, f"doppio salto: {alto - base:.0f} cm")
    e.set_actor_location(V(-600, 0, 95), False, True); yield from a_terra()
    guarda(0); yield from aspetta(.4); x = pos().x
    yield from tocca("LeftShift"); yield from aspetta(.7)
    esito(200 <= pos().x - x <= 420, f"scatto a terra: {pos().x - x:.0f} cm")
    # Salto un attimo dopo il bordo della nicchia alta, poi doppio salto e due scatti in aria.
    e.set_actor_location(pol(213.75, 1150, 545), False, True); yield from a_terra()
    while not cade(): spingi(pol(33.75, 1)); yield
    yield from aspetta(.03); z = piedi(); yield from tocca("SpaceBar"); yield from aspetta(.12)
    esito(piedi() > z + 20, f"salto in ritardo dal bordo: +{piedi() - z:.0f} cm")
    log("salti contati dopo il salto in ritardo:", e.get_editor_property("jump_current_count"))
    yield from aspetta(.2); prima = e.get_velocity().z; yield from tocca("SpaceBar"); t = ora(); vz = -999
    while ora() < t + .2: vz = max(vz, e.get_velocity().z); yield
    esito(vz > prima + 200, f"({prima:.0f} -> {vz:.0f} cm/s) dopo il salto in ritardo resta il doppio salto")
    vmax = lambda: math.hypot(e.get_velocity().x, e.get_velocity().y)
    yield from tocca("LeftShift"); yield from aspetta(.02); primo = vmax()
    yield from aspetta(.55); inaria = cade(); yield from tocca("LeftShift"); yield from aspetta(.02); dopo = vmax()
    esito(primo > 1200, f"scatto in aria: {primo:.0f} cm/s")
    if inaria and cade(): esito(dopo < 1200, "in aria un solo scatto")
    else: log("NOTA  a terra prima del secondo scatto: non misurato")
    yield from a_terra(); log("misure finite a", round(ora(), 1))
    # Prima riparazione, a piedi
    yield from cammina(0, 0); guarda(90); p = pol(90, 1330); yield from cammina(p.x, p.y); yield from ripara("04_guasto1")
    # Seconda: si aspetta sul pistone, spingendo verso la parete, e si entra quando arriva la nicchia
    guarda(213.75, 0); yield from cammina(0, 300); p = pol(213.75, 850); yield from cammina(p.x, p.y)
    while ora() < 20: yield
    foto("05_avviso"); t = ora()
    while piedi() < 200:
        if ora() > 30: esito(False, "il pistone non sale"); break
        yield
    foto("06_sale")
    while raggio() < 1200 and ora() < 34: spingi(pol(213.75, 1)); yield
    yield from a_terra()
    esito(raggio() > 1100 and 440 < piedi() < 460, f"sceso nella nicchia alta: piedi a {piedi():.0f}")
    p = pol(213.75, 1330); yield from cammina(p.x, p.y); yield from ripara("07_guasto2")
    p = pol(213.75, 500); yield from cammina(p.x, p.y)
    # Ci si fa schiacciare al primo giro del secondo avviamento
    while ora() < 58: yield
    basso = False
    while ora() < 64 and not basso: basso = elia().get_editor_property("is_crouched"); yield
    foto("08_schiacciato"); t = ora()
    while elia().get_editor_property("is_crouched") and ora() < t + 6: yield
    esito(basso and ora() < t + 6, f"si accuccia tra pistone e soffitto per {ora()-t:.1f} s e si rialza, piedi a {piedi():.0f}")
    # Terza: portati in cima al centro, doppio salto nel foro
    yield from cammina(0, 0); guarda(180, 10)
    while piedi() < 700:
        if ora() > 70: esito(False, "non sale al centro"); break
        yield
    foto("09_soffitto")
    while piedi() < 985 and ora() < 70: yield
    yield from tocca("SpaceBar")
    while e.get_velocity().z > 60: yield
    yield from tocca("SpaceBar"); t = ora()
    while ora() < t + 1.5 and pos().x > -300:
        if piedi() > 1200: spingi(V(-1, 0, 0))
        yield
    esito(piedi() > 1150, f"dentro la camera della candela: piedi a {piedi():.0f}")
    guarda(180, -10); yield from cammina(-380, 0); yield from ripara("10_candela")
    while ora() < 73: yield
    foto("11_finale")
    gm = GS.get_game_mode(e); t = ora()
    for k in range(12):
        while ora() < 73 + 1.6 * (k + 1): yield
        foto(f"11{chr(97 + k)}_sara")
    while ora() < 107: yield
    foto("12_titolo"); yield from aspetta(1.5); L.stop_recording_output(e, unreal.AudioRecordingExportType.WAV_FILE, "partita", ""); yield from aspetta(1); d = sorted(st["dt"][200:]); log("fluidita: media %.0f fps, 1%% peggiore %.0f fps" % (len(d)/sum(d), 1/d[int(len(d)*.99)])); n0 = st["reale"] - ora(); per = {}
    for x, q in st["quando"][200:]: per.setdefault(int(q - n0) // 4 * 4, []).append(x)
    log("per tratti di 4 s (media fps/peggiore):", " ".join(f"{k}:{len(v)/sum(v):.0f}/{1/max(v):.0f}" for k, v in sorted(per.items())))
    log("lenti", " ".join(f"{q-n0:.1f}s={x*1000:.0f}ms" for x, q in sorted(st["quando"][200:], reverse=True)[:25]))
    log("fine a", round(ora(), 1))
g = None
def tick(dt):
    global g
    st["reale"] += dt
    st.setdefault("dt",[]).append(dt); st.setdefault("quando",[]).append((dt, st["reale"]))
    try:
        if g is None:
            e = elia()
            if not e:
                if st["reale"] > 120: raise RuntimeError("Elia non trovato")
                return
            pc = GS.get_player_controller(e, 0)
            pc.set_ignore_move_input(True); pc.set_ignore_look_input(True)
            g = gioco()
        next(g)
    except StopIteration:
        unreal.unregister_slate_post_tick_callback(h); SL.execute_console_command(None, "quit")
    except Exception:
        unreal.log_error("GIOCO errore " + traceback.format_exc()); unreal.unregister_slate_post_tick_callback(h); SL.execute_console_command(None, "quit")
h = unreal.register_slate_post_tick_callback(tick)
unreal.log("GIOCO script avviato")
