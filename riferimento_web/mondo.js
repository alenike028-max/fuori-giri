// Cose vive e arredi di ogni luogo, aggiunti sopra la geometria esportata da Blender.
import * as T from 'three';
import { Gigante } from './gigante.js';
import { tendi, guarda, pugno } from './corpo.js';
const lim = (v, a, b) => Math.min(b, Math.max(a, v)), mix = (a, b, t) => a + (b - a) * t, rnd = (a, b) => a + Math.random() * (b - a), GIU = new T.Vector3(0, -1, 0);
const luce = (scena, p, c, k, d = 14) => { const l = new T.PointLight(c, k, d, 2); l.position.copy(p); scena.add(l); return l; };
export function tela(w, h) { const c = document.createElement('canvas'); c.width = w; c.height = h; const t = new T.CanvasTexture(c); t.colorSpace = T.SRGBColorSpace; t.anisotropy = 4; return { x: c.getContext('2d'), t, w, h }; }
// Schermata di diagnosi: traccia del motore con i tre colpi
export function schermata(q, t, stato = 0) {
  const { x, w, h } = q; x.fillStyle = '#071018'; x.fillRect(0, 0, w, h); x.fillStyle = '#12303c'; for (let i = 1; i < 10; i++) x.fillRect(i * w / 10, h * .2, 1, h * .55); for (let i = 0; i < 6; i++) x.fillRect(0, h * (.2 + i * .11), w, 1);
  x.font = `600 ${h * .10}px "Barlow Condensed",sans-serif`; x.fillStyle = '#cfe6ee'; x.fillText('Diagnosi motore', w * .04, h * .13); x.textAlign = 'right'; x.fillStyle = '#ffb357'; x.fillText('Rumore anomalo', w * .96, h * .13); x.textAlign = 'left';
  x.strokeStyle = '#48d6c4'; x.lineWidth = h * .012; x.beginPath(); for (let i = 0; i <= w; i += 3) { const s = i / w * 5 + t * 1.2, f = s % 5, b = [1, 1.35, 1.7].reduce((a, c) => a + Math.exp(-(((f - c) * 26) ** 2)) * Math.cos((f - c) * 90), 0), y = h * (.48 - b * .22 - Math.sin(s * 22) * .012 - Math.sin(s * 57) * .008); i ? x.lineTo(i, y) : x.moveTo(i, y); } x.stroke();
  x.fillStyle = '#8fb3bd'; x.font = `500 ${h * .075}px "Barlow Condensed",sans-serif`; x.fillText('Giri 0', w * .04, h * .9); x.fillText('Fase cinghia: fuori tolleranza', w * .24, h * .9); q.t.needsUpdate = true;
}
const officina = async (g, { metti, scena, mats }) => {
  if (g.id === 'a1') {
    const c = await g.veicolo('coupe', 0xb9bec4, false); metti(c, 9.75, 0, 1.78, 0); const s = g.D.schermo, q = tela(512, 368), m = new T.Mesh(new T.PlaneGeometry(.30, .215), new T.MeshBasicMaterial({ map: q.t, toneMapped: false, color: 0xb8c4c8 }));
    const a = s[3] * Math.PI / 180, e = -s[4] * Math.PI / 180, n = new T.Vector3(Math.cos(a) * Math.cos(e), Math.sin(e), -Math.sin(a) * Math.cos(e)); m.position.copy(g.B(s[0], s[1], s[2])).addScaledVector(n, .006); m.lookAt(m.position.clone().add(n)); scena.add(m); schermata(q, 0); g.dati.schermo = q;
  }
};
export const mondo = {
  a1: officina, b1: officina,
  async c1(g) { // anello di stato su ogni punteria
    g.dati.anelli = []; for (let i = 0; g.dyn['mob_' + i]; i++) { const z = g.D.zone.find(q => q.length === 5 && q[4] === i), m = new T.MeshStandardMaterial({ color: 0x101010, emissive: 0x30ff90, emissiveIntensity: 1 }), o = new T.Mesh(new T.TorusGeometry(z[2] - .10, .035, 8, 64).rotateX(Math.PI / 2), m); g.dyn['mob_' + i].updateMatrixWorld(true); g.scena().add(o); o.position.copy(g.B(z[0], z[1], .04)); g.dati.anelli.push({ o, m, i, p: 0 }); }
    g.dati.olii = g.D.guasti.map(p => { const o = new T.Mesh(new T.CircleGeometry(1.5, 40).rotateX(-Math.PI / 2), g.mats.olio); o.position.copy(g.B(p[0], p[1] - Math.sign(p[1]) * 1.1, .015)); o.scale.setScalar(.01); g.scena().add(o); return o; });
  },
  async a6(g, { scena, mats }) { // la citta spenta: impulsi sulle piste, tre quartieri
    const P = g.D.piste.map(p => { const c = new T.CurvePath(); for (let i = 1; i < p.length; i++) c.add(new T.LineCurve3(g.B(...p[i - 1], .09), g.B(...p[i], .09))); return c; }), im = new T.InstancedMesh(new T.BoxGeometry(.55, .05, .16), new T.MeshBasicMaterial({ color: new T.Color(.5, 1.5, 3.2) }), 36); im.frustumCulled = false; scena.add(im); g.dati.impulsi = { P, im, v: .35 };
    const q = tela(640, 384), s = new T.Mesh(new T.PlaneGeometry(5, 3), new T.MeshBasicMaterial({ map: q.t, color: 0x000000 })); s.position.copy(g.B(22.23, 7.6, 2.4)); s.rotation.y = -Math.PI / 2; scena.add(s); schermata(q, 0);
    const faro = new T.SpotLight(0xfff0d0, 0, 40, .5, .7, 1.6); faro.position.copy(g.B(-11.6, 8.7, 4.2)); faro.target.position.copy(g.B(-22, 14, 1)); scena.add(faro, faro.target); const lente = new T.Mesh(new T.CircleGeometry(2.4, 48), new T.MeshBasicMaterial({ color: 0x080808 })); lente.position.copy(g.B(-11.35, 8.5, 3.6)); lente.lookAt(g.B(-14.85, 11, 13.6)); scena.add(lente);
    g.dati.quartieri = { faro, lente, q, s, radio: luce(scena, g.B(10.5, -11, 3), 0xffa040, 0), centr: luce(scena, g.B(20.5, 7.6, 3), 0x60b0ff, 0), k: [0, 0, 0] };
  },
  async c3(g, { metti, scena, mats }) { // gli ultimi ventisette minuti di Vera: cinque quadri lungo la strada
    const F = g.fantasma, ore = ['22:40', '22:52', '22:58', '23:05', '23:07'], X = g.D.echi, L = g.dati.quadri = []; const pers = async (n, posa) => F(await g.persona(n, posa)), berl = async c => F(await g.veicolo('auto', 0x22242a, false), c);
    const [v1, v2, v3, v4, el, b1, b2, b4, b5] = await Promise.all([pers('sara', 'passo'), pers('sara', 'cofano'), pers('sara', 'tocca'), pers('sara', 'guida'), pers('elia', 'fermo'), berl(), berl(), berl(), berl(0xe06a5f)]);
    const ogg = async n => { const o = await g.oggetto(n); o.traverse(q => { if (q.isMesh) q.castShadow = true; }); return o; }, [tel, lamp, bar, tan, seg, lu, sg, bid] = await Promise.all(['korean', 'street_lamp', 'concrete', 'plastic', 'wetfloor', 'desk_lamp', 'metal_stool', 'barrel'].map(ogg)), cl = o => o.clone();
    X.forEach((p, i) => { const q = tela(512, 192); q.x.font = '700 190px "Barlow Condensed",sans-serif'; q.x.textAlign = 'center'; q.x.fillStyle = '#e8edf2'; q.x.fillText(ore[i], 256, 165); const m = new T.Mesh(new T.PlaneGeometry(3.6, 1.35), new T.MeshBasicMaterial({ map: q.t, transparent: true, opacity: .62, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -4 })); m.rotation.set(-Math.PI / 2, 0, -Math.PI / 2); m.position.copy(g.B(p[0] - 3.2, p[1], .03)); scena.add(m); });
    const lamp_ = (x, y, giro, c = 0xffc070) => { metti(cl(lamp), x, y, 0, giro, 1.35); luce(scena, g.B(x, y * .86, 4.6), c, 60, 18); };
    // 1. Il distributore
    lamp_(-46, 8.9, 90); metti(bid, -42.2, 8.4, 0, 0); metti(cl(bid), -41.4, 8.8, 0, 40); metti(tan, -43.0, 7.6, 0, 20); metti(b1, -45.5, 8.7, 0, 0); metti(v1, -43.4, 7.3, 0, 200); L.push({ x: X[0], o: [b1, v1] });
    // 2. Si ferma ad ascoltare
    metti(b2, -20, 8.7, 0, 0); metti(v2, -23.1, 8.7, 0, 0); L.push({ x: X[1], o: [b2, v2] });
    // 3. La cabina, e dall'altra parte del filo Elia che non risponde
    const cab = new T.Group(), vet = new T.Mesh(new T.BoxGeometry(1.1, 2.3, 1.1), mats.vetro_chiaro); vet.position.y = 1.15; for (const [a, b] of [[-1, -1], [-1, 1], [1, -1], [1, 1]]) { const m = new T.Mesh(new T.BoxGeometry(.06, 2.4, .06), mats.rosso); m.position.set(a * .55, 1.2, b * .55); cab.add(m); } { const m = new T.Mesh(new T.BoxGeometry(1.25, .12, 1.25), mats.rosso); m.position.y = 2.42; cab.add(m, vet); } metti(cab, 1, -8.4, 0); tel.position.set(-.32, 1.05, 0); tel.rotation.y = Math.PI / 2; cab.add(tel); luce(scena, g.B(1, -8.0, 2.1), 0xbfe0ff, 16, 9); metti(v3, 1.1, -8.4, 0, 180);
    metti(sg, 6.6, -8.2, 0, 0); metti(lu, 7.4, -8.6, .8, 60, 1); metti(el, 5.9, -8.4, 0, 60); luce(scena, g.B(6.6, -8, 1.7), 0xffb060, 9, 6); L.push({ x: X[2], o: [v3, el] });
    // 4. In discesa, a motore spento: la scia di freno e Vera alle prese col volante
    metti(b4, 26, 8.4, 0, 24); metti(v4, 25.6, 8.0, -.32, 24 + 180, .9); for (const s of [-.75, .75]) { const n = 26, a = new Float32Array(n * 6), I = []; for (let i = 0; i < n; i++) { const u = i / (n - 1), x = 44 - u * 18, y = 5.0 + 3.2 * u * u + s; a.set([x, .035, -(y - .11), x, .035, -(y + .11)], i * 6); if (i) I.push(i * 2 - 2, i * 2, i * 2 - 1, i * 2 - 1, i * 2, i * 2 + 1, i * 2 - 2, i * 2 - 1, i * 2, i * 2 - 1, i * 2 + 1, i * 2); } const k = new T.BufferGeometry(); k.setAttribute('position', new T.BufferAttribute(a, 3)); k.setIndex(I); scena.add(new T.Mesh(k, new T.MeshBasicMaterial({ color: 0, transparent: true, opacity: .55, depthWrite: false }))); } L.push({ x: X[3], o: [b4, v4] });
    // 5. Il guardrail aperto
    metti(b5, 43, 9.6, -.45, 70); for (const [x, y, r] of [[38.6, 7.4, 20], [46.8, 7.8, -35]]) metti(cl(bar), x, y, 0, r, 1.1); metti(seg, 39.8, 5.8, 0, 30, 1.3); lamp_(47.5, 9.4, 90, 0xff9060); g.dati.quattro = luce(scena, g.B(43, 7.6, 1), 0xff7a10, 0, 14); L.push({ x: X[4], o: [b5] });
    // Traffico di quella notte: ogni veicolo diverso
    const tipi = [['coupe', 0x8c1f1a, 70, 0], ['berlina', 0xc9ccd0, 30, 4.2], ['cabrio', 0x2f5d50, 55, -4.2], ['auto', 0x5b6066, -5, 0], ['cabrio', 0xc9a227, 95, 4.2], ['berlina', 0x1d3557, 115, -4.2], ['coupe', 0x12333a, 135, 0], ['berlina', 0x5c1a1a, 160, 4.2]], bb = new T.Box3(); g.dati.auto = [];
    for (const [n, c, x, y] of tipi) { const o = await g.veicolo(n, c, true); scena.add(o); o.updateMatrixWorld(true); bb.setFromObject(o); const i = g.dati.auto.length, l = new T.PointLight(0xffe2b0, i < 5 ? 24 : 0, 16, 2); l.position.set(bb.min.x - .8, .8, 0); o.add(l); g.dati.auto.push({ o, x, y, v: 12.5 + i % 3 * 1.5, a: -bb.min.x + .5, d: bb.max.x + .5, w: Math.min(.96, (bb.max.z - bb.min.z) / 2) + .3 }); }
    // Le corsie hanno la stessa velocita: nessuno attraversa chi ha davanti
    for (const q of g.dati.auto) q.v = q.y === 0 ? 14.5 : q.y > 0 ? 13 : 12.4;
    g.dyn.auto.position.set(g.D.auto[0], 0, -g.D.auto[1]); g.dyn.auto.rotation.y = .5;
  },
  async d4(g, { metti }) {
    const o = metti(await g.persona('elia', 'banco'), 3.6, 36, -53, -90, 50), W = g.D.lavoro, B = g.B;
    g.dati.giganti = [new Gigante(g, { nome: 'ELIA, ALLORA', o, posa: g.pose.banco, bustoBase: 20, chinoBase: .10, largo: 16, segue: .55, max: 22,
      frasi: { nota: ['Mh? Un insetto?', 'Si è mosso qualcosa.', 'Eh? E tu cosa sei?'], niente: ['Niente. Sono stanco.', 'Un’ombra.', 'Mah. Avrò visto male.'], prende: ['Vieni qui.', 'Fermo, fermo…', 'Eccolo.'], perso: ['Dov’è finito?', 'Sparito.', 'Lasciamo perdere. Ho da finire.'], preso: ['Preso.'], morte: 'Ti ha preso per un insetto. Quando si china, corri dentro un tubo con gli anelli blu.' },
      lavoro(s, dt, su) { const at = g.dyn.attrezzo, q = g.t * 1.15 % 5.2, a = Math.PI + (q < 4.4 ? -.30 + .55 * (.5 - .5 * Math.cos(q / 4.4 * Math.PI * 4)) : -.30); if (!su && g.stato !== 'pausa' && Math.floor(g.t * .52) !== s.cr) { s.cr = Math.floor(g.t * .52); g.suono.cricco?.(); } if (at) at.rotation.y = su ? (at.rotation.y || a) : a; const f = at?.rotation.y ?? a, p = (r, h) => B(W[0] + r * Math.cos(f), W[1] + r * Math.sin(f), h);
        const dita = new T.Vector3(.25, -.5, 1), poi = (v, h) => v.add(new T.Vector3(0, h, -4)); return { guarda: su ? B(Math.sin(g.t * .4) * 18, -2, 1) : B(W[0], W[1], 3), posa: { ...pugno('R', .75), ...pugno('L', .35) }, R: { p: poi(p(9.6, 3.4), 2.4), dita, svelto: 20 }, L: { p: poi(B(W[0] + 5.6, W[1] + 1.4, 3), 2.6), dita: new T.Vector3(-.2, -.5, 1) } }; } })];
  },
  async c4(g, { metti, scena }) {
    const [b, s] = await Promise.all([g.persona('bruno', 'guida'), g.persona('sara', 'seduta')]), com = { bustoBase: 0, max: 17, alza: .9 }; metti(b, -38.5, 17, -48.5, 0, 41); metti(s, -38.5, -17, -46.5, 0, 41); const giro = f => (q, dt, su) => ({ guarda: su ? g.B(0, q.o === b ? 8 : -8, 1) : g.B(30, (q.o === b ? 12 : -14) + Math.sin(g.t * f) * 9, 10), posa: { bacino: [[1, 0, 0, Math.sin(g.t * f * 2) * 1.5]] } });
    g.dati.giganti = [new Gigante(g, { nome: 'BRUNO', o: b, posa: g.pose.guida, lato: (x, y) => y > -1, lavoro: giro(.31), ...com, frasi: { nota: ['C’è un moscerino sul cruscotto?', 'Eccolo di nuovo.', 'Che cos’è quella cosa?'], niente: ['No, era sporco.', 'Se n’è andato.'], prende: ['Aspetta che lo prendo.', 'Sta’ fermo…', 'Vieni qua, piccolo.'], perso: ['Dove si è infilato?', 'Perso. Riapparirà.'], preso: ['Preso!'], morte: 'Bruno ti ha preso per un moscerino. Quando si sporge, infilati in un tubo con gli anelli blu.' } }),
      new Gigante(g, { nome: 'SARA', o: s, posa: g.pose.seduta, lato: (x, y) => y <= -1, lavoro: giro(.23), ...com, frasi: { nota: ['Bruno, c’è un insetto.', 'Si muove. Guarda.', 'Aspetta, c’è qualcosa.'], niente: ['No. Niente.', 'Forse era un riflesso.'], prende: ['Piano, non voglio schiacciarlo.', 'Lo porto fuori io.', 'Fermo, piccolino.'], perso: ['Era qui un secondo fa.', 'Non lo vedo più.'], preso: ['Ce l’ho.'], morte: 'Sara ti ha preso per un insetto. Quando si sporge, infilati in un tubo con gli anelli blu.' } })];
    const c = tela(1024, 256), m = new T.Mesh(new T.PlaneGeometry(9, 2.25), new T.MeshBasicMaterial({ map: c.t, transparent: true, depthWrite: false, color: 0xbfd8ff })); m.rotation.y = -Math.PI / 2; m.position.copy(g.B(12.7, -8, 2.7)); scena.add(m); g.dati.tela = [c.x.canvas, c.t];
  },
  async a8(g, { metti }) { // chi c'era quella sera
    const e = g.fantasma(await g.persona('elia', 'banco'), 0xe0a860), v = g.fantasma(await g.persona('sara', 'fermo')); metti(e, 0, 5.4, 0, -90, 1.5); metti(v, -2.5, -5.6, 0, 70, 1.5); e.userData.velo(0); v.userData.velo(0); Object.assign(g.dati, { allora: e, vera: v, ang: 0 }); g.dyn.chiave.rotation.y = Math.PI;
    await g.creaBattito(); g.dati.alleata = g.battitoGruppo();
  },
};
// Vera, fatta d'olio, spinge la chiave accanto a Elia
export function spinge(g, dt, a, r) {
  const o = g.dati.alleata, u = o.userData, p = u.p, os = p.userData.ossa, K = u.K, t = new T.Vector3(-Math.sin(a), 0, -Math.cos(a)), m = g.B(r * Math.cos(a), r * Math.sin(a), 1.15); o.visible = true; u.app = Math.min(1, (u.app || 0) + dt * .5);
  o.position.copy(m).addScaledVector(t, -.36 * K); o.position.y = os.bacino.pos.y * K - .15 - (1 - u.app) * 3.6; o.rotation.y = Math.atan2(-t.z, t.x); const w = Math.sin(g.t * 1.4) * 2; p.userData.posa({ ...g.pose.fermo, busto: [[0, 1, 0, 40 + w]], testa: [[0, 1, 0, -26]], coscia_L: [[0, 1, 0, -30]], gamba_L: [[0, 1, 0, 34]], coscia_R: [[0, 1, 0, 22]], gamba_R: [[0, 1, 0, 14]], ...pugno('L', .5), ...pugno('R', .5) }); o.updateMatrixWorld(true);
  const rad = new T.Vector3(Math.cos(a), 0, -Math.sin(a)); for (const [l, s] of [['L', -1], ['R', 1]]) { const q = m.clone().addScaledVector(rad, s * .32 * -1 * (new T.Vector3().crossVectors(t, new T.Vector3(0, 1, 0)).dot(rad) > 0 ? -1 : 1)).addScaledVector(t, -.22); q.y += .25; tendi(p, l, q, { dita: t.clone().setY(-.25), palmo: GIU }); }
  const e = g.t % 1.6, k = [0, .28, .56].reduce((n, c) => Math.max(n, Math.exp(-(((e - c) * 9) ** 2))), 0); u.n.material.emissiveIntensity = (1 + k * 2.6) * (u.cuore ?? 1); u.l.intensity = (18 + k * 46) * (u.cuore ?? 1); u.n.getWorldPosition(u.cp.value); u.ck.value = u.n.material.emissiveIntensity * .55; guarda(p, m.clone().addScaledVector(t, 2), .8);
}
