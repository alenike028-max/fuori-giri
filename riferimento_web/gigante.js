// Chi lavora lassu: fa le sue cose, ti nota, si china a guardare, prova a prenderti con la mano. Nessun conto alla rovescia.
import * as T from 'three';
import { tendi, guarda, testaMondo, catena, pugno } from './corpo.js';
const mix = (a, b, t) => a + (b - a) * t, lim = (v, a, b) => Math.min(b, Math.max(a, v)), dolce = t => t * t * (3 - 2 * t), GIU = new T.Vector3(0, -1, 0);
export class Gigante {
  constructor(G, c) {
    Object.assign(this, { G, stato: 'lavora', t: 0, s: 0, chino: 0, calma: 5, ult: [0, 0], h: null, colpi: 0, noVisto: 0, l: 'R', giro: 0, sp: new T.Vector3(), man: { L: null, R: null }, alza: 1 }, c); this.casa = this.o.position.clone(); this.k = this.o.scale.x; this.testa = testaMondo(this.o);
    this.ombra = new T.Mesh(new T.CircleGeometry(3.4, 40).rotateX(-Math.PI / 2), new T.MeshBasicMaterial({ color: 0, transparent: true, opacity: 0, depthWrite: false })); G.scena().add(this.ombra);
  }
  va(s, voce) { this.stato = s; this.t = 0; if (voce && this.G.stato === 'gioco') { const f = this.frasi[voce]; this.G.voce(this.nome, f[(this.nf = (this.nf || 0) + 1) % f.length]); } }
  coperto(x, y, z) { // un oggetto tra i suoi occhi e te
    const a = this.testa.x - x, b = -this.testa.z - y, c = this.testa.y - z;
    return (this.G.D.coperture || []).some(q => { let i = 0, f = 1; for (const [p, d, lo, hi] of [[x, a, q[0], q[2]], [y, b, q[1], q[3]]]) { if (Math.abs(d) < 1e-6) { if (p < lo || p > hi) return false; continue; } const u = (lo - p) / d, w = (hi - p) / d; i = Math.max(i, Math.min(u, w)); f = Math.min(f, Math.max(u, w)); } return i <= f && i < 1 && z + i * c < q[4]; });
  }
  passo(dt) {
    const G = this.G, gioco = G.stato === 'gioco', { o, k } = this; this.t += dt; this.calma -= dt; const mio = !this.lato || this.lato(G.x, G.y);
    this.tana = (G.D.tane || []).some(q => G.x > q[0] && G.x < q[2] && G.y > q[1] && G.y < q[3]); this.visto = gioco && mio && !this.tana && !this.coperto(G.x, G.y, G.z + .7);
    if (this.visto && !(this.stato === 'caccia' && this.fase !== 'insegue')) this.ult = [G.x, G.y]; const su = this.stato === 'lavora' && (this.giro += dt) % 10 > 6.6; this.noVisto = this.visto ? 0 : this.noVisto + dt;
    const agita = G.prova || G.tenendo ? .085 : G.vel > .3 ? (G.corre ? .40 : .15) : -.12; if (gioco) this.s = lim(this.s + (this.visto && this.calma < 0 ? agita * (this.stato === 'lavora' ? (su ? 1.5 : .65) : 1.25) * this.alza : -.13) * dt, 0, 1);
    let guardaP = null, chino = this.chinoBase || 0, mano = null; const terra = (p, h) => G.B(p[0], p[1], h), posa = { ...this.posa };
    if (this.stato === 'lavora') { if (this.s > .42) this.va('sospetto', 'nota'); }
    if (this.stato === 'sospetto') { chino = .72; guardaP = terra(this.ult, .6); if (this.s >= .98) { this.va('caccia', 'prende'); this.fase = 'insegue'; this.ft = 0; this.colpi = 0; this.h = null; const d = this.versoDestra(this.ult); this.l = d > 0 ? 'R' : 'L'; } else if (this.s < .06 && this.t > 2.5) { this.va('lavora', 'niente'); this.calma = 3; } }
    if (this.stato === 'caccia') {
      chino = 1; const p = this.ult; this.h ||= [p[0] + (this.testa.x - p[0]) * .5, p[1] + (-this.testa.z - p[1]) * .5]; this.ft += dt; let z = 7.5, ap = .22; const dx = p[0] - this.h[0], dy = p[1] - this.h[1], d = Math.hypot(dx, dy);
      if (this.fase === 'insegue') { const v = Math.min(d, 4.9 * dt * (d > 7 ? 2 : 1)); if (d > .01) { this.h[0] += dx / d * v; this.h[1] += dy / d * v; } if (this.noVisto > .8) { z = 3.4 + Math.abs(Math.sin(this.t * 3.2)) * 2.2; ap = .4; } else if (d < 1.3 && this.ft > .9) { this.fase = 'mira'; this.ft = 0; } if (this.noVisto > 4.2) this.va('perde', 'perso'); }
      else if (this.fase === 'mira') { z = 7.5 + dolce(lim(this.ft / .6, 0, 1)) * 1.6; ap = .05; if (this.ft > .72) { this.fase = 'giu'; this.ft = 0; } }
      else if (this.fase === 'giu') { z = mix(9.1, 1.5, Math.pow(lim(this.ft / .2, 0, 1), 1.6)); if (this.ft > .2) { this.fase = 'su'; this.ft = 0; this.colpi++; G.suono.schiaffo(); G.scossa = .10; if (gioco && !this.tana && Math.hypot(G.x - this.h[0], G.y - this.h[1]) < 2.5) return this.prende(); } }
      else { z = this.ft < .45 ? 1.5 : mix(1.5, 7.5, dolce(lim((this.ft - .45) / .7, 0, 1))); ap = .55; if (this.ft > .25) G.scossa = 0; if (this.ft > 1.3) { this.fase = 'insegue'; this.ft = 0; if (this.colpi >= 4) this.va('perde', 'perso'); } }
      mano = { p: terra(this.h, z), ap }; guardaP = terra(this.noVisto > .8 ? this.h : p, .6); this.ombra.position.copy(terra(this.h, .1)); if (!mio && this.fase === 'insegue') { this.va('perde'); this.s = 0; }
    }
    this.ombra.material.opacity = mix(this.ombra.material.opacity, mano ? (this.fase === 'mira' || this.fase === 'giu' ? .5 : .24) : 0, Math.min(1, dt * 8));
    if (this.stato === 'perde') { chino = .5; this.s = Math.min(this.s, .3); guardaP = terra([this.ult[0] + Math.sin(this.t * 2) * 7, this.ult[1]], 1); if (this.t > 3) { this.va('lavora'); this.s = 0; this.calma = 6; G.scossa = 0; } }
    if (this.stato === 'preso') { chino = .35; const a = this.avanti(), m = this.testa.clone().addScaledVector(a, .30 * k).add(new T.Vector3(0, -.10 * k, 0)), u = dolce(lim(this.t / 1.5, 0, 1)); mano = { p: terra(this.h, 1.5).lerp(m, u), ap: .8, viso: u }; guardaP = mano.p; if (this.t > 2.7) { this.va('perde'); this.s = 0; this.h = null; G.stato = 'gioco'; G.muore(this.frasi.morte); } }
    // Corpo
    this.chino = mix(this.chino, chino, Math.min(1, dt * 2.2)); posa.busto = [[0, 1, 0, (this.bustoBase ?? 14) + this.chino * 34]]; const lav = this.stato === 'lavora' ? this.lavoro?.(this, dt, su) : null; Object.assign(posa, lav?.posa);
    if (mano) Object.assign(posa, pugno(this.l, mano.ap)); o.userData.posa(posa);
    const pt = guardaP ? this.ult : null, sx = pt ? lim((pt[0] - this.casa.x) * (this.segue ?? 1), -(this.largo ?? 0), this.largo ?? 0) : 0; let manca = V0.set(sx, 0, 0);
    const br = (l, m) => { // la mano segue con un po' di peso
      const c = this.man[l]; if (!m) { this.man[l] = null; return; } if (!c || c.p.distanceTo(m.p) > 60) this.man[l] = { p: m.p.clone(), k: 0 }; const q = this.man[l]; q.k = Math.min(1, q.k + dt * 1.6); q.p.lerp(m.p, Math.min(1, dt * (m.svelto || 14))); return q; };
    for (const l of ['L', 'R']) {
      const m = mano && l === this.l ? mano : lav?.[l], q = br(l, m); if (!q) continue; const S = o.localToWorld(catena(o.userData.ossa, 'braccio_' + l).P), av = q.p.clone().sub(S).setY(0).normalize(); let dita = m.dita, palmo = m.palmo || GIU, w = q.p.clone();
      if (!dita) { dita = av.clone().multiplyScalar(.85).addScaledVector(GIU, m.viso ? -.5 * m.viso : .42); w.addScaledVector(av, -.105 * k).y += .035 * k * (1 - (m.viso || 0)); }
      const d = tendi(o, l, w, { dita, palmo, k: dolce(q.k) }); if (d > 0) manca.addScaledVector(w.clone().sub(S).setY((w.y - S.y) * .5).normalize(), d * k * 1.02); else if (this.sp.lengthSq() > .1 && mano) manca.addScaledVector(this.sp, .97); if (mano && l === this.l) this.palmo = w.clone().addScaledVector(dita.clone().normalize(), .10 * k);
    }
    if (!mano) manca.y = 0; else if (manca.length() > (this.max || 24)) manca.setLength(this.max || 24); this.sp.lerp(manca, Math.min(1, dt * 3.2)); o.position.copy(this.casa).add(this.sp);
    this.sg = (this.sg || new T.Vector3().copy(this.testa).addScaledVector(this.avanti(), k)).lerp(guardaP || lav?.guarda || this.testa.clone().addScaledVector(this.avanti(), k), Math.min(1, dt * 5)); guarda(o, this.sg); this.testa = testaMondo(o);
  }
  avanti() { return new T.Vector3(1, 0, 0).applyQuaternion(this.o.quaternion); }
  versoDestra(p) { const a = this.avanti(), d = this.G.B(p[0], p[1], 0).sub(this.testa); return d.dot(new T.Vector3(-a.z, 0, a.x)); }
  prende() {
    const G = this.G; this.va('preso', 'preso'); G.chiudiProva(); G.stato = 'preso'; G.scossa = 0; const qa = G.cam.quaternion.clone();
    G.presa = () => { const u = dolce(lim(this.t / .5, 0, 1)), M = new T.Matrix4(); if (!this.palmo) return; const p = this.palmo.clone().addScaledVector(this.testa.clone().sub(this.palmo).normalize(), .045 * this.k); G.cam.position.lerp(p, u); M.lookAt(G.cam.position, this.testa, new T.Vector3(0, 1, 0)); G.cam.quaternion.copy(qa).slerp(new T.Quaternion().setFromRotationMatrix(M), dolce(lim(this.t / 1.3, 0, 1))); };
  }
}
const V0 = new T.Vector3();
