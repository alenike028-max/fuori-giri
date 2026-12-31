// Corpi che si muovono davvero: braccia calcolate sul punto da raggiungere, testa che guarda.
import * as T from 'three';
const X = new T.Vector3(1, 0, 0), ID = new T.Quaternion(), V = () => new T.Vector3();
const PADRE = { busto: 'bacino', testa: 'busto' }; for (const l of ['L', 'R']) Object.assign(PADRE, { ['braccio_' + l]: 'busto', ['avambraccio_' + l]: 'braccio_' + l, ['mano_' + l]: 'avambraccio_' + l, ['dita_' + l]: 'mano_' + l, ['punte_' + l]: 'dita_' + l });
const base = (d, n) => { const c = V().crossVectors(d, n).normalize(), m = V().crossVectors(c, d).normalize(); return new T.Quaternion().setFromRotationMatrix(new T.Matrix4().makeBasis(d, m, c)); };
export function ossatura(p) { const os = {}; p.traverse(b => { if (b.isBone) { const w = b.getWorldQuaternion(new T.Quaternion()), pq = b.parent.getWorldQuaternion(new T.Quaternion()).invert(); os[b.name] = { b, w, p: pq, wi: w.clone().invert(), pi: pq.clone().invert(), pos: b.getWorldPosition(V()) }; } }); return os; }
export function catena(os, n) { const s = os[n], c = PADRE[n]; if (!c || !os[c]) return { D: s.pi.clone().multiply(s.b.quaternion).multiply(s.wi), P: s.pos.clone() }; const k = catena(os, c); return { P: s.pos.clone().sub(os[c].pos).applyQuaternion(k.D).add(k.P), D: k.D.clone().multiply(s.pi).multiply(s.b.quaternion).multiply(s.wi) }; }
const mettiOsso = (os, n, D, Dp, k) => { const s = os[n], q = s.p.clone().multiply(Dp.clone().invert().multiply(D)).multiply(s.w); if (k >= 1) s.b.quaternion.copy(q); else s.b.quaternion.slerp(q, k); };
// t, dita e palmo sono nel mondo; restituisce di quanto manca il braccio per arrivare (metri della figura)
export function tendi(o, l, t, { dita, palmo, polo, k = 1 } = {}) {
  const os = o.userData.ossa, A = os['braccio_' + l], F = os['avambraccio_' + l], H = os['mano_' + l], Q = os['dita_' + l], s = l === 'L' ? 1 : -1; o.updateMatrixWorld(true);
  const qi = o.getWorldQuaternion(new T.Quaternion()).invert(), loc = v => v.clone().applyQuaternion(qi).normalize(), p = o.worldToLocal(t.clone()), { D: Dp } = catena(os, 'busto'), S = catena(os, 'braccio_' + l).P;
  const a = F.pos.distanceTo(A.pos), b = H.pos.distanceTo(F.pos), v = p.sub(S), d0 = v.length(), d = Math.min(.985 * (a + b), Math.max(.35 * (a + b), d0)), u = v.normalize(), q = (polo ? loc(polo) : new T.Vector3(-.35, -.8, -s * .55)).addScaledVector(u, 0); q.addScaledVector(u, -q.dot(u)).normalize();
  const c = Math.min(1, Math.max(-1, (a * a + d * d - b * b) / (2 * a * d))), go = S.clone().addScaledVector(u, a * c).addScaledVector(q, a * Math.sqrt(1 - c * c)), po = S.clone().addScaledVector(u, d), v0 = go.clone().sub(S).normalize(), v1 = po.clone().sub(go).normalize(), n = V().crossVectors(v0, v1); if (n.lengthSq() < 1e-6) n.set(0, 0, 1); n.normalize();
  const u0 = F.pos.clone().sub(A.pos).normalize(), u1 = H.pos.clone().sub(F.pos).normalize(), n0 = V().crossVectors(u0, X).normalize(), h0 = Q.pos.clone().sub(H.pos).normalize(), p0 = V().crossVectors(h0, X).normalize().multiplyScalar(s);
  const D0 = base(v0, n).multiply(base(u0, n0).invert()), D1 = base(v1, n).multiply(base(u1, n0).invert()); let D2 = D1.clone();
  if (dita) { D2 = base(loc(dita), loc(palmo || new T.Vector3(0, -1, 0))).multiply(base(h0, p0).invert()); const R = D2.clone().multiply(D1.clone().invert()), tw = new T.Quaternion(v1.x, v1.y, v1.z, 0); const pr = R.x * v1.x + R.y * v1.y + R.z * v1.z; tw.set(v1.x * pr, v1.y * pr, v1.z * pr, R.w).normalize(); if (tw.w < 0) tw.set(-tw.x, -tw.y, -tw.z, -tw.w); D1.premultiply(ID.clone().slerp(tw, .55)); }
  mettiOsso(os, 'braccio_' + l, D0, Dp, k); mettiOsso(os, 'avambraccio_' + l, D1, D0, k); mettiOsso(os, 'mano_' + l, D2, D1, k); return d0 - .97 * (a + b);
}
export function guarda(o, t, k = 1) {
  const os = o.userData.ossa; o.updateMatrixWorld(true); const { D: Dp } = catena(os, 'busto'), P = catena(os, 'testa').P, d = o.worldToLocal(t.clone()).sub(P).applyQuaternion(Dp.clone().invert()).normalize();
  const g = Math.max(-1.15, Math.min(1.15, Math.atan2(-d.z, d.x))), a = Math.max(-.95, Math.min(.6, Math.asin(d.y))); const q = new T.Quaternion().setFromAxisAngle(new T.Vector3(0, 1, 0), g * k).multiply(new T.Quaternion().setFromAxisAngle(new T.Vector3(0, 0, 1), a * k));
  const s = os.testa; s.b.quaternion.copy(s.p).multiply(q).multiply(s.w);
}
export const testaMondo = o => { o.updateMatrixWorld(true); return o.localToWorld(catena(o.userData.ossa, 'testa').P.add(new T.Vector3(.09, .13, 0))); };
export const pugno = (l, k) => { const s = l === 'L' ? -1 : 1; return { ['dita_' + l]: [[1, 0, 0, s * 78 * k]], ['punte_' + l]: [[1, 0, 0, s * 88 * k]] }; };
