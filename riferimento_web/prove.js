// Le tre prove di riparazione. Nessun disegno qui: solo regole, cosi si possono provare da sole.
const LETTERE = ['KeyW', 'KeyA', 'KeyS', 'KeyD'];
export class Prova {
  constructor(tipo, p, k, suono) { Object.assign(this, { tipo, k, s: suono, colpi: p.colpi || 3, dura: p.dura || 3.2, vel: p.vel || .62, ago: 0, fase: 0, fatto: 0, t: 0, n: 0, i: 0, z: .4, w: p.zona || .20, tasti: [], ferma: 0, dentro: -9, esito: '', eT: 0 }); this.nuovo(); if (tipo === 'coppia') { this.w = p.zona || .26; this.ago = .1; } }
  nuovo() {
    if (this.tipo === 'tempo') { let z, n = 0; do z = .08 + Math.random() * (.84 - this.w); while (Math.abs(z + this.w / 2 - this.ago) < .28 && ++n < 30); this.z = z; }
    if (this.tipo === 'sequenza') { this.i = 0; this.tasti = Array.from({ length: 4 + this.n }, () => LETTERE[Math.random() * 4 | 0]); }
  }
  in() { return this.ago >= this.z && this.ago <= this.z + this.w; }
  passo(dt, tieni) {
    this.t += dt; if ((this.eT -= dt) <= 0) this.esito = '';
    if (this.tipo === 'tempo') {
      if (this.ferma > 0) { if ((this.ferma -= dt) <= 0) { if (this.fatto >= 1) this.chiusa = 1; else if (this.preso) { this.nuovo(); if (this.in()) this.dentro = this.t; } this.preso = 0; } return; }
      // La lancetta avanza sempre dal punto in cui si trova: cambiare velocita non la fa saltare
      this.fase = (this.fase + dt * this.vel * (1 + this.n * .12)) % 2; this.ago = this.fase < 1 ? this.fase : 2 - this.fase; if (this.in()) this.dentro = this.t;
    }
    if (this.tipo === 'coppia') { this.z = .5 - this.w / 2 + Math.sin(this.t * .9) * .24; this.ago = Math.min(1, Math.max(0, this.ago + (tieni ? .62 : -.5) * dt)); const si = this.in(); this.fatto = Math.min(1, Math.max(0, this.fatto + (si ? 1 / this.dura : -.10) * dt)); if (si && (this.tic = (this.tic || 0) + dt) > .22) { this.tic = 0; this.s.attrezzo(); } }
  }
  finita() { return this.fatto >= 1 && (this.tipo !== 'tempo' || this.chiusa); }
  giusto() { this.n++; this.fatto = this.n / this.colpi; this.s.attrezzo(); this.esito = 'Preso'; this.eT = .9; if (this.tipo === 'tempo') { this.ferma = .38; this.preso = 1; } else if (this.fatto < 1) this.nuovo(); return 'giusto'; }
  premi(c) {
    if (this.tipo === 'tempo' && c === 'KeyE') {
      if (this.ferma > 0) return; // appena premuto: la lancetta mostra dov'era
      if (this.in() || this.t - this.dentro < .12) { this.ago = Math.min(this.z + this.w, Math.max(this.z, this.ago)); this.fase = this.fase < 1 ? this.ago : 2 - this.ago; return this.giusto(); }
      const va = this.fase < 1 ? 1 : -1; this.esito = (this.z + this.w / 2 - this.ago) * va > 0 ? 'Troppo presto' : 'Troppo tardi'; this.eT = 1.1; this.ferma = .5; this.s.toc(.5); return 'errore';
    }
    if (this.tipo === 'sequenza') { c = { ArrowUp: 'KeyW', ArrowLeft: 'KeyA', ArrowDown: 'KeyS', ArrowRight: 'KeyD' }[c] || c; if (!LETTERE.includes(c)) return; if (c !== this.tasti[this.i]) { this.i = 0; this.esito = 'Ricomincia la fila'; this.eT = 1; this.s.toc(.5); return 'errore'; } this.s.clic(); if (++this.i === this.tasti.length) return this.giusto(); }
  }
}
