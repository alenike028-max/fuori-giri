import * as T from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { EffectComposer } from 'three/addons/postprocessing/EffectComposer.js';
import { RenderPass } from 'three/addons/postprocessing/RenderPass.js';
import { UnrealBloomPass } from 'three/addons/postprocessing/UnrealBloomPass.js';
import { OutputPass } from 'three/addons/postprocessing/OutputPass.js';
import { ShaderPass } from 'three/addons/postprocessing/ShaderPass.js';
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js';
import { clone as copiaPersona } from 'three/addons/utils/SkeletonUtils.js';
import { Suono } from './suono.js';
import { capitoli, ORDINE } from './capitoli.js';
import { Prova } from './prove.js';
import { ossatura, tendi, guarda, pugno } from './corpo.js';
import { mondo, schermata } from './mondo.js';
import { RICORDI, TOTALE, SERVONO } from './ricordi.js';

const $ = id => document.getElementById(id);
const B = (x, y, z) => new T.Vector3(x, z, -y);          // Blender (Z in alto) -> three
const lim = (v, a, b) => Math.min(b, Math.max(a, v)), mix = (a, b, t) => a + (b - a) * t;
const dolce = t => t * t * (3 - 2 * t), rnd = (a, b) => a + Math.random() * (b - a);

const mostra = id => document.querySelectorAll('.schermo').forEach(e => e.classList.toggle('on', e.id === id));

// ---------- opzioni e salvataggio ----------
const leggi = (k, d) => { try { return JSON.parse(localStorage.getItem(k)) ?? d; } catch { return d; } };
const scrivi = (k, v) => { try { localStorage.setItem(k, JSON.stringify(v)); } catch { /* memoria non disponibile */ } };
const opz = Object.assign({ volume: .8, mouse: 1, qualita: 'alta', scosse: true, luce: 1, semplici: false }, leggi('fg_opzioni', {}));

// ---------- motore grafico ----------
const render = new T.WebGLRenderer({ antialias: false, powerPreference: 'high-performance' });
render.toneMapping = T.AgXToneMapping; render.shadowMap.enabled = true; render.shadowMap.type = T.PCFShadowMap;
$('scena').appendChild(render.domElement);
const cam = new T.PerspectiveCamera(72, 1, .05, 260); cam.rotation.order = 'YXZ';
let scena = new T.Scene(), scala = 1;
const rt = new T.WebGLRenderTarget(8, 8, { type: T.HalfFloatType, samples: 4 });
const comp = new EffectComposer(render, rt), passo = new RenderPass(scena, cam), bloom = new UnrealBloomPass(new T.Vector2(8, 8), .16, .55, 1.15);
const rifinitura = new ShaderPass({
  uniforms: { tDiffuse: { value: null }, t: { value: 0 }, bordo: { value: 1 }, caldo: { value: 0 }, ab: { value: .0012 }, om: { value: new T.Vector3() }, lu: { value: new T.Vector3(1, 1, 1) } },
  vertexShader: 'varying vec2 v; void main(){ v=uv; gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.); }',
  fragmentShader: `uniform sampler2D tDiffuse; uniform float t,bordo,caldo,ab; uniform vec3 om,lu; varying vec2 v;
  float h(vec2 p){ return fract(sin(dot(p,vec2(12.98,78.23)))*43758.5); }
  void main(){ vec2 d=v-.5; float r=dot(d,d); vec3 c=vec3(texture2D(tDiffuse,v+d*r*ab*9.).r, texture2D(tDiffuse,v).g, texture2D(tDiffuse,v-d*r*ab*9.).b);
  float L=dot(c,vec3(.3,.59,.11)); c=mix(vec3(L),c,1.22); c+=om*(1.-smoothstep(0.,.42,L)); c*=mix(vec3(1.),lu,smoothstep(.12,.8,L)); c=mix(c,smoothstep(0.,1.,c),.62); c*=1.-bordo*smoothstep(.12,.62,r)*.85; c+=vec3(.9,.16,.03)*caldo*smoothstep(.06,.5,r);
  c+=(h(v*900.+fract(t))-.5)*.022; gl_FragColor=vec4(c,1.); }` });
comp.addPass(passo); comp.addPass(bloom); comp.addPass(new OutputPass()); comp.addPass(rifinitura);
function misura() {
  const w = innerWidth, h = innerHeight, q = { ultra: 2, alta: 1.5, media: 1, bassa: .7 }[opz.qualita] * scala;
  render.setPixelRatio(Math.min(devicePixelRatio, 1.5) >= 1 ? Math.min(q, devicePixelRatio * 1.0 || 1) : q); render.setSize(w, h);
  comp.setPixelRatio(render.getPixelRatio()); comp.setSize(w, h); cam.aspect = w / h; inquadra();
  bloom.enabled = opz.qualita !== 'bassa';
}
addEventListener('resize', misura);

// ---------- nebbia che scorre a terra, liquidi e colori ----------
const ARIA = { nT: { value: 0 }, nB: { value: 0 }, nQ: { value: .5 }, nH: { value: .9 }, nC: { value: new T.Color() }, nP: { value: new T.Vector3() }, nV: { value: 0 }, nS: { value: 1 }, nF: { value: [0, 1, 2].map(() => new T.Vector4()) }, nD: { value: [0, 1, 2].map(() => new T.Vector3()) }, nW: { value: Array.from({ length: 26 }, () => new T.Vector3(0, 0, -99)) } };
// Dove c'è la bocca di un condotto la parete si apre davvero
T.ShaderChunk.clipping_planes_fragment += '\n#ifdef USE_FOG\n for(int i=0;i<3;i++) if(nF[i].w>0.){ vec3 q=vFogW-nF[i].xyz; float s=dot(q,nD[i]); if(s>-.6&&s<8.9&&length(q-nD[i]*s)<nF[i].w-.07) discard; }\n#endif';
T.Material.prototype.onBeforeCompile = function (s) { Object.assign(s.uniforms, ARIA); };
// Luci morbide: la forza non esplode a pochi centimetri dalla lampada
T.ShaderChunk.lights_pars_begin = T.ShaderChunk.lights_pars_begin.replace('float getDistanceAttenuation(', 'uniform float nS;\nfloat getDistanceAttenuation(').replace('1.0 / max( pow( lightDistance, decayExponent ), 0.01 )', '1.0 / ( pow( lightDistance, decayExponent ) + nS )');
T.ShaderChunk.fog_pars_vertex = '#ifdef USE_FOG\n varying float vFogDepth; varying vec3 vFogW;\n#endif';
T.ShaderChunk.fog_vertex = '#ifdef USE_FOG\n vFogDepth=-mvPosition.z; vec4 fogQ=vec4(transformed,1.);\n#ifdef USE_INSTANCING\n fogQ=instanceMatrix*fogQ;\n#endif\n vFogW=(modelMatrix*fogQ).xyz;\n#endif';
T.ShaderLib.sprite.vertexShader = T.ShaderLib.sprite.vertexShader.replace('#include <fog_vertex>', '#ifdef USE_FOG\n vFogDepth=-mvPosition.z; vFogW=modelMatrix[3].xyz;\n#endif');
const RUMORE = `float hN(vec2 p){ p=fract(p*vec2(123.34,456.21)); p+=dot(p,p+45.32); return fract(p.x*p.y); }
float vN(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f); return mix(mix(hN(i),hN(i+vec2(1,0)),f.x),mix(hN(i+vec2(0,1)),hN(i+vec2(1,1)),f.x),f.y); }`;
T.ShaderChunk.fog_pars_fragment = `#ifdef USE_FOG
 uniform vec3 fogColor; varying float vFogDepth; varying vec3 vFogW; uniform float fogDensity; uniform float nT,nB,nQ,nH,nV; uniform vec3 nC,nP; uniform vec4 nF[3]; uniform vec3 nD[3];
 ${RUMORE}
#endif`;
T.ShaderChunk.fog_fragment = `#ifdef USE_FOG
 float fogFactor=1.-exp(-fogDensity*fogDensity*vFogDepth*vFogDepth);
 float nh=max(vFogW.y-nB,0.); vec2 nq=vFogW.xz*.16+vec2(nT*.05,nT*.02);
 float nn=vN(nq)*.55+vN(nq*2.3-nT*.06)*.3+vN(nq*5.1+nT*.09)*.15;
 float banco=nQ*exp(-nh*nH*(1.5-nn))*smoothstep(.18,.85,nn)*(1.-exp(-vFogDepth*.11));
 gl_FragColor.rgb=mix(mix(gl_FragColor.rgb,fogColor,fogFactor),nC,clamp(banco,0.,.82));
#endif`;
// Onde vere: due mari che si incrociano, cerchi attorno al giocatore, colore proprio di ogni liquido
const LIQUIDI = {
  olio: { schiuma: '.20,.10,.035', base: 0x120903, onda: .5, passo: .75, lento: .35, extra: 'vec3 sotto=vec3(.30,.11,.02)*pow(1.-vis,3.)*.16; sotto+=vec3(.022,.007,.001)*cresta;' },
  acqua: { schiuma: '.46,.66,.58', base: 0x04332a, onda: 1., passo: 1.3, lento: 1., extra: 'vec2 cq=vFogW.xz*1.1; float ca=pow(1.-abs(vN(cq+nT*.35)-vN(cq*1.27-nT*.31)),14.); vec3 sotto=vec3(.008,.13,.085)*(.12+.45*cresta)+vec3(.10,.60,.40)*ca*.16*vis;' },
  benzina: { schiuma: '.34,.36,.44', base: 0x0d0a16, onda: .7, passo: 1.0, lento: .7, extra: 'float film=vN(vFogW.xz*.35+vec2(nT*.03))*3.+vN(vFogW.xz*1.1-nT*.04)*1.2+(1.-vis)*2.2; vec3 sotto=(.5+.5*cos(6.283*(film+vec3(0.,.33,.67))))*(.008+.06*pow(1.-vis,2.5))*smoothstep(.42,.85,vN(vFogW.xz*.22+7.));' },
};
function liquido(n) {
  const q = LIQUIDI[n], m = new T.MeshPhysicalMaterial({ color: q.base, roughness: .24, metalness: 0, clearcoat: .7, clearcoatRoughness: .20, side: T.DoubleSide, envMapIntensity: .55 }); m.name = n;
  m.onBeforeCompile = s => { Object.assign(s.uniforms, ARIA);
    s.fragmentShader = s.fragmentShader.replace('#include <clipping_planes_fragment>', '').replace('#include <common>', '#include <common>\nuniform vec3 nW[26];').replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
 float cresta=0.,vis=1.,schiuma=0.; vec3 sottoL=vec3(0.);
 { vec3 wn=normalize((vec4(normal,0.)*viewMatrix).xyz); if(abs(wn.y)>.6){ vec2 w=vFogW.xz; float tt=nT*${q.lento.toFixed(2)}; vec2 g=vec2(0.);
  for(int i=0;i<5;i++){ float k=${q.passo.toFixed(2)}*pow(1.55,float(i)),a=float(i)*2.4+.6; vec2 d=vec2(cos(a),sin(a)); float f=dot(w,d)*k+tt*sqrt(k)*2.+vN(w*k*.4+float(i))*3.; g+=d*cos(f)*.05; cresta+=sin(f)*.2; }
  float r=distance(w,nP.xz); float an=nV*exp(-r*.75); g+=normalize(w-nP.xz+.001)*cos(r*5.-nT*7.)*an*.16;
  if(r<34.) for(int i=0;i<26;i++){ int j=i==0?12:i==13?25:i-1; float e=nT-nW[i].z, e0=nT-nW[j].z; if(e<0.||e>5.||e0<e||e0-e>1.6) continue; vec2 a=nW[j].xy,ab=nW[i].xy-a; float q2=dot(ab,ab); if(q2<.0004) continue; float k=clamp(dot(w-a,ab)/q2,0.,1.); vec2 q=w-a-ab*k; float d=length(q); if(d>4.) continue; float t=mix(e0,e,k),R=.22+t*.52,f=exp(-t*.7);
   g+=q/(d+.02)*cos((d-R)*8.)*exp(-(d-R)*(d-R)*9.)*f*.55; schiuma=max(schiuma,exp(-d*d/(.04+t*.09))*exp(-t*.75)); }
  schiuma=clamp(schiuma,0.,1.)*smoothstep(.34,.78,vN(w*4.7+tt*.5)*.6+vN(w*11.-tt)*.4);
  g+=(vec2(vN(w*3.1+tt),vN(w*3.1-tt+9.))-.5)*.05; normal=normalize((viewMatrix*vec4(normalize(vec3(-g.x*${q.onda.toFixed(2)}*1.6,1.,-g.y*${q.onda.toFixed(2)}*1.6)),0.)).xyz); cresta=cresta*.5+.5;
  vis=abs(dot(normal,normalize(vViewPosition))); ${q.extra} sottoL=sotto; roughnessFactor=mix(roughnessFactor,.75,schiuma); diffuseColor.rgb=mix(diffuseColor.rgb,vec3(${q.schiuma}),schiuma*.8); } }`)
      .replace('#include <opaque_fragment>', 'outgoingLight=outgoingLight/(1.+max(max(outgoingLight.r,outgoingLight.g),outgoingLight.b)*.9);\n#include <opaque_fragment>').replace('#include <clearcoat_normal_fragment_begin>', 'vec3 clearcoatNormal=normal;').replace('#include <emissivemap_fragment>', '#include <emissivemap_fragment>\n totalEmissiveRadiance+=sottoL;'); };
  m.customProgramCacheKey = () => 'liquido_' + n; return m;
}
const sbuffo = (() => { const c = document.createElement('canvas'); c.width = c.height = 128; const x = c.getContext('2d'); for (let i = 0; i < 40; i++) { const a = Math.random() * 6.28, r = Math.random() * 34, R0 = 14 + Math.random() * 20, X = 64 + Math.cos(a) * r, Y = 64 + Math.sin(a) * r, g = x.createRadialGradient(X, Y, 0, X, Y, R0); g.addColorStop(0, 'rgba(255,255,255,.10)'); g.addColorStop(1, 'rgba(255,255,255,0)'); x.fillStyle = g; x.fillRect(0, 0, 128, 128); } return new T.CanvasTexture(c); })();

// ---------- risorse incorporate ----------
const R = window.RISORSE;
async function apri(b64) {
  if (b64.startsWith('risorse/')) { const q = await fetch(b64); if (!q.ok) throw new Error(b64 + ' ' + q.status); return q.arrayBuffer(); }
  return Uint8Array.from(atob(b64), c => c.charCodeAt(0)).buffer;
}
const TINTE = { luce_ambra: [0xff7a2a, 1.7], luce_blu: [0x4a7dff, 1.6], luce_rossa: [0xff2a1c, 1.6], luce_bianca: [0xdfe6ff, 2.2], luce_verde: [0x3dff9e, 1.2], luce_calda: [0xffc27a, 2.0] };
const LISCI = { olio: [0x0a0603, .07, 0], acqua: [0x0a4a3c, .08, .1], vetro: [0x0a0d10, .24, .1], segno: [0xf0a810, .5, 0], stoffa: [0x223a60, .9, 0], stoffa_rossa: [0x7a1c1c, .92, 0], stoffa_blu: [0x24405e, .92, 0], benzina: [0x0c0710, .06, 0], vetro_chiaro: [0x223040, .05, .1], pelle: [0xb98468, .6, 0], nero: [0x060607, .8, 0], blu: [0x1d4076, .35, .1], schermo: [0x04070a, .16, 0] };
const mats = {}; let normaAcqua;
async function tex(n, srgb) {
  const i = new Image(); i.src = R.tex[n].startsWith('risorse/') ? R.tex[n] : 'data:image/jpeg;base64,' + R.tex[n]; await i.decode();
  const t = new T.Texture(i); t.wrapS = t.wrapT = T.RepeatWrapping; t.flipY = false; t.anisotropy = 8; if (srgb) t.colorSpace = T.SRGBColorSpace; t.needsUpdate = true; return t;
}
async function materiali() {
  const nomi = [...new Set(Object.keys(R.tex).map(k => k.slice(0, k.lastIndexOf('_'))))];
  await Promise.all(nomi.map(async n => {
    const [map, orm, nor] = await Promise.all([tex(n + '_colore', true), tex(n + '_orm'), tex(n + '_normale')]);
    mats[n] = new T.MeshStandardMaterial({ map, roughnessMap: orm, metalnessMap: orm, normalMap: nor, roughness: 1, metalness: 1, side: T.DoubleSide });
  }));
  normaAcqua = mats.onde.normalMap.clone(); normaAcqua.repeat.set(.6, .6); normaAcqua.needsUpdate = true;
  for (const [n, [c, f]] of Object.entries(TINTE)) mats[n] = new T.MeshStandardMaterial({ color: 0, emissive: c, emissiveIntensity: f });
  for (const [n, [c, r, m]] of Object.entries(LISCI)) mats[n] = new T.MeshStandardMaterial({ color: c, roughness: r, metalness: m, side: T.DoubleSide });
  Object.assign(mats.vetro_chiaro, { transparent: true, opacity: .16, depthWrite: false });
  for (const n of ['olio', 'acqua', 'benzina']) mats[n] = liquido(n);
  mats.condotto = mats.alluminio;
  { const v = mats.vernice; mats.vernice = new T.MeshPhysicalMaterial({ map: v.map, roughnessMap: v.roughnessMap, metalnessMap: v.metalnessMap, normalMap: v.normalMap, normalScale: new T.Vector2(.4, .4), roughness: 1, metalness: 1, clearcoat: 1, clearcoatRoughness: .08, side: T.DoubleSide }); }
}

// ---------- particelle e fasci ----------
const alone = (() => { const c = document.createElement('canvas'); c.width = c.height = 64; const x = c.getContext('2d'), g = x.createRadialGradient(32, 32, 0, 32, 32, 32); g.addColorStop(0, '#fff'); g.addColorStop(.3, '#fff8'); g.addColorStop(1, '#fff0'); x.fillStyle = g; x.fillRect(0, 0, 64, 64); return new T.CanvasTexture(c); })();
class Particelle {
  constructor(n, colore, misuraP, opaco, add = true) {
    this.p = new Float32Array(n * 3).fill(-999); this.v = new Float32Array(n * 3); this.i = 0; this.n = n;
    const g = new T.BufferGeometry(); g.setAttribute('position', new T.BufferAttribute(this.p, 3));
    this.o = new T.Points(g, new T.PointsMaterial({ map: alone, color: colore, size: misuraP, transparent: true, opacity: opaco, depthWrite: false, blending: add ? T.AdditiveBlending : T.NormalBlending })); this.o.frustumCulled = false; scena.add(this.o);
  }
  nasce(p, v) { const k = this.i++ % this.n * 3; p.toArray(this.p, k); v.toArray(this.v, k); }
  muove(dt, g = 0) { for (let k = 0; k < this.n * 3; k += 3) { this.v[k + 1] -= g * dt; for (let j = 0; j < 3; j++) this.p[k + j] += this.v[k + j] * dt; } this.o.geometry.attributes.position.needsUpdate = true; }
}
function fascio(l) {
  const a = B(...l.pos), b = B(...l.mira), L = Math.min(a.distanceTo(b) * .95, 16), r = Math.tan(Math.min(l.cono, 90) * Math.PI / 360) * L * .8;
  const g = new T.ConeGeometry(r, L, 40, 1, true); g.translate(0, -L / 2, 0);
  const m = new T.ShaderMaterial({ transparent: true, depthWrite: false, side: T.DoubleSide, blending: T.AdditiveBlending, uniforms: { c: { value: new T.Color(...l.colore) }, L: { value: L } },
    vertexShader: 'varying float k; varying vec3 n,e; uniform float L; void main(){ k=-position.y/L; vec4 p=modelViewMatrix*vec4(position,1.); n=normalMatrix*normal; e=-p.xyz; gl_Position=projectionMatrix*p; }',
    fragmentShader: 'varying float k; varying vec3 n,e; uniform vec3 c; void main(){ float f=pow(abs(dot(normalize(n),normalize(e))),2.2)*smoothstep(.6,3.,length(e)); gl_FragColor=vec4(c*f*pow(max(0.,1.-k),1.6)*smoothstep(0.,.05,k)*.045,1.); }' });
  const o = new T.Mesh(g, m); o.position.copy(a); o.quaternion.setFromUnitVectors(new T.Vector3(0, -1, 0), b.clone().sub(a).normalize()); return o;
}

// ---------- stato ----------
export const G = {
  stato: 'menu', id: null, D: null, dyn: {}, luci: [], t: 0, x: 0, y: 0, z: 0, vz: 0, yaw: 0, pitch: 0, occhi: 1.65, rollio: 0, scossa: 0, giri: 0, caldo: 0,
  spinta: [0, 0], pistone: 0, tasti: {}, torcia: true, tenendo: 0, passo: 0, fatti: [], ordine: null, blocca: false, aggrappato: false, checkpoint: null, dati: {},
  suono: new Suono(), B, rnd, lim, mix, dolce, T,
};
const S = G.suono; S.volume(opz.volume);
let nuvole = null, coda = [], battuta = null, segnali = [], polvere, vapore, scintille, pioggia, archi, battito, torcia, chiave, cinghia, granelli;

// ---------- testi ----------
G.dice = (...righe) => coda.push(...righe.map(r => typeof r === 'string' ? ['', r] : r));
function parla(dt) {
  if (battuta && (battuta.t -= dt) <= 0) { battuta = null; $('sub').className = ''; }
  if (!battuta && coda.length) {
    const [chi, testo, durata] = coda.shift(); battuta = { t: durata || 1.5 + testo.length * .052 };
    $('sub').innerHTML = ''; if (chi) { const b = document.createElement('b'); b.textContent = chi; b.dataset.chi = chi; $('sub').append(b); }
    $('sub').append(testo); $('sub').className = 'on' + (chi ? '' : ' nota');
  }
}
G.muto = () => { coda = []; if (battuta) battuta.t = 0; };
let obT = ''; const mostraObiettivo = t => { if (t !== obT && t) { $('ob').classList.remove('nuovo'); $('ob').offsetWidth; $('ob').classList.add('nuovo'); } obT = t || ''; if (t) { $('obC').textContent = capitoli[G.id]?.titolo || ''; $('obT').textContent = t; $('obE').textContent = G.extra || ''; } $('ob').classList.toggle('on', !!t); };
const tacche = () => { const n = G.fatti.length, e = $('obN'); e.hidden = n < 2; if (n < 2) return; if (e.children.length !== n) e.replaceChildren(...G.fatti.map(() => document.createElement('i'))); G.fatti.forEach((f, i) => e.children[i].className = f >= 1 ? 'si' : ''); };
// La freccia accanto all'obiettivo indica da che parte sta il punto più vicino
function bussola() { const p = G.pas, e = $('obF'); let m = null, d = 1e9; p?.punti.forEach((q, i) => { const k = Math.hypot(q[0] - G.x, q[1] - G.y); if (!(G.fatti[i] >= 1) && k < d) { d = k; m = q; } }); e.style.opacity = m && d > 3 ? 1 : .15; if (m) e.style.transform = `rotate(${(G.yaw - Math.atan2(m[1] - G.y, m[0] - G.x)) * 180 / Math.PI}deg)`; tacche(); }
G.scritta = t => { if (t !== G.extra) { G.extra = t; mostraObiettivo(obT); } };
G.nero = (on, sec = 1) => { $('nero').style.transition = `opacity ${sec}s`; $('nero').style.opacity = on ? 1 : 0; return new Promise(r => setTimeout(r, sec * 1000)); };
const attesa = s => new Promise(r => setTimeout(r, s * 1000)); G.attesa = attesa;

// ---------- caricamento ambiente ----------
const loader = new GLTFLoader().setMeshoptDecoder(MeshoptDecoder), pm = new T.PMREMGenerator(render), pronti = {}; let amb;
// Auto, persone e arredi veri
async function modello(n) {
  const g = await (pronti[n] ||= apri(R.mod[n]).then(b => loader.parseAsync(b, '')).then(q => { q.scene.traverse(o => { if (!o.isMesh) return; const m = o.material; o.castShadow = !/vetro|ciglia/.test(m.name); o.receiveShadow = true; o.frustumCulled = !o.isSkinnedMesh; if (/capelli|ciglia/.test(m.name)) { m.transparent = false; m.alphaTest = .45; m.side = T.DoubleSide; } if (/vernice|nero|interno/.test(m.name)) m.side = T.DoubleSide; if (/vetro/.test(m.name)) { m.transparent = true; m.depthWrite = false; } }); return q.scene; }));
  let ossa = false; g.traverse(o => { ossa ||= o.isBone; }); return ossa ? copiaPersona(g) : g.clone();
}
G.auto = async (fari, cofano = 0) => {
  const o = new T.Group(), a = await modello('auto'); o.add(a); o.updateMatrixWorld(true); let c; a.traverse(q => { if (!c && q.name.startsWith('auto_cofano')) c = q; });
  const p = new T.Group(); p.position.set(-.891, .923, 0); o.add(p); p.updateMatrixWorld(true); p.attach(c); p.rotation.z = -cofano * Math.PI / 180;
  o.traverse(q => { if (q.isMesh && /lampada|anelli|stop/.test(q.material.name)) q.material.emissiveIntensity = fari ? (/stop/.test(q.material.name) ? 1.6 : 5) : .02; }); return o;
};
const assi = (l = []) => l.reduce((q, [x, y, z, g]) => new T.Quaternion().setFromAxisAngle(new T.Vector3(x, z, -y).normalize(), g * Math.PI / 180).multiply(q), new T.Quaternion());
G.persona = async (n, posa = 'fermo') => {
  const o = new T.Group(), p = await modello('persona_' + n); o.add(p); o.updateMatrixWorld(true); const ossa = ossatura(p); o.userData.ossa = ossa;
  o.userData.posa = d => { for (const [k, { b, w, p }] of Object.entries(ossa)) b.quaternion.copy(p).multiply(assi(d[k])).multiply(w); }; o.userData.posa(R.pose[posa]); return o;
};
// Altri veicoli: stessa famiglia di materiali, colore proprio
G.veicolo = async (n, colore, fari) => { const o = new T.Group(), a = n === 'auto' ? await G.auto(fari) : await modello('auto_' + n); o.add(a); a.traverse(q => { if (!q.isMesh) return; const m = q.material; if (/vernice/.test(m.name) && colore !== undefined) { q.material = m.clone(); q.material.color.set(colore); } if (n !== 'auto' && /lampada|stop/.test(m.name)) { q.material = m.clone(); q.material.emissiveIntensity = fari ? (/stop/.test(m.name) ? 1.6 : 5) : .02; } }); return o; };
G.oggetto = async n => { const s = await modello('scena_notte'); let o; s.traverse(q => { if (!o && q.name.startsWith('og_' + n)) o = q; }); o.position.set(0, 0, 0); const g = new T.Group(); g.add(o); return g; };
// Figure del ricordo: azzurre, trasparenti, visibili solo da vicino
G.fantasma = (o, c = 0x5f8fe0) => { const L = []; o.traverse(q => { if (q.isMesh) { q.material = [].concat(q.material).map(m => { const k = m.clone(); k.color?.lerp(new T.Color(c), .55); k.emissive?.set(c); k.emissiveIntensity = .34; k.emissiveMap = null; k.transparent = true; k.depthWrite = true; L.push(k); return k; })[0]; q.castShadow = false; } }); o.userData.velo = v => { o.visible = v > .02; L.forEach(m => m.opacity = v); }; return o; };
// Camminata: le gambe si alternano, le braccia le seguono all'opposto
G.cammina = (o, f) => { const s = Math.sin(f), F = R.pose.fermo, v = g => [0, 1, 0, g]; o.userData.posa({ ...F, coscia_L: [v(-27 * s)], coscia_R: [v(27 * s)], gamba_L: [v(10 + 34 * Math.max(0, Math.cos(f)))], gamba_R: [v(10 + 34 * Math.max(0, -Math.cos(f)))], braccio_L: [...F.braccio_L, v(22 * s)], braccio_R: [...F.braccio_R, v(-22 * s)], busto: [v(4)] }); };
const metti = (o, x, y, z, giro = 0, k = 1) => { o.position.copy(B(x, y, z)); o.rotation.y = giro * Math.PI / 180; o.scale.setScalar(k); scena.add(o); return o; };
async function popola(id) {
  const d = G.dyn;
  if (id === 'a1' || id === 'b1') { const [a, r] = await Promise.all([G.auto(false, id === 'a1' ? 58 : 0), modello('arredi_officina')]); d.auto = metti(a, 0, 0, .32); scena.add(r); if (id === 'b1') { d.motore.visible = false; metti(await G.persona('bruno'), -3.6, .75, 0, -20); metti(await G.persona('sara'), -3.0, 1.75, 0, -55); } }
  if (id === 'a9' || id === 'b2' || id === 'c3') d.auto = metti(await G.auto(true), 0, 0, 0);
  if (G.D.alberi) { // Abeti veri fotografati, due piani incrociati per pianta
    const i = new Image(); i.src = R.abeti; await i.decode(); const t = new T.Texture(i); t.colorSpace = T.SRGBColorSpace; t.needsUpdate = true; const m = new T.MeshStandardMaterial({ map: t, alphaTest: .4, side: T.DoubleSide, roughness: 1, color: 0x9aa89a });
    const bordo = [-70, -55, -38, -20, -4, 15, 33, 52, 68, 84].flatMap((x, k) => [[x, 10.5 + k % 3, 9 + k % 4, k % 4], [x + 7, -11 - k % 3, 8 + k % 5, (k + 2) % 4]]);
    for (let k = 0; k < 4; k++) { const L = [...G.D.alberi, ...bordo].filter(a => a[3] === k), g = new T.PlaneGeometry(.5, 1); g.translate(0, .5, 0); const u = g.attributes.uv; for (let j = 0; j < 4; j++) u.setX(j, (u.getX(j) + k) / 4); const q = new T.InstancedMesh(g, m, L.length * 2), o = new T.Object3D(); q.frustumCulled = false; L.forEach((a, j) => { for (const w of [0, 1]) { o.position.copy(B(a[0], a[1], -.3)); o.rotation.y = a[0] + w * Math.PI / 2; o.scale.setScalar(a[2]); o.updateMatrix(); q.setMatrixAt(j * 2 + w, o.matrix); } }); scena.add(q); }
  }
  await mondo[id]?.(G, { metti, scena, mats, R, B, modello });
}
const anticipi = {}, leggiAmb = async id => loader.parseAsync(await apri(R.glb[id]), ''); G.anticipa = id => { if (id && R.glb[id]) (anticipi[id] ||= leggiAmb(id)).catch(() => delete anticipi[id]); };
async function carica(id) {
  scena.traverse(o => { if (o.geometry) o.geometry.dispose(); if (o.shadow?.map) o.shadow.map.dispose(); }); if (amb) amb.dispose();
  scena = new T.Scene(); Object.assign(G, { id, D: R.dati[id], dyn: {}, luci: [], dati: {}, ordine: null, spinta: [0, 0], rollio: 0, pistone: 0, caldo: 0, giri: 0, aggrappato: false, occhi: 1.65, vz: 0, scossa: 0, prova: null, extra: '', fattore: 1, tr: 0, mt: 0, mobile: false, tastoF: null, p1: 0, p2: 0, presa: null, pesi: {} }); $('occhio').className = ''; chiudiProva();
  segnali = []; raccolte = []; impronte = null; ARIA.nW.value.forEach(v => v.z = -99); ARIA.nF.value.forEach((v, i) => { const p = R.dati[id].porte?.[i]; v.w = p ? p.r : 0; if (p) { const c = B(...p.pos); v.set(c.x, c.y, c.z, p.r); ARIA.nD.value[i].copy(B(...p.fuori)); } }); battito = cinghia = granelli = pioggia = archi = null; const D = G.D;
  const g = await (anticipi[id] || leggiAmb(id)); delete anticipi[id];
  g.scene.traverse(o => { if (o.isMesh) { o.material = mats[o.material.name] || mats.ghisa; o.castShadow = o.receiveShadow = o.material.name !== 'vetro_chiaro' && o.material !== mats.vetro_chiaro; } });
  for (const o of [...g.scene.children]) if (o.name.startsWith('dyn_')) G.dyn[o.name.slice(4)] = o;
  scena.add(g.scene); await popola(id); ARIA.nS.value = D.morbida ?? (id === 'a1' ? .12 : /a9|b1|b2|c3/.test(id) ? .5 : 5);
  const tinta = new T.Color(...D.tinta); scena.fog = new T.FogExp2(tinta.clone().multiplyScalar(.045), D.nebbia * 1.15); if (D.cielo) scena.fog.color.setRGB(...D.cielo); scena.background = scena.fog.color;
  const A = D.aria || {}; ARIA.nB.value = A.base ?? Math.min(...D.zone.map(z => z.length < 6 ? z[3] : Math.min(z[4], z[5]))) - .3; ARIA.nQ.value = A.quanta ?? .5; ARIA.nH.value = A.cala ?? .8; ARIA.nC.value.copy(tinta).multiplyScalar(A.chiara ?? .16);
  { const m = (D.tinta[0] + D.tinta[1] + D.tinta[2]) / 3, u = rifinitura.uniforms; u.lu.value.set(...D.tinta.map(v => 1 + (v - m) * .22)); u.om.value.set(...D.tinta.map(v => (m - v) * .045)); }
  scena.add(new T.HemisphereLight(tinta, tinta.clone().multiplyScalar(.25), D.diffusa || .55));
  for (const l of D.luci) {
    const c = new T.Color(...l.colore), k = l.watt / 12.57 * (D.dose || (id === 'a9' ? .8 : 1.25)); let o;
    if (l.tipo === 'faro') { o = new T.SpotLight(c, k * 1.5, 0, l.cono * Math.PI / 360, .55, 2); o.target.position.copy(B(...l.mira)); scena.add(o.target);
      if (l.ombra) { o.castShadow = opz.qualita !== 'bassa'; o.shadow.mapSize.set(2048, 2048); o.shadow.camera.near = .3; o.shadow.camera.far = 80; o.shadow.bias = -.0006; o.shadow.normalBias = .03; const f = fascio(l); scena.add(f); o.userData.f = f; }
    } else o = new T.PointLight(c, k, 0, 2);
    o.position.copy(B(...l.pos)); o.userData.k = o.intensity; o.userData.tr = l.tremola; scena.add(o); G.luci.push(o);
  }
  torcia = new T.SpotLight(0xffeedd, 15, 34, .46, .95, 1.5); scena.add(torcia, torcia.target);
  polvere = new Particelle(260, tinta.clone().lerp(new T.Color(1, 1, 1), .5), id === 'a1' ? .02 : .055, .5); vapore = new Particelle(420, id === 'a8' ? 0xff5a18 : 0xbfd8d2, id === 'a8' ? 1.5 : 1.8, id === 'a8' ? .20 : .11); scintille = new Particelle(240, id === 'a6' ? 0x6fa8ff : 0xffa040, .12, 1);
  nuvole = opz.qualita === 'bassa' ? null : new Particelle(46, ARIA.nC.value.clone().multiplyScalar(1.5), id === 'a1' || id === 'b1' ? 1.6 : 6.5, (A.quanta ?? .5) * .34, false); if (nuvole) nuvole.o.material.map = sbuffo;
  if (D.getti && id === 'a6') { archi = D.getti.map(() => { const l = new T.LineSegments(new T.BufferGeometry().setAttribute('position', new T.BufferAttribute(new Float32Array(360), 3)), new T.LineBasicMaterial({ color: new T.Color(1.4, 2.2, 4.5) })); l.frustumCulled = false; scena.add(l); return l; }); }
  if (D.getti && !archi) for (const q of D.getti) for (let i = 0; i < 6; i++) { const s = new T.Mesh(new T.CylinderGeometry(.22, .28, .06, 16), mats.ottone); s.position.copy(B(mix(q[0], q[2], (i % 3 + .5) / 3), mix(q[1], q[3], i < 3 ? .3 : .7), .03)); scena.add(s); }
  if (D.pioggia) { const n = 900, a = new Float32Array(n * 6); for (let i = 0; i < n; i++) { const x = rnd(-30, 30), y = rnd(0, 14), z = rnd(-30, 30); a.set([x, y, z, x + .02, y - .5, z], i * 6); } pioggia = new T.LineSegments(new T.BufferGeometry().setAttribute('position', new T.BufferAttribute(a, 3)), new T.LineBasicMaterial({ color: 0x9fb2c8, transparent: true, opacity: .28 })); pioggia.frustumCulled = false; scena.add(pioggia); }
  if (D.cinghia) { cinghia = new T.InstancedMesh(new T.BoxGeometry(.36, .26, 2.1), mats.gomma, 110); cinghia.frustumCulled = false; scena.add(cinghia); }
  if (D.battito) await creaBattito();
  gocce = new Particelle(160, id === 'a4' ? 0x6a4520 : 0xb8c4d8, .07, .75, false); creaImpronte();
  creaRicordi(id); if (battito && !D.cieco && id === 'a8') battito.visible = false;
  if (id === 'a1') { chiave = creaChiave(); chiave.visible = false; scena.add(chiave); granelli = new T.Group(); for (let i = 0; i < 70; i++) { const s = new T.Mesh(new T.DodecahedronGeometry(rnd(.0003, .0013)), i % 3 ? mats.acciaio : mats.ruggine || mats.ghisa); s.position.copy(B(D.segno[0] + rnd(-.03, .06), D.segno[1] + rnd(.012, .06), 1.1605)); granelli.add(s); } scena.add(granelli); }
  // Riflessi: l'ambiente si specchia nei metalli
  const c = D.inizio; scena.environment = null; torcia.visible = false;
  amb = pm.fromScene(scena, .02, .1, 200, { size: 128, position: B(c[0] + (id === 'a1' ? 1 : 3 * Math.cos(c[3] * Math.PI / 180)), c[1], c[2] + 2.6) }); scena.environment = amb.texture; scena.environmentIntensity = 1.1; torcia.visible = G.torcia;
  render.toneMappingExposure = 1.32 * opz.luce;
}
function creaChiave() {
  const g = new T.Group(), m = mats.acciaio, a = (o, x) => { o.material = m; o.position.x = x; o.castShadow = true; g.add(o); };
  a(new T.Mesh(new T.BoxGeometry(.14, .006, .013)), 0); const t = new T.TorusGeometry(.012, .0042, 8, 6), u = new T.TorusGeometry(.012, .0042, 8, 24); t.rotateX(Math.PI / 2); u.rotateX(Math.PI / 2); a(new T.Mesh(t), -.08); a(new T.Mesh(u), .08); return g;
}
// Il Battito: cio che resta di Vera, fatto d'olio e limatura, immerso fino ai fianchi. Il cuore e un pistone rosso.
async function creaBattito() {
  battito = new T.Group(); const p = await G.persona('sara'), K = 2.05, os = p.userData.ossa, u = battito.userData, nafta = G.id === 'c2'; u.cp = { value: new T.Vector3() }; u.ck = { value: 0 };
  const pece = new T.MeshPhysicalMaterial({ color: 0x070504, roughness: .26, metalness: .1, clearcoat: 1, clearcoatRoughness: .10, side: T.DoubleSide, envMapIntensity: 1.3, iridescence: nafta ? .9 : .15, iridescenceIOR: 1.6 }); if (nafta) pece.iridescenceThicknessRange = [180, 520];
  const ricetta = (m, k) => { m.onBeforeCompile = q => { Object.assign(q.uniforms, ARIA, { cuP: u.cp, cuK: u.ck });
    q.vertexShader = q.vertexShader.replace('#include <common>', '#include <common>\nuniform float nT;').replace('#include <skinning_vertex>', `#include <skinning_vertex>\n { vec3 z=position*vec3(17.,9.,17.); transformed+=normalize(objectNormal)*(sin(z.x+z.y-nT*2.6)*sin(z.z*1.3+nT*1.7)*.009+sin(position.y*46.-nT*5.)*.004); }`);
    q.fragmentShader = q.fragmentShader.replace('#include <common>', '#include <common>\nuniform vec3 cuP; uniform float cuK;').replace('#include <emissivemap_fragment>', `#include <emissivemap_fragment>\n { float d=distance(vFogW,cuP); float ve=pow(1.-abs(vN(vFogW.xy*5.5+vFogW.z*3.)-vN(vFogW.zy*6.3+7.)),9.); totalEmissiveRadiance+=vec3(1.,.07,.02)*cuK*(exp(-d*d*3.2)*1.5*ve+exp(-d*d*16.)*.8); }`); }; m.customProgramCacheKey = () => k; return m; };
  ricetta(pece, 'pece'); const ciocche = ricetta(pece.clone(), 'pece_c');
  p.traverse(q => { if (!q.isMesh) return; if (/capelli|ciglia|soprac/.test(q.material.name)) { const c = ciocche.clone(); c.map = q.material.map; c.color.set(0x120c08); c.alphaTest = .45; q.material = ricetta(c, 'pece_c'); } else q.material = pece; q.castShadow = true; });
  p.scale.setScalar(K); p.position.y = -os.bacino.pos.y * K + .15; battito.add(p); battito.updateMatrixWorld(true);
  // Trucioli piantati nella schiena, catena della distribuzione sulle spalle, cuore
  const c0 = os.busto.pos, attacca = o => { p.add(o); o.updateMatrixWorld(true); os.busto.b.attach(o); }, sch = new T.InstancedMesh(new T.BoxGeometry(.012, .16, .006), mats.acciaio, 54), o3 = new T.Object3D();
  for (let i = 0; i < 54; i++) { const a = rnd(-1, 1) * 1.25, y = c0.y + rnd(.02, .30); o3.position.set(c0.x - .115 * Math.cos(a) + rnd(-.01, .02), y, -Math.sin(a) * .16); o3.quaternion.setFromUnitVectors(new T.Vector3(0, 1, 0), new T.Vector3(-Math.cos(a) + rnd(-.4, .4), rnd(.2, 1), -Math.sin(a) + rnd(-.4, .4)).normalize()); o3.scale.set(rnd(.6, 1.6), rnd(.35, 1.2), 1); o3.updateMatrix(); sch.setMatrixAt(i, o3.matrix); } sch.castShadow = true; attacca(sch);
  const cat = new T.InstancedMesh(new T.TorusGeometry(.021, .0065, 6, 12), mats.acciaio, 44); for (let i = 0; i < 44; i++) { const a = i / 44 * 6.2832; o3.position.set(c0.x + .01 + .155 * Math.cos(a), c0.y + .25 - .11 * Math.cos(a) + .015 * Math.sin(a * 3), .19 * Math.sin(a)); o3.rotation.set(i % 2 ? 1.57 : 0, -a, i % 2 ? .3 : 1.2); o3.scale.set(1.35, 1, 1); o3.updateMatrix(); cat.setMatrixAt(i, o3.matrix); } attacca(cat);
  const n = new T.Mesh(new T.SphereGeometry(.05, 20, 14), new T.MeshStandardMaterial({ color: 0x100000, emissive: 0xff1405, emissiveIntensity: 1.6 })); n.position.set(c0.x + .075, c0.y + .19, 0); attacca(n);
  const l = new T.PointLight(0xff2008, 18, 14, 2); l.position.set(.9, 1.0, 0); battito.add(l); Object.assign(u, { p, n, l, K, ph: 0, para: 0, x: G.D.battito[0], y: G.D.battito[1], toc: 2 }); battito.visible = false; scena.add(battito); vivoBattito(0, 0, false);
}
function vivoBattito(dt, v, paura) {
  const b = battito.userData, { p, K } = b, F = R.pose.fermo, os = p.userData.ossa, h = os.bacino.pos.y; b.ph += Math.abs(v) * dt * 1.15 + dt * .35; b.para = mix(b.para, paura ? 1 : 0, Math.min(1, dt * 6)); const w = Math.sin(b.ph), q = b.para;
  p.userData.posa({ ...F, bacino: [[1, 0, 0, w * 5 * (1 - q)]], busto: [[0, 1, 0, mix(38 + Math.sin(b.ph * 2) * 5, -14, q)], [0, 0, 1, w * 11 * (1 - q)]], testa: [[0, 1, 0, mix(-30, 24, q)], [1, 0, 0, Math.sin(G.t * .9) * 13 + (b.scatto || 0)]], ...pugno('L', .25), ...pugno('R', .25) }); if (Math.random() < dt * .5) b.scatto = rnd(-26, 26); b.scatto = (b.scatto || 0) * (1 - Math.min(1, dt * 7)); battito.updateMatrixWorld(true);
  for (const [l, f, s] of [['L', 0, 1], ['R', Math.PI, -1]]) { const a = b.ph + f, x = mix(.42 + .24 * Math.cos(a), .24, q), y = mix(h - .02 + Math.max(0, Math.sin(a)) * .30, h + .60, q), z = -s * mix(.27, .07, q); tendi(p, l, p.localToWorld(new T.Vector3(x, y, z)), { dita: q > .5 ? new T.Vector3(0, 1, 0) : new T.Vector3(1, -.35 + Math.sin(a) * .5, 0).applyQuaternion(battito.quaternion), palmo: q > .5 ? new T.Vector3(-1, 0, 0).applyQuaternion(battito.quaternion) : new T.Vector3(0, -1, 0) }); if (dt && Math.sin(a) < 0 && Math.sin(a + dt * 3) >= 0) for (let i = 0; i < 5; i++) gocce.nasce(p.localToWorld(new T.Vector3(x, h, z)), new T.Vector3(rnd(-1, 1), rnd(1, 2.4), rnd(-1, 1))); }
  if (dt && Math.random() < dt * 9) gocce.nasce(p.localToWorld(new T.Vector3(.1, h + rnd(.2, .6), rnd(-.2, .2))), new T.Vector3(0, 0, 0)); b.n.getWorldPosition(b.cp.value); b.ck.value = .5 + b.n.material.emissiveIntensity * .55;
}
// Tracce: scia nei liquidi, orme che si asciugano, polvere sollevata correndo
let impronte = null, gocce = null, ormaT = 0; const scia = {}; const LIVELLO = { a4: -.42, a5: -.5, c2: -.1 };
const orma = (() => { const c = document.createElement('canvas'); c.width = 64; c.height = 128; const x = c.getContext('2d'); x.fillStyle = '#fff'; x.fillRect(0, 0, 64, 128); x.fillStyle = '#000'; x.beginPath(); x.ellipse(32, 40, 19, 33, 0, 0, 7); x.fill(); x.beginPath(); x.ellipse(32, 103, 15, 19, 0, 0, 7); x.fill(); x.fillStyle = '#fff'; for (let i = 0; i < 11; i++) x.fillRect(0, 8 + i * 11, 64, 4); return new T.CanvasTexture(c); })();
function creaImpronte() {
  if (['c2', 'c4', 'd4', 'd3', 'e1'].includes(G.id)) return; const m = new T.MeshBasicMaterial({ map: orma, transparent: true, depthWrite: false, fog: false, polygonOffset: true, polygonOffsetFactor: -4, polygonOffsetUnits: -4, blending: T.CustomBlending, blendSrc: T.DstColorFactor, blendDst: T.ZeroFactor }); m.premultipliedAlpha = false;
  m.onBeforeCompile = s => { s.vertexShader = 'attribute float forza; varying float vF;\n' + s.vertexShader.replace('#include <begin_vertex>', '#include <begin_vertex>\n vF=forza;'); s.fragmentShader = 'varying float vF;\n' + s.fragmentShader.replace('#include <opaque_fragment>', 'gl_FragColor=vec4(vec3(1.-(1.-diffuseColor.r)*vF),1.);').replace('#include <tonemapping_fragment>', '').replace('#include <colorspace_fragment>', ''); }; m.customProgramCacheKey = () => 'orma';
  const g = new T.PlaneGeometry(.13, .31).rotateX(-Math.PI / 2); g.setAttribute('forza', new T.InstancedBufferAttribute(new Float32Array(60), 1)); impronte = new T.InstancedMesh(g, m, 60); impronte.frustumCulled = false; impronte.renderOrder = 2; impronte.userData = { i: 0, nata: new Float32Array(60).fill(-99), lato: 1 }; scena.add(impronte);
}
function schizzi(mx, my) {
  const a = Math.atan2(my, mx), liv = LIVELLO[G.id];
  if (G.id === 'c2') { for (let i = 0; i < (G.corre ? 9 : 4); i++) gocce.nasce(B(G.x + rnd(-.25, .25), G.y + rnd(-.25, .25), liv + .05), new T.Vector3(Math.cos(a) * 1.2 + rnd(-1, 1), rnd(1, G.corre ? 3 : 1.9), -Math.sin(a) * 1.2 + rnd(-1, 1))); return; }
  if (G.corre) for (let i = 0; i < 4; i++) polvere.nasce(B(G.x + rnd(-.2, .2), G.y + rnd(-.2, .2), G.z + .06), new T.Vector3(rnd(-.5, .5), rnd(.15, .6), rnd(-.5, .5)));
}
function lasciaOrma(a) {
  if (!impronte || G.mobile || G.pistone > .05 || Math.abs((suolo(G.x + .3, G.y, G.z) ?? G.z) - (suolo(G.x - .3, G.y, G.z) ?? G.z)) > .01) return; const u = impronte.userData, k = u.i++ % 60, l = u.lato *= -1;
  mat4.makeRotationY(a - Math.PI / 2); mat4.setPosition(B(G.x - Math.sin(a) * .11 * l, G.y + Math.cos(a) * .11 * l, G.z + .014)); impronte.setMatrixAt(k, mat4); impronte.instanceMatrix.needsUpdate = true; u.nata[k] = G.t;
}
function tracce(dt) {
  gocce.muove(dt, 9); if (impronte) { const f = impronte.geometry.attributes.forza, n = impronte.userData.nata; for (let k = 0; k < 60; k++) f.array[k] = .62 * lim(1 - (G.t - n[k]) / 16, 0, 1); f.needsUpdate = true; }
  // Due scie: 0-12 chi gioca, 13-25 il Battito. La testa segue il corpo, poi resta indietro
  const stampa = (o, base, x, y) => { const p = B(x, y, 0), W = ARIA.nW.value, v = W[base + (o.k ??= 0)], u = W[base + (o.k + 12) % 13]; v.set(p.x, p.z, G.t); if (Math.hypot(p.x - u.x, p.z - u.y) > .85 || G.t - u.z > 1.4) { o.k = (o.k + 1) % 13; W[base + o.k].set(p.x, p.z, G.t); } };
  if (G.id === 'c2' && G.vel > .3 && G.stato === 'gioco' && G.z < .1) stampa(scia, 0, G.x, G.y); const b = battito?.visible ? battito.userData : null; if (b && LIVELLO[G.id] !== undefined && Math.hypot(b.x - (b.sx ?? 1e3), b.y - (b.sy ?? 0)) > .004) { b.sx = b.x; b.sy = b.y; stampa(b, 13, b.x, b.y); }
}
G.svegliaBattito = () => { if (battito) battito.visible = true; };

// ---------- cose da raccogliere ----------
let raccolte = [], trovati = new Set(leggi('fg_ricordi', []));
G.raccogli = (p, colore, k, mesh, raggio, fn) => { const o = new T.Group(); o.position.copy(B(...p)); o.add(mesh); const s = new T.Sprite(new T.SpriteMaterial({ map: alone, color: colore, transparent: true, opacity: .18, depthWrite: false, blending: T.AdditiveBlending })); s.scale.setScalar(1.2 * k); o.add(s); scena.add(o); raccolte.push({ o, p, raggio, fn }); };
function creaRicordi(id) {
  const k = id === 'a1' ? .18 : 1; (G.D.ricordi || []).forEach((p, i) => { if (trovati.has(id + i) || !RICORDI[id]?.[i]) return;
    G.raccogli(p, 0xbfd4ff, k, new T.Mesh(new T.PlaneGeometry(.42 * k, .56 * k), new T.MeshStandardMaterial({ color: 0xe8e0cc, emissive: 0x8fa8d8, emissiveIntensity: .28, side: T.DoubleSide })), id === 'a1' ? .75 : 1.35, () => { trovati.add(id + i); scrivi('fg_ricordi', [...trovati]); S.ricordo(); nota(...RICORDI[id][i]); }); });
}
let notaT = 0; function nota(titolo, testo) { $('notaT').textContent = titolo; $('notaP').textContent = testo; $('notaN').textContent = `Ricordo ${trovati.size} di ${TOTALE}`; $('nota').className = 'on'; notaT = 4 + testo.length * .055; }
G.ricordi = () => trovati.size; G.tutti = () => trovati.size >= SERVONO; G.trovaTutti = () => { for (const [id, l] of Object.entries(RICORDI)) l.forEach((_, i) => trovati.add(id + i)); };
function raccogliVicini(dt) {
  if (notaT > 0 && (notaT -= dt) <= 0) $('nota').className = '';
  for (const q of raccolte) { q.o.children[0].rotation.y += dt * 1.4; if (Math.hypot(G.x - q.p[0], G.y - q.p[1]) < q.raggio && Math.abs(G.z + .8 - q.p[2]) < 2.2) { q.preso = 1; scena.remove(q.o); q.fn(G); } } raccolte = raccolte.filter(q => !q.preso);
}
function elencoRicordi() {
  const e = $('listaR'); e.innerHTML = ''; $('contaR').textContent = `${trovati.size} trovati su ${TOTALE}. Alcune verità si sentono solo dopo averne ascoltate abbastanza.`;
  for (const id of ORDINE) { const h = document.createElement('h3'); h.textContent = capitoli[id].titolo; e.append(h); RICORDI[id].forEach(([t, x], i) => { const p = document.createElement('p'), si = trovati.has(id + i); if (si) { const b = document.createElement('b'); b.textContent = t + '. '; p.append(b, x); } else { p.textContent = 'Non ancora trovato'; p.className = 'no'; } e.append(p); }); }
}

// ---------- prove di riparazione ----------
function chiudiProva() { G.prova = null; $('prova').className = ''; }
G.chiudiProva = chiudiProva;
function apriProva(p, k) { G.prova = new Prova(p.prova, p, k, S); $('prova').className = 'on ' + p.prova; $('pvA').textContent = (p.azione || 'ripara').replace(/^./, c => c.toUpperCase()); $('pvI').textContent = { tempo: 'Premi E mentre la lancetta attraversa la zona chiara', coppia: 'Tieni e rilascia E per restare nella zona chiara', sequenza: 'Premi i tasti nell’ordine' }[p.prova] + '. Q per smettere.'; }
function disegnaProva() {
  const v = G.prova; $('pvZ').style.strokeDasharray = `0 ${v.z} ${v.w} 2`; $('pvT').style.transform = `rotate(${v.ago * 180 - 90}deg)`; $('pvB').style.strokeDasharray = `${v.fatto} 2`; $('pvQ').style.width = v.fatto * 100 + '%'; const c = $('prova').classList; c.toggle('dentro', v.in()); c.toggle('ok', v.esito === 'Preso'); c.toggle('no', !!v.esito && v.esito !== 'Preso');
  $('pvE').textContent = v.esito || (v.tipo === 'coppia' ? Math.round(v.fatto * 100) + '%' : `${Math.min(v.n + 1, v.colpi)} di ${v.colpi}`);
  if (v.tipo === 'sequenza') $('pvS').replaceChildren(...v.tasti.map((t, i) => { const e = document.createElement('kbd'); e.textContent = t.slice(3); e.className = i < v.i ? 'si' : i === v.i ? 'ora' : ''; return e; }));
}
// Forza applicata a mano: stesso quadrante, con la scala in newton metro
G.quadrante = (f, titolo, testo, valore, zona) => { const e = $('prova'); if (f === null) { if (e.classList.contains('forza')) e.className = ''; return; } e.className = 'on forza' + (zona && f > zona[0] ? ' dentro' : ''); $('pvZ').style.strokeDasharray = zona ? `0 ${zona[0]} ${zona[1] - zona[0]} 2` : '0 2'; $('pvT').style.transform = `rotate(${f * 180 - 90}deg)`; $('pvB').style.strokeDasharray = `${f} 2`; $('pvA').textContent = titolo; $('pvI').textContent = testo; $('pvE').textContent = valore; };
G.occhio = g => { const e = $('occhio'); if (!g) { e.className = ''; return; } const c = g.stato === 'caccia' || g.stato === 'preso' ? 'on caccia' : g.stato === 'sospetto' ? 'on sospetto' : g.s > .04 ? 'on' : g.tana ? 'on tana' : ''; if (e.className !== c) e.className = c; e.style.setProperty('--s', g.stato === 'caccia' ? 1 : g.s); $('occhioT').textContent = g.tana ? 'Al riparo' : g.stato === 'caccia' ? 'Scappa' : g.stato === 'sospetto' ? 'Ti sta cercando' : g.s > .04 ? 'Ti sta notando' : ''; };
G.voce = (chi, t) => { if (!t) return; if (battuta && battuta.t > .4 && !coda.length) battuta.t = .4; coda.unshift([chi, t]); };
G.completa = () => G.pas && passoFinito();
G.premi = c => {
  if (G.stato !== 'gioco') return; if (G.prova) { if (c === 'KeyQ') return chiudiProva(); if (G.prova.premi(c) === 'errore') { G.rumore = 1.2; if (Math.random() < 2) for (let i = 0; i < 5; i++) scintille.nasce(segnali[G.prova.k].o.position, new T.Vector3(rnd(-2, 2), rnd(1, 3), rnd(-2, 2))); } return; }
  if (c === 'KeyE' && G.vicino && G.pas?.prova && !opz.semplici) apriProva(G.pas, G.vicino.k);
};

// ---------- segnali interattivi ----------
function creaSegnali(pas) {
  segnali.forEach(s => scena.remove(s.o)); segnali = []; G.fatti = pas.punti.map(() => 0);
  for (const p of pas.punti) {
    const o = new T.Group(), piccolo = G.id === 'a1', k = piccolo ? .16 : 1; o.position.copy(B(...p)); const m = new T.MeshStandardMaterial({ color: 0x120402, emissive: pas.colore || 0xff1a08, emissiveIntensity: 1.5, roughness: .4 });
    if (!pas.invisibile) { const a = new T.Mesh(new T.TorusGeometry(.25 * k, .018 * k, 10, 48), m); a.add(new T.Mesh(new T.SphereGeometry(.055 * k, 16, 12), m)); for (let i = 0; i < 4; i++) { const r = new T.Mesh(new T.BoxGeometry(.10 * k, .028 * k, .028 * k), m); r.position.set(Math.cos(i * Math.PI / 2) * .33 * k, Math.sin(i * Math.PI / 2) * .33 * k, 0); r.rotation.z = i * Math.PI / 2; a.add(r); } const w = new T.Group(); w.add(a); o.add(w); o.userData.w = w; o.userData.a = a; }
    const s = new T.Sprite(new T.SpriteMaterial({ map: alone, color: pas.colore || 0xff3010, transparent: true, opacity: .2, depthWrite: false, blending: T.AdditiveBlending })); s.scale.setScalar(1.7 * k); o.add(s); o.userData.s = s; scena.add(o); segnali.push({ o, m, p });
  }
}
function iniziaPasso(i) {
  const C = capitoli[G.id]; G.passo = i; G.tenendo = 0; const p = C.passi[i]; if (!p) return;
  const punti = typeof p.punti === 'function' ? p.punti(G.D) : p.punti; G.pas = { ...p, punti }; creaSegnali(G.pas); mostraObiettivo(p.obiettivo); tacche(); p.prima?.(G); if (i === C.passi.length - 1) G.anticipa(C.poi || (G.id === 'a1' ? 'a2' : null)); if (i && !C.effimero) scrivi('fg_salvataggio', { cap: G.id });
}
async function passoFinito() {
  const p = G.pas; G.pas = null; if (p.dice) G.dice(...p.dice); const id = G.id; await p.dopo?.(G); const C = capitoli[G.id];
  while (G.id === id && ['pausa', 'morto'].includes(G.stato)) await attesa(.2);
  if (G.stato !== 'gioco' || G.id !== id) return;
  if (G.passo + 1 < C.passi.length) iniziaPasso(G.passo + 1); else if (C.poi) entra(C.poi);
}
function interagisci(dt) {
  const pr = $('pr'); pr.className = ''; const p = G.pas; G.vicino = null; if (p?.manuale) return; if (!p) { if (G.prova) chiudiProva(); return; }
  let k = -1, dm = 1e9; p.punti.forEach((q, i) => { if (G.fatti[i] >= 1) return; const d = Math.hypot(G.x - q[0], G.y - q[1], (G.z + 1 - q[2]) * .6); if (d < dm) { dm = d; k = i; } });
  if (k < 0) return;
  const r = p.raggio || 2.3;
  if (G.prova) { const v = G.prova; v.passo(dt, G.tasti.KeyE); const fine = v.finita(); G.fatti[k = v.k] = fine ? 1 : 0; G.rumore = Math.max(G.rumore || 0, .3); disegnaProva(); if (fine) chiudiProva(); dm = 0; }
  if (dm < r) {
    if (p.arriva) { G.fatti[k] = 1; S.clic(); }
    else if (p.prova && !opz.semplici) { if (!G.prova && G.fatti[k] < 1) { G.vicino = { k }; pr.className = 'on prova'; $('prv').textContent = 'Premi'; $('prt').textContent = p.azione || 'ripara'; } }
    else {
      $('prv').textContent = 'Tieni premuto'; pr.className = 'on'; $('prt').textContent = p.azione || 'ripara'; $('prb').style.setProperty('--q', G.fatti[k]);
      if (G.tasti.KeyE) { G.fatti[k] = Math.min(1, G.fatti[k] + dt / (p.tieni || 4)); G.tenendo = 1; const s = segnali[k]; if (s.o.userData.a) s.o.userData.a.rotation.z += dt * 2.2; if (Math.random() < dt * 9 && !p.calmo) { scintille.nasce(s.o.position, new T.Vector3(rnd(-1, 1), rnd(1, 3), rnd(-1, 1))); } if (Math.random() < dt * 5) S.attrezzo(); }
    }
    if (G.fatti[k] >= 1) { S.riparato(); const s = segnali[k]; s.m.emissive.set(0x1aff7a); s.o.userData.s.material.color.set(0x1aff7a); p.uno?.(G, G.fatti.filter(f => f >= 1).length, k); if (G.fatti.every(f => f >= 1)) passoFinito(); }
  }
}

// ---------- terreno e movimento ----------
const quota = i => { if (G.D.ascensori) return G.dati.asc?.[i] ?? G.D.ascensori[i][3]; if (G.ferme) return 0; const [per, fase, amp] = G.D.mobili[i], f = (G.mt / per + fase / per) % 1; return -amp * dolce(lim(f < .5 ? (f - .22) / .2 : (.98 - f) / .2, 0, 1)); };
function suolo(x, y, z, passoSu = .75) {
  let m = null;
  for (const q of G.D.zone) {
    let h;
    if (q.length === 4) { if (Math.hypot(x - q[0], y - q[1]) > q[2]) continue; h = q[3] + (G.id === 'a3' ? (q[0] > 10 ? G.p2 : G.p1) : 0); }
    else if (q.length === 5) { if (Math.hypot(x - q[0], y - q[1]) > q[2] + .12) continue; h = quota(q[4]); }
    else { if (x < q[0] || x > q[2] || y < q[1] || y > q[3]) continue; h = mix(q[4], q[5], (x - q[0]) / (q[2] - q[0])); }
    if (h <= z + passoSu && (m === null || h > m)) m = h;
  }
  return m;
}
const chiuso = (x, y) => (G.D.girandole && G.D.girandole.some(([cx, cy, r, ap]) => { const d = Math.hypot(x - cx, y - cy); return d > r - .30 && d < r + .7 && Math.abs(y - cy) > Math.sin(ap * Math.PI / 180) * r - .35; })) || (G.D.settori && Math.hypot(x, y) > 23.9 && G.D.settori.some(a => Math.abs(Math.sin(Math.atan2(y, x) - a * Math.PI / 180)) * Math.hypot(x, y) < .8 && Math.cos(Math.atan2(y, x) - a * Math.PI / 180) > 0)) || G.D.blocchi.some(b => x > b[0] - .3 && x < b[2] + .3 && y > b[1] - .3 && y < b[3] + .3);
function sposta(dx, dy, libero) {
  for (const [a, b] of [[dx, 0], [0, dy]]) { if (!a && !b) continue; const x = G.x + a, y = G.y + b, h = suolo(x, y, G.z); if (chiuso(x, y)) continue; if (h === null ? !libero : (!libero && h < G.z - 1.2)) continue; G.x = x; G.y = y; }
}
let passoT = 0;
// Una giostra trascina chi ci sta sopra
G.gira = (cx, cy, a) => { const c = Math.cos(a), s = Math.sin(a), dx = G.x - cx, dy = G.y - cy, x = cx + dx * c - dy * s, y = cy + dx * s + dy * c; if (chiuso(x, y) || suolo(x, y, G.z) === null) return; G.x = x; G.y = y; G.yaw += a; };
function muovi(dt) {
  const k = G.tasti, f = (k.KeyW || k.ArrowUp ? 1 : 0) - (k.KeyS || k.ArrowDown ? 1 : 0), l = (k.KeyD || k.ArrowRight ? 1 : 0) - (k.KeyA || k.ArrowLeft ? 1 : 0), n = Math.hypot(f, l) || 1;
  const corsa = k.ShiftLeft || k.ShiftRight; let v = (corsa ? 6.4 : 3.9) * (G.id === 'a1' ? .62 : 1) * (G.tenendo && !G.pas?.arriva && k.KeyE ? .15 : 1); if (G.aggrappato || G.prova || G.blocca) v = 0;
  const c = Math.cos(G.yaw), s = Math.sin(G.yaw), mx = (c * f + s * l) / n * v, my = (s * f - c * l) / n * v; G.vel = Math.hypot(mx, my); G.corre = corsa && G.vel > .1; G.fermoLi = !!G.prova;
  sposta(mx * dt, my * dt); if (G.spinta[0] || G.spinta[1]) if (!G.aggrappato && !G.prova) sposta(G.spinta[0] * dt, G.spinta[1] * dt, G.id === 'a7');
  const h = suolo(G.x, G.y, G.z); G.mobile = !!(G.D.mobili || G.D.ruote || G.D.ascensori) && !G.D.zone.some(q => q.length > 5 && G.x >= q[0] && G.x <= q[2] && G.y >= q[1] && G.y <= q[3]);
  if (h !== null && G.z <= h + .02 + Math.max(0, .25 * (G.vz <= 0))) { if (G.vz < -13) return muore('Una caduta troppo alta.'); G.z = h; G.vz = 0; if (k.Space && !G.aggrappato && !G.prova && G.id !== 'a1') { G.vz = 5; G.z += .3; } }
  else { G.vz -= 15 * dt; G.z += G.vz * dt; if (h !== null && G.z < h) { if (G.vz < -13) return muore('Una caduta troppo alta.'); G.z = h; G.vz = 0; } if (G.z < -12) return muore('Una caduta troppo alta.'); }
  if (G.vel > .5 && (passoT -= dt * G.vel) < 0) { passoT = 1.9; S.passo(G.corre); schizzi(mx, my); } if (G.vel > .5 && (ormaT -= dt * G.vel) < 0) { ormaT = .82; lasciaOrma(Math.atan2(my, mx)); }
}
function muore(perche) {
  if (G.stato !== 'gioco') return; G.stato = 'morto'; chiudiProva(); G.blocca = false; G.quadrante(null); S.colpo(); G.scossa = 0; $('nero').style.transition = 'none'; $('nero').style.opacity = 1; $('morte').textContent = perche;
  setTimeout(() => { const c = G.checkpoint; Object.assign(G, { x: c[0], y: c[1], z: c[2], yaw: c[3], pitch: 0, vz: 0, spinta: [0, 0], rollio: 0, pistone: 0, giri: 0, caldo: 0 }); G.ordine = { fase: 'calma', t: 0, i: G.ordine?.i || 0, calma: 7 }; if (battito) { const u = battito.userData; u.x = c[0] > 0 ? -22 : 22; u.y = c[1] > 0 ? -13 : 13; u.stordito = 5; u.meta = null; } $('morte').textContent = ''; G.stato = 'gioco'; G.nero(false, .8); }, 1700);
}
G.muore = muore; G.salva = () => { G.checkpoint = [G.x, G.y, G.z, G.yaw]; };

// ---------- ordini dall'esterno ----------
function ordini(dt) {
  const L = capitoli[G.id].ordini; if (!L || G.fermaOrdini) return; const o = G.ordine ||= { fase: 'calma', t: 0, i: 0, calma: capitoli[G.id].primaCalma || 14 }; o.t += dt; const q = L[o.i % L.length];
  if (o.fase === 'calma' && o.t > o.calma) { o.fase = 'avviso'; o.t = 0; G.muto(); G.dice([q.chi || '', q.frasi[Math.floor(o.i / L.length) % q.frasi.length], Math.min(q.avviso, 4)]); S.avviso(); }
  else if (o.fase === 'avviso' && o.t > q.avviso) { o.fase = 'effetto'; o.t = 0; q.inizio?.(G); }
  else if (o.fase === 'effetto') { if (o.t > q.durata) { o.fase = 'calma'; o.t = 0; o.i++; o.calma = q.pausa || 18; G.spinta = [0, 0]; G.giri = 0; G.pistone = 0; q.fine?.(G); } else q.ogni?.(G, o.t, dt); }
  $('all').className = o.fase === 'calma' ? '' : o.fase;
}

// ---------- ambienti vivi ----------
const v3 = new T.Vector3(), mat4 = new T.Matrix4();
function anima(dt) {
  const t = G.t, D = G.D, att = B(G.x, G.y, G.z + 1);
  for (const l of G.luci) { const k = l.userData.k * (G.luceExtra ?? 1); l.intensity = l.userData.tr ? k * (1 - l.userData.tr * (Math.sin(t * 13 + l.id) * .5 + .5) * (Math.sin(t * 2.7 + l.id * 3) > .2 ? 1 : .15)) : k; }
  ARIA.nT.value = t; ARIA.nP.value.copy(att); ARIA.nV.value = mix(ARIA.nV.value, G.stato === 'gioco' ? .25 + Math.min(1, (G.vel || 0) * .3) : 0, Math.min(1, dt * 3));
  const m = G.stato === 'menu' ? cam.position : att;
  if (Math.random() < dt * 40) polvere.nasce(v3.set(m.x + rnd(-9, 9), m.y + rnd(-1, 5), m.z + rnd(-9, 9)), new T.Vector3(rnd(-.12, .12) + (G.spinta[0] || 0), rnd(-.05, .12), rnd(-.12, .12))); polvere.muove(dt);
  if (nuvole) { const p = D.passoNuvole || (G.id === 'a1' || G.id === 'b1' ? 4 : 17); if (Math.random() < dt * 3) { const a = rnd(0, 6.28), r = rnd(.35, 1) * p; nuvole.nasce(v3.set(m.x + Math.cos(a) * r, ARIA.nB.value + rnd(.1, .22) * (p > 5 ? 5 : 1), m.z + Math.sin(a) * r), new T.Vector3(rnd(-.35, .35), rnd(0, .04), rnd(-.35, .35)).multiplyScalar(p > 5 ? 1 : .3)); } nuvole.muove(dt); }
  vapore.muove(dt); scintille.muove(dt, 6); tracce(dt); G.fx = { vapore, scintille, gocce, polvere };
  if (G.dyn.farfalla) { if (!G.dati.farfalla) G.dyn.farfalla.rotation.z += dt * (1.6 + G.giri * 6); else G.dyn.farfalla.rotation.z = mix(G.dyn.farfalla.rotation.z % (2 * Math.PI), Math.PI / 2, dt * 2); }
  if (G.id === 'a3') { const f = dolce(lim(G.dati.giro || 0, 0, 1)); G.p1 = mix(G.pistone, 10 - G.pistone, f); G.p2 = mix(10 - G.pistone, G.pistone, f); G.dyn.pistone.position.y = G.p1; G.dyn.pistone2.position.y = G.p2; } if (G.dyn.albero) G.dyn.albero.rotation.x += dt * (.12 + G.giri * 5);
  if (G.dyn.olio) { G.dati.olio = mix(G.dati.olio ?? 0, G.dati.svuota ? -3.6 : 0, dt * .5); G.dyn.olio.position.y = -.42 + G.dati.olio + Math.sin(t * .7) * .02; }
  const vr = .22 + G.giri * 2.2; for (const [n, [k]] of Object.entries(D.dinamici)) { const o = G.dyn[n.slice(4)]; if (o) o.rotation.z += dt * vr * k * .25; }
  if (cinghia) { G.dati.cin = (G.dati.cin || 0) + dt * vr * 4.5; const P = D.cinghia, n = P.length; for (let i = 0; i < 110; i++) { const s = (i * 2 + G.dati.cin) % n, a = Math.floor(s), p = P[a], q = P[(a + 1) % n], f = s - a, g = Math.atan2(q[1] - p[1], q[0] - p[0]); mat4.makeRotationZ(g); mat4.setPosition(mix(p[0], q[0], f) - Math.sin(g) * .12, mix(p[1], q[1], f) + Math.cos(g) * .12, -4.6); cinghia.setMatrixAt(i, mat4); } cinghia.instanceMatrix.needsUpdate = true; }
  if (pioggia) { pioggia.position.set(cam.position.x, -((G.tr += dt * G.fattore) * 16 % 7), cam.position.z); }
  (D.getti || []).forEach((q, i) => {
    if (G.dati.spenti?.has(i)) { if (archi) archi[i].visible = false; return; }
    const f = ((t + q[5]) % q[4]) / q[4], att1 = f > .62, pre = f > .48 && !att1, x = rnd(q[0], q[2]), y = rnd(q[1], q[3]);
    if (archi) { const a = archi[i]; a.visible = att1 || (pre && Math.random() < .25); if (a.visible) { const P = a.geometry.attributes.position; let k = 0; for (let j = 0; j < 5; j++) { let u = v3.copy(B(rnd(q[0], q[2]), rnd(q[1], q[3]), 0)).clone(); for (let s = 0; s < 12; s++) { const w = u.clone().add(new T.Vector3(rnd(-.7, .7), rnd(.05, .55), rnd(-.7, .7))); P.setXYZ(k++, u.x, u.y, u.z); P.setXYZ(k++, w.x, w.y, w.z); u = w; } } P.needsUpdate = true; if (Math.random() < dt * 4) S.scarica(Math.hypot(G.x - x, G.y - y)); } }
    else if (att1 || pre) for (let j = 0; j < (att1 ? 3 : 1); j++) vapore.nasce(B(x, y, .1), new T.Vector3(rnd(-.4, .4), att1 ? rnd(4, 9) : 1, rnd(-.4, .4)));
    if (att1 && G.stato === 'gioco' && G.x > q[0] && G.x < q[2] && G.y > q[1] && G.y < q[3] && G.z < 3) muore(archi ? 'Folgorato. Aspetta che la scarica passi.' : G.id === 'a8' ? 'Bruciato. Aspetta che la fiamma passi.' : 'Ustionato dal vapore. Aspetta che il getto passi.');
  });
  segnali.forEach((s, i) => { const w = s.o.userData.w; if (w) { w.lookAt(cam.position); s.o.userData.a.rotation.z += dt * .35; w.scale.setScalar(lim(cam.position.distanceTo(s.o.position) / (G.id === 'a1' ? 1.4 : 4.5), .3, 1) * (1 + .06 * Math.sin(t * 2.2 + i))); } s.o.userData.s.material.opacity = .17 + .09 * Math.sin(t * 2.2 + i); });
  if (G.stato !== 'menu') capitoli[G.id]?.vive?.(G, dt);
  if (D.mobili) { G.mt += dt * (1 + G.giri * 3); D.mobili.forEach((_, i) => { const o = G.dyn['mob_' + i]; if (o) o.position.y = quota(i); }); for (const n of ['camme_a', 'camme_b']) if (G.dyn[n]) G.dyn[n].rotation.x += dt * (.7 + G.giri * 6); }
  raccolte.forEach((q, i) => { q.o.children[0].position.y = Math.sin(t * 2 + i) * .04; });
  if (battito?.visible && !G.dati.alleata) (D.cieco ? battitoCieco : muoviBattito)(dt); if (G.rumore) G.rumore = Math.max(0, G.rumore - dt);
}
function muoviBattito(dt) {
  const b = battito.userData, dx = G.x - b.x, dy = G.y - b.y, d = Math.hypot(dx, dy) || 1, a = Math.abs(Math.atan2(Math.sin(Math.atan2(-dy, -dx) - G.yaw), Math.cos(Math.atan2(-dy, -dx) - G.yaw)));
  const luce = G.torcia && d < 13 && a < .34, rumore = G.corre || G.tasti.KeyE; if (luce) b.stordito = 2.2; else b.stordito = (b.stordito || 0) - dt; let v = G.stato !== 'gioco' ? 0 : luce ? -5 : b.stordito > 0 ? 0 : rumore ? 3.1 : d > 9 ? 1.4 : 1.8; b.d = d; if (G.dati.svuota && !luce) v *= .6;
  b.x = lim(b.x + dx / d * v * dt, -23, 23); b.y = lim(b.y + dy / d * v * dt, -14, 14); battito.position.copy(B(b.x, b.y, -.5 + Math.sin(G.t * 2) * .04)); battito.rotation.y = Math.atan2(dy, dx); vivoBattito(dt, v, luce || b.stordito > 1.2);
  b.toc -= dt * (d < 10 ? 1.8 : 1); const p = Math.max(0, 1 - (b.eta = (b.eta || 0) + dt) * 3); b.n.material.emissiveIntensity = .8 + p * 2.6; b.l.intensity = 14 + p * 60;
  if (b.toc <= 0) { b.toc = 2.6; b.eta = 0; S.toc(lim(1.3 - d / 24, .12, 1)); } if (d < 1.5 && G.stato === 'gioco') muore('Il Battito ti ha preso. Teme la luce: puntagli la torcia.');
}
// Nel serbatoio il Battito non vede e non teme la luce: va verso l'ultimo rumore
G.richiamo = (x, y) => { const b = battito?.userData; if (b) { b.meta = [x, y]; b.v = 4.4; } };
function battitoCieco(dt) {
  const b = battito.userData, d = Math.hypot(G.x - b.x, G.y - b.y); b.d = d; b.stordito = Math.max(0, (b.stordito || 0) - dt); const forza = G.stato !== 'gioco' ? 0 : G.rumore > .35 ? 40 : G.corre ? 17 : G.prova ? 6 : G.vel > .3 ? 5.5 : 1.8;
  if (forza && d < forza && !(b.meta && b.v > 4 && d > 6)) { b.meta = [G.x, G.y]; b.v = G.corre || G.rumore > .35 ? 4 : 3; } if (!b.meta) { b.meta = [rnd(-26, 26), rnd(-14, 14)]; b.v = 1.7; }
  const dx = b.meta[0] - b.x, dy = b.meta[1] - b.y, q = Math.hypot(dx, dy); if (q < .6) b.meta = null; else if (!b.stordito && G.stato === 'gioco') { b.x += dx / q * b.v * dt; b.y += dy / q * b.v * dt; }
  battito.position.copy(B(b.x, b.y, -.22 + Math.sin(G.t * 2) * .03)); { const g = Math.atan2(dy, dx) - (b.g ??= 0); b.g += Math.atan2(Math.sin(g), Math.cos(g)) * Math.min(1, dt * 3); battito.rotation.y = b.g; } vivoBattito(dt, b.stordito ? 0 : b.v * (q > .6 ? 1 : .2), false);
  b.toc -= dt * (d < 10 ? 1.8 : 1); const p = Math.max(0, 1 - (b.eta = (b.eta || 0) + dt) * 3); b.n.material.emissiveIntensity = .8 + p * 2.6; b.l.intensity = 18 + p * 70; if (b.toc <= 0) { b.toc = 2.4; b.eta = 0; S.toc(lim(1.3 - d / 24, .12, 1)); }
  if (d < 1.5 && !b.stordito && G.stato === 'gioco') muore('Il Battito ti ha sentito. Resta fermo, o lancia una vite lontano con F.');
}

// ---------- trasformazione ----------
async function trasformazione() {
  G.stato = 'filmato'; ARIA.nS.value = 0; mostraObiettivo(''); $('pr').className = ''; $('salta').className = 'on'; segnali.forEach(s => scena.remove(s.o)); segnali = []; G.salta = false; torcia.visible = false;
  const D = G.D, da = cam.position.clone(), qa = cam.quaternion.clone(), segno = B(...D.segno), ter = 1.1602;
  const micro = B(-1.5735, .153, ter + .0062), guarda = B(-1.515, .125, ter + .0115), bocca = B(...D.bocca), M = new T.Matrix4(), Q = new T.Quaternion();
  const mira = (p, q) => Q.setFromRotationMatrix(M.lookAt(p, q, new T.Vector3(0, 1, 0))); const luceMicro = new T.PointLight(0xffb060, .03, 0, 2); luceMicro.position.copy(B(-1.60, .17, ter + .05)); scena.add(luceMicro);
  chiave.visible = true; G.muto(); S.trasforma(); const luceB = new T.PointLight(0x74b8ff, .028, 0, 2); luceB.position.copy(B(-1.38, .30, D.bocca[2])); scena.add(luceB); G.dice(['ELIA', 'Ti ho già sentito, io.']);
  const durata = 19, inizio = G.t; G.filmato = () => {
    const t = G.salta ? durata : G.t - inizio, f = G.fsc || 0;
    G.luceExtra = t < 9 ? (Math.random() < .12 ? .25 : 1) : 1;
    // 0-2 tocco, 2-11 caduta, 11-14 nuova scala, 14-19 risucchio
    if (t < 2) { const p = da.clone().lerp(B(-2.25, .22, 1.55), dolce(t / 2)); cam.position.copy(p); cam.quaternion.copy(qa).slerp(mira(p, segno), dolce(t / 2)); }
    else if (t < 14) {
      const u = lim((t - 2) / 9, 0, 1), a = B(-2.25, .22, 1.55), d0 = a.distanceTo(micro), k = Math.pow(.0009 / d0, dolce(u)) - .0009 / d0 * u, p = micro.clone().lerp(a, u >= 1 ? 0 : lim(k, 0, 1));
      p.y = Math.max(p.y, micro.y); cam.position.copy(p); cam.quaternion.copy(mira(p, segno.clone().lerp(guarda, dolce(u)))); cam.quaternion.multiply(new T.Quaternion().setFromAxisAngle(new T.Vector3(0, 0, 1), Math.sin(u * Math.PI) * .35));
      cam.fov = 72 + Math.sin(u * Math.PI) * 34; if (t > 11.2) { cam.position.y += Math.exp(-(t - 11.2) * 3) * Math.sin(t * 60) * .0004; }
    } else {
      const u = lim((t - 14) / 4.6, 0, 1), alto = B(-1.583, .30, ter + .012), dentro = B(-1.41, .30, D.bocca[2]), p = u < .5 ? micro.clone().lerp(alto, dolce(u * 2)) : alto.clone().lerp(dentro, Math.pow((u - .5) * 2, 2)); cam.position.copy(p);
      cam.quaternion.slerp(mira(p, B(D.bocca[0] + .2, D.bocca[1], D.bocca[2])), .09); cam.fov = 72 + u * u * 34; cam.quaternion.multiply(new T.Quaternion().setFromAxisAngle(new T.Vector3(0, 0, 1), Math.sin(t * 9) * .006 * u));
      granelli.children.forEach((s, i) => { s.position.lerp(dentro, u * u * .05 * (1 + i % 5)); });
    }
    // La chiave: scivola di mano, ruota al rallentatore, atterra come una trave
    const w = lim((t - 2.4) / 8.8, 0, 1), y0 = 1.52, y1 = ter + .0185, y = w < 1 ? mix(y0, y1, w * w) : y1; chiave.position.copy(B(-1.512, .145, y)); chiave.rotation.set(mix(5.2, 0, w), 1.26, mix(-4.1, 0, w)); if (w >= 1 && !G.dati.tonfo) { G.dati.tonfo = 1; S.trave(); G.dice(['ELIA', 'No. No, no, no.']); }
    if (t > 14 && !G.dati.res) { G.dati.res = 1; S.respiro(); G.dice(['ELIA', 'Il motore... sta respirando.']); }
    cam.near = lim(cam.position.distanceTo(segno) * .03, .0003, .05); cam.far = 60; cam.updateProjectionMatrix();
    if (t >= durata) { G.filmato = null; G.luceExtra = 1; $('salta').className = ''; entra('a2'); }
  };
}
G.trasformazione = trasformazione;

// ---------- capitoli, menu, ciclo ----------
let occupato = false; const sopra = id => capitoli[id].sopra || 'Capitolo ' + (ORDINE.indexOf(id) + 1);
// Un passaggio continuo: si entra nella bocca, si percorre il condotto mentre il luogo nuovo si prepara, si esce camminando
const USCITE = { a2: [[70, 0, 3.2], [74.5, 0, 3.6]], a4: [[19.2, -12, 2.4], [19.2, -12, -1.4]], a6: [[24.9, -1, 1.75]], d4: [[26, 11.6, 4.4], [27, 12.4, 3]], c4: [[9.6, 30.5, .8]], a8: [[72.5, 0, 2.7]], a3: [[12.8, 0, 2], [12.8, 3, 1.6], [12.8, 7, 1.6]] };
const RICORDO = /^(c3|d4|b1|b2)$/;
const foto = $('foto'), penna = foto.getContext('2d');
function sfuma(sec) { // l'ultima immagine resta e si scioglie in quella nuova: nessuno stacco
  comp.render(); const w = foto.width = render.domElement.width, h = foto.height = render.domElement.height; penna.drawImage(render.domElement, 0, 0, w, h); foto.style.transition = 'none'; foto.style.opacity = 1; foto.offsetWidth;
  return () => requestAnimationFrame(() => requestAnimationFrame(() => { foto.style.transition = `opacity ${sec}s ease-in-out`; foto.style.opacity = 0; }));
}
const ripresa = (dur, fn) => new Promise(ok => { let t = 0; G.viaggio = dt => { t += dt; fn(Math.min(1, t / dur), dt, t); if (t >= dur) ok(); }; });
const verso = (p, q, su = new T.Vector3(0, 1, 0)) => new T.Quaternion().setFromRotationMatrix(new T.Matrix4().lookAt(p, q, su));
const occhio = () => B(G.x, G.y, G.z + G.occhi), sguardo = () => new T.Quaternion().setFromEuler(new T.Euler(G.pitch, G.yaw - Math.PI / 2, 0, 'YXZ'));
const porta = (id, chi) => { const p = R.dati[id].porte?.find(p => p.chi === chi); return p && { c: B(...p.pos), d: B(...p.fuori), L: p.L }; };
async function esci(id, dopo) {
  const p0 = cam.position.clone(), q0 = cam.quaternion.clone(), f0 = cam.fov, P = [p0], o = porta(id, 'out'), avanti = new T.Vector3(0, 0, -1).applyQuaternion(q0); let ult = null;
  if (/^b/.test(dopo)) ; else if (id === 'a3') { P.push(...USCITE.a3.map(p => B(...p))); ult = P[P.length - 1]; } else if (o && p0.distanceTo(o.c) < 14) P.push(o.c.clone().addScaledVector(o.d, -1.3), ult = o.c.clone().addScaledVector(o.d, 5)); else if (USCITE[id] && p0.distanceTo(B(...USCITE[id][0])) < 12) { P.push(...USCITE[id].map(p => B(...p))); ult = P[P.length - 1]; }
  if (P.length === 1) P.push(p0.clone().addScaledVector(avanti.setY(0).normalize(), .9));
  const c = new T.CatmullRomCurve3(P, false, 'centripetal'), L = c.getLength(), dur = lim(L / 5.2, 1.1, 2.6);
  await ripresa(dur, (u, dt) => { const s = u * u * (1.6 - .6 * u), p = c.getPointAt(s), m = c.getPointAt(Math.min(1, s + .12)); cam.position.copy(p); if (ult && m.distanceTo(p) > .05) { const su = Math.abs(m.y - p.y) > .92 * m.distanceTo(p) ? avanti : undefined; cam.quaternion.slerp(verso(p, m, su), Math.min(1, dt * 5)); } cam.fov = mix(f0, 86, s); cam.updateProjectionMatrix(); passoGioco(dt); });
}
function creaTubo(id, da) {
  const ric = RICORDO.test(id), s = new T.Scene(), a = new T.Color(...(da?.tinta || R.dati[id].tinta)), b = new T.Color(...R.dati[id].tinta), P = []; for (let i = 0; i < 22; i++) { const w = i / 22 * 2 * Math.PI, r = 22 + (i % 2 ? 1.6 : -1.6) + Math.sin(w * 3) * 2; P.push(new T.Vector3(Math.cos(w) * r, 100 + Math.sin(w * 4) * 1.8, Math.sin(w) * r)); }
  const c = new T.CatmullRomCurve3(P, true), L = c.getLength(), via = []; s.fog = new T.FogExp2(0, ric ? .035 : .05); s.background = s.fog.color;
  if (ric) { const n = 900, A = new Float32Array(n * 6), K = new Float32Array(n * 6), v = new T.Vector3(); for (let i = 0; i < n; i++) { const u = Math.random(), p = c.getPointAt(u), q = c.getPointAt((u + rnd(.006, .022)) % 1); v.set(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)).normalize().multiplyScalar(rnd(.8, 3)); p.add(v).toArray(A, i * 6); q.add(v).toArray(A, i * 6 + 3); const k = rnd(.1, .8); K.set([0, 0, 0, k * .7, k * .85, k], i * 6); } const g = new T.BufferGeometry(); g.setAttribute('position', new T.BufferAttribute(A, 3)); g.setAttribute('color', new T.BufferAttribute(K, 3)); s.add(new T.LineSegments(g, new T.LineBasicMaterial({ vertexColors: true, transparent: true, blending: T.AdditiveBlending, depthWrite: false }))); via.push(g); }
  else {
    const n = Math.round(L / .3) * 4, g = new T.TubeGeometry(c, n, 2.1, 26, true), p = g.attributes.position, u = g.attributes.uv, m = new T.Vector3(), q = new T.Vector3(); for (let i = 0; i <= n; i++) { c.getPointAt(i / n % 1, m); const k = i % 4 < 2 ? .98 : 1.022; for (let j = 0; j <= 26; j++) { const o = i * 27 + j; q.fromBufferAttribute(p, o).sub(m).multiplyScalar(k).add(m); p.setXYZ(o, q.x, q.y, q.z); u.setXY(o, u.getX(o) * Math.round(L / 2), u.getY(o) * 6); } } g.computeVertexNormals(); s.add(new T.Mesh(g, mats.condotto)); via.push(g);
    const k = Math.round(L / 3), r = new T.TorusGeometry(2.03, .022, 8, 56), an = new T.InstancedMesh(r, mats.luce_calda, k), o = new T.Object3D(); for (let i = 0; i < k; i++) { o.position.copy(c.getPointAt(i / k)); o.lookAt(c.getPointAt((i / k + .002) % 1)); o.updateMatrix(); an.setMatrixAt(i, o.matrix); } an.frustumCulled = false; s.add(an); via.push(r);
  }
  const l1 = new T.PointLight(0xffffff, 5, 0, 2), l2 = new T.PointLight(0xffffff, 1.6, 0, 2); s.add(l1, l2, new T.HemisphereLight(0xffffff, 0x444444, .25)); let x = .3, v = 3.5, col = new T.Color(), f = cam.fov;
  return { s, muovi(dt, t) {
    v = mix(v, 11, Math.min(1, dt * 1.6)); x = (x + v * dt / L) % 1; const p = c.getPointAt(x), m = c.getPointAt((x + 2.6 / L) % 1), k = dolce(lim(t / 2.6, 0, 1)); cam.position.copy(p); cam.position.y -= .25; cam.quaternion.copy(verso(cam.position, m)); if (opz.scosse) cam.rotateZ(Math.sin(t * 1.3) * .07); f = mix(f, 84, Math.min(1, dt * 2)); cam.fov = f; cam.near = .05; cam.far = 260; cam.updateProjectionMatrix();
    col.copy(a).lerp(b, k); s.fog.color.copy(col).multiplyScalar(ric ? .05 : .03); l1.color.copy(col).lerp(l2.color.set(1, .8, .55), .25); l2.color.copy(l1.color); l1.position.copy(c.getPointAt((x + 5.5 / L) % 1)); l2.position.copy(p);
    ARIA.nS.value = 1; ARIA.nT.value += dt; ARIA.nF.value.forEach(q => q.w = 0); rifinitura.uniforms.t.value += dt; rifinitura.uniforms.caldo.value *= .95; torcia.visible = false;
  }, via() { via.forEach(g => g.dispose()); } };
}
async function pronta() { // compila gli effetti senza bloccare il viaggio
  if (!render.compileAsync) return; render.setRenderTarget(rt); const p = render.compileAsync(scena, cam); render.setRenderTarget(null); await Promise.race([p.catch(() => { }), attesa(5)]);
}
async function arriva(id) {
  const D = G.D, i = porta(id, 'in'), fine = occhio(), qf = sguardo(), P = i ? [i.c.clone().addScaledVector(i.d, 5.5), i.c.clone().addScaledVector(i.d, -.6), fine] : null, c = P && new T.CatmullRomCurve3(P, false, 'centripetal'), av = new T.Vector3(0, 0, -1).applyQuaternion(qf), da = fine.clone().addScaledVector(av, chiuso(G.x - Math.cos(G.yaw) * 1.6, G.y - Math.sin(G.yaw) * 1.6) || D.piccolo ? 0 : -1.6).add(new T.Vector3(0, id === 'a1' || id === 'b1' ? 0 : .9, 0)), f0 = cam.fov, dur = i ? 2.5 : 1.7;
  const muovi = (u, dt) => { const s = 1 - Math.pow(1 - u, 1.8); if (c) { cam.position.copy(c.getPointAt(s)); const m = c.getPointAt(Math.min(1, s + .1)); if (m.distanceTo(cam.position) > .05) cam.quaternion.copy(verso(cam.position, m)); cam.quaternion.slerp(qf, dolce(lim((u - .45) / .55, 0, 1))); } else { cam.position.lerpVectors(da, fine, s); cam.quaternion.copy(qf); } cam.fov = mix(f0, 72, dolce(u)); cam.updateProjectionMatrix(); if (dt) passoGioco(dt); };
  muovi(0, .001); return () => ripresa(dur, muovi);
}
const eti = id => { const e = $('cap'); e.innerHTML = ''; const n = document.createElement('small'), h = document.createElement('strong'); n.textContent = sopra(id); h.textContent = capitoli[id].titolo; e.append(n, h); e.className = 'on'; clearTimeout(eti.t); eti.t = setTimeout(() => e.className = '', 5200); };
const spegni = () => { G.menuAperto = false; G.filmato = null; coda = []; if (battuta) battuta.t = 0; mostraObiettivo(''); $('pr').className = $('all').className = $('salta').className = ''; $('morte').textContent = ''; chiudiProva(); };
function posto(id) { const D = G.D, i = D.inizio; Object.assign(G, { x: i[0], y: i[1], z: i[2], yaw: i[3] * Math.PI / 180, pitch: 0, ordine: null, fermaOrdini: false, luceExtra: 1, pas: null, vel: 0 }); G.salva(); cam.near = .05; cam.far = 260; }
async function entra(id) {
  if (occupato) return; occupato = true; const C = capitoli[id], prima = G.stato, da = G.id, daD = G.D; G.tasti = prima === 'gioco' ? G.tasti : {}; spegni(); G.spinta = [0, 0]; G.rollio = 0;
  const avvia = () => { if (!C.effimero) scrivi('fg_salvataggio', { cap: id }); iniziaPasso(0); C.entra?.(G); eti(id); S.ambiente(C.suono, id); };
  if (G.manuale) { G.stato = 'carica'; await G.nero(true, .6); await carica(id); passo.scene = scena; posto(id); cam.fov = 72; inquadra(); occupato = false; G.stato = 'gioco'; avvia(); G.nero(false, 1.4); return; }
  try {
    G.stato = 'viaggio'; G.anticipa(id); G.nero(false, .3); let tubo = null, scopri = null, t = 0;
    if (id === 'a1' && prima === 'menu') { scopri = sfuma(1.3); G.viaggio = () => { }; G.fermo = true; }
    else { if (prima === 'gioco' && capitoli[da]?.poi === id || (da === 'a8' && prima === 'gioco')) await esci(da, id); S.ambiente(null); S.viaggio?.(RICORDO.test(id)); tubo = creaTubo(id, daD); const via = sfuma(.55); cam.clearViewOffset(); passo.scene = tubo.s; G.viaggio = dt => tubo.muovi(dt, t += dt); G.viaggio(.001); via(); }
    const minimo = tubo && attesa(2.7); if (tubo) await attesa(.6); // la dissolvenza finisce prima del lavoro pesante
    await carica(id); const toni = { nS: ARIA.nS.value, f: ARIA.nF.value.map(v => v.w) }; posto(id); inquadra(); await pronta(); await minimo;
    if (tubo) scopri = sfuma(.7); G.fermo = false; passo.scene = scena; ARIA.nS.value = toni.nS; toni.f.forEach((w, k) => ARIA.nF.value[k].w = R.dati[id].porte?.[k]?.r || 0); tubo?.via(); if (!tubo) cam.fov = 72;
    avvia(); const cammina = await arriva(id); G.viaggio = null; comp.render(); scopri(); await cammina();
    cam.fov = 72; inquadra(); G.viaggio = null; occupato = false; G.stato = 'gioco'; if (G.perso) { G.perso = false; pausa(true); }
  } catch (e) { console.error(e); G.viaggio = null; G.fermo = false; occupato = false; foto.style.opacity = 0; await menu(); }
}
G.entra = entra;
G.fine = async (titolo, sotto, quieto) => { G.stato = 'fine'; S.ambiente(null); mostraObiettivo(''); $('nero').style.transition = 'none'; $('nero').style.opacity = 1; $('sub').className = ''; if (quieto) await attesa(3); else { for (let i = 0; i < 3; i++) { await attesa(1.05); S.toc(1); } await attesa(1.4); } $('finT').textContent = titolo; $('finS').textContent = sotto; $('finR').textContent = `Ricordi trovati: ${trovati.size} di ${TOTALE}.` + (quieto ? '' : trovati.size >= SERVONO ? ' Ora sai tutto. Il bullone aspetta.' : ` Con almeno ${SERVONO}, il bullone racconta un altro finale.`); mostra('fin'); document.exitPointerLock?.(); };
const inquadra = () => { const w = innerWidth, h = innerHeight; if (G.menuAperto && w > 760) cam.setViewOffset(w, h, -w * .15, 0, w, h); else cam.clearViewOffset(); cam.updateProjectionMatrix(); };
async function menu() {
  G.menuAperto = true;
  G.stato = 'carica'; mostra(null); occupato = false; const scopri = passo.scene.children.length ? sfuma(1.4) : null; G.viaggio = null; if (scopri) G.nero(false, .2); await carica('a1'); passo.scene = scena; $('cap').className = ''; notaT = 0; chiudiProva(); $('nota').className = $('sub').className = $('all').className = $('pr').className = $('salta').className = ''; mostraObiettivo(''); coda = []; cam.fov = 40; cam.near = .05; inquadra(); torcia.visible = false; G.dyn.elia = metti(await G.persona('elia', 'cofano'), -1.62, -1.36, 0, 88); G.dyn.cricco = creaCricco(); scena.add(G.dyn.cricco); G.stato = 'menu'; S.ambiente({ f: 41, vento: .02 }, 'a1'); mostra('menu'); { const q = leggi('fg_salvataggio', null); $('continua').disabled = !q; $('dove').textContent = q && capitoli[q.cap] ? `${sopra(q.cap)}, ${capitoli[q.cap].titolo}` : ''; } comp.render(); scopri ? (passoGioco(.001), comp.render(), scopri()) : G.nero(false, 1.5); $(leggi('fg_salvataggio', null) ? 'continua' : 'nuova').focus();
}
function gioca(id) { S.avvia(); mostra(null); cattura(); entra(id); }
function cattura() { try { const p = render.domElement.requestPointerLock(); p?.catch?.(() => { }); } catch { /* si guarda trascinando */ } }
function pausa(on) { if (on && G.stato !== 'gioco') return; if (!on && G.stato !== 'pausa') return; G.stato = on ? 'pausa' : 'gioco'; mostra(on ? 'pausa' : null); if (on) { $('paC').textContent = `${sopra(G.id)}, ${capitoli[G.id].titolo}`; $('paO').textContent = obT || 'Nessuno, per ora'; $('paR').textContent = `${trovati.size} di ${TOTALE}`; } if (on) { document.exitPointerLock?.(); $('riprendi').focus(); } else cattura(); }
function apriPannello(n) { document.querySelectorAll('.pan').forEach(p => p.classList.toggle('on', p.id === n)); if (n === 'pric') elencoRicordi(); if (n) $(n).querySelector('button,input,select')?.focus(); }
addEventListener('keydown', e => {
  if (e.code === 'Escape') { if (document.querySelector('.pan.on')) return apriPannello(null); return pausa(G.stato === 'gioco'); }
  if (G.stato === 'viaggio') { if (/^(Key|Arrow|Shift)/.test(e.code)) G.tasti[e.code] = true; return; }
  if (G.stato === 'filmato' && e.code === 'Space') { G.salta = true; e.preventDefault(); }
  if (G.stato !== 'gioco' || e.repeat) { if (G.stato === 'gioco') e.preventDefault(); return; }
  if (/^(Key|Arrow|Space|Shift)/.test(e.code)) e.preventDefault(); G.tasti[e.code] = true; if (e.code === 'KeyF') { if (G.tastoF) G.tastoF(G); else { G.torcia = !G.torcia; S.clic(); } } G.premi(e.code);
});
addEventListener('keyup', e => { G.tasti[e.code] = false; }); addEventListener('blur', () => { G.tasti = {}; });
document.addEventListener('pointerlockchange', () => { if (document.pointerLockElement) G.aveva = true; else if (G.aveva) { G.aveva = false; if (G.stato === 'viaggio') G.perso = true; else pausa(true); } });
let trascina = false; render.domElement.addEventListener('pointerdown', () => { trascina = true; if (G.stato === 'gioco' && !document.pointerLockElement) cattura(); }); addEventListener('pointerup', () => trascina = false);
addEventListener('pointermove', e => { if (G.stato !== 'gioco' || !(document.pointerLockElement || trascina)) return; const k = .0021 * opz.mouse; G.yaw -= lim(e.movementX, -200, 200) * k; G.pitch = lim(G.pitch - lim(e.movementY, -200, 200) * k, -1.45, 1.45); });
$('nuova').onclick = () => gioca('a1'); $('continua').onclick = () => gioca(leggi('fg_salvataggio', { cap: 'a1' }).cap); $('riprendi').onclick = () => pausa(false); $('esci').onclick = $('finB').onclick = menu;
if (/Electron/.test(navigator.userAgent) || location.hash === '#app') { $('chiudiapp').hidden = false; $('chiudiapp').onclick = () => window.close(); }
$('ricomincia').onclick = () => { mostra(null); cattura(); entra(G.id); };
document.querySelectorAll('[data-pan]').forEach(b => b.onclick = () => apriPannello(b.dataset.pan)); document.querySelectorAll('.chiudi').forEach(b => b.onclick = () => apriPannello(null));
for (const id of ORDINE) { const b = document.createElement('button'); { const i = new Image(), n = document.createElement('small'), h = document.createElement('strong'); if (R.mini[id]) i.src = R.mini[id]; i.alt = ''; n.textContent = sopra(id); h.textContent = capitoli[id].titolo; b.append(i, n, h); } b.onclick = () => { apriPannello(null); gioca(id); }; $('elenco').append(b); }
for (const k of ['volume', 'mouse', 'luce', 'qualita', 'scosse', 'semplici']) { const e = $('o_' + k); if (e.type === 'checkbox') e.checked = opz[k]; else e.value = opz[k]; e.oninput = () => { opz[k] = e.type === 'checkbox' ? e.checked : e.type === 'range' ? +e.value : e.value; scrivi('fg_opzioni', opz); S.volume(opz.volume); render.toneMappingExposure = 1.32 * opz.luce; if (k === 'qualita') { scala = 1; misura(); } }; }

// L'ago del contagiri segue la voce scelta
const ago = b => { const n = $('voci').getBoundingClientRect(), r = b.getBoundingClientRect(); $('ago').style.transform = `translateY(${r.top - n.top + r.height / 2}px)`; };
for (const b of $('voci').querySelectorAll('button')) { b.addEventListener('pointerenter', () => { ago(b); if (b.id === 'nuova') topo.e = 2.2; }); b.addEventListener('focus', () => ago(b)); }
// Officina del menu: Elia lavora davvero, un gesto dopo l'altro
function creaCricco() { const g = new T.Group(), a = (geo, m, x, y = 0) => { const o = new T.Mesh(geo, m); o.position.set(x, y, 0); o.castShadow = true; g.add(o); }; a(new T.CylinderGeometry(.007, .0085, .15, 14).rotateZ(Math.PI / 2), mats.acciaio, .075); a(new T.CylinderGeometry(.0125, .0135, .095, 16).rotateZ(Math.PI / 2), mats.gomma, .17); a(new T.CylinderGeometry(.019, .019, .022, 24), mats.acciaio, 0); a(new T.CylinderGeometry(.011, .011, .12, 18), mats.acciaio, 0, -.065); return g; }
const topo = { x: 0, y: 0, sx: 0, sy: 0, e: 0 }; addEventListener('pointermove', e => { topo.x = e.clientX / innerWidth * 2 - 1; topo.y = e.clientY / innerHeight * 2 - 1; });
function vitaMenu(dt) {
  const a = G.t * .05, e = G.dyn.elia, k = G.dyn.cricco; topo.sx = mix(topo.sx, topo.x, Math.min(1, dt * 2.5)); topo.sy = mix(topo.sy, topo.y, Math.min(1, dt * 2.5)); topo.e = Math.max(0, topo.e - dt);
  cam.position.copy(B(-5.35 + Math.sin(a) * .22, 2.35 + Math.cos(a) * .3 - topo.sx * .30, 1.42 + Math.sin(a * .7) * .06 - topo.sy * .12)); cam.lookAt(B(-1.35, -.05 - topo.sx * .06, 1.02)); if (!e) return;
  // 0-12 stringe col cricco, 12-14 va al tablet, 14-20 legge e tocca lo schermo, 20-22 torna
  const D = G.D, c = G.t % 22, va = dolce(lim((c - 12) / 1.8, 0, 1)) * (1 - dolce(lim((c - 20) / 1.8, 0, 1))), cam_ = (c > 12 && c < 13.8) || (c > 20 && c < 21.8), F = R.pose.fermo, C = R.pose.cofano; e.position.copy(B(mix(-1.62, -2.30, va), mix(-1.36, -1.62, va), 0)); e.rotation.y = (88 + 92 * va) * Math.PI / 180;
  const scuote = topo.e > 0 ? 1 : 0, giu = 1 - va; if (cam_) { G.cammina(e, c * 5.2); } else { const p = { ...(va > .5 ? F : C), busto: [[0, 1, 0, mix(9, 23 + Math.sin(G.t * 2.6) * 1.6, giu)]], ...pugno('R', va > .5 ? .35 : .85), ...pugno('L', .25), coscia_L: [[0, 1, 0, -5]], gamba_L: [[0, 1, 0, 9]] }; e.userData.posa(p); }
  e.updateMatrixWorld(true); const vite = B(-1.47, -.50, 1.17); let pt = vite; k.visible = va < .5;
  if (!cam_ && va < .5) { const q = c % 3.4, gira = q < 2.6 ? (Math.sin(q / 2.6 * Math.PI * 4 - 1.57) * .5 + .5) : .1, an = mix(-1.55, -.85, gira); k.position.copy(vite); k.rotation.y = an; const m = vite.clone().add(new T.Vector3(Math.cos(an) * .18, .03, -Math.sin(an) * .18)); tendi(e, 'R', m.add(new T.Vector3(-Math.cos(an - 1.4) * .07, .045, Math.sin(an - 1.4) * .07)), { dita: new T.Vector3(Math.cos(an - 1.4 + Math.PI), -.55, -Math.sin(an - 1.4 + Math.PI)).multiplyScalar(-1).setY(-.5), palmo: new T.Vector3(0, -1, 0) }); tendi(e, 'L', B(-1.93, -.80, 1.02), { dita: B(.15, 1, -.25), palmo: new T.Vector3(0, -1, 0) }); if (q < 2.6 && (e.userData.cl = (e.userData.cl || 0) + dt) > .65) { e.userData.cl = 0; S.cricco?.(); } }
  else if (!cam_) { pt = B(D.schermo[0], D.schermo[1], D.schermo[2]); const tk = Math.max(0, Math.sin(c * 2.3)) ** 6; tendi(e, 'R', B(mix(-2.72, -2.80, tk), -1.55 + Math.sin(c * .7) * .03, 1.06 + Math.cos(c * 1.1) * .03), { dita: B(-1, -.2, .10), palmo: new T.Vector3(0, -1, 0) }); tendi(e, 'L', B(-2.82, -1.90, .96), { dita: B(-1, .1, -.1), palmo: new T.Vector3(0, -1, 0) }); }
  if (G.dati.schermo && (vitaMenu.f = (vitaMenu.f || 0) + dt) > .08) { vitaMenu.f = 0; schermata(G.dati.schermo, G.t); }
  if (scuote) pt = cam.position.clone().lerp(pt, 1 - lim(topo.e, 0, 1)); (e.userData.sg ||= pt.clone()).lerp(pt, Math.min(1, dt * 4)); guarda(e, e.userData.sg);
}
let ultimo = performance.now(), lento = 0, bob = 0;
function passoGioco(dt) {
  G.t += dt; G.tenendo = 0; parla(dt);
  if (G.stato === 'gioco') { ordini(dt); if (G.stato === 'gioco') { G.aggrappato = G.id === 'a7' && !!G.tasti.KeyE && !!(G.spinta[0] || G.spinta[1]); muovi(dt); } if (G.stato === 'gioco') { capitoli[G.id].ogni?.(G, dt); if (G.stato === 'gioco') { raccogliVicini(dt); interagisci(dt); bussola(); $('mira').className = G.prova ? 'via' : $('pr').classList.contains('on') ? 'su' : ''; } } }
  anima(dt); G.filmato?.(dt);
  if (G.stato === 'menu') vitaMenu(dt);
  else if (G.stato === 'preso') G.presa?.(dt);
  else if (['gioco', 'morto', 'pausa'].includes(G.stato) && !G.camLibera) {
    bob += dt * (G.vel || 0) * 1.9; const q = opz.scosse ? G.scossa : 0; cam.position.copy(B(G.x, G.y, G.z + G.occhi + Math.sin(bob) * .035 * (G.vel > .3 ? 1 : 0) * G.occhi / 1.65));
    cam.position.x += rnd(-q, q); cam.position.y += rnd(-q, q); cam.rotation.set(G.pitch, G.yaw - Math.PI / 2, G.rollio * (opz.scosse ? 1 : .4));
  }
  torcia.visible = G.torcia && ['gioco', 'morto', 'viaggio'].includes(G.stato); torcia.position.copy(cam.position).add(v3.set(.15, -.25, 0)); torcia.target.position.copy(cam.position).add(v3.set(0, 0, -8).applyQuaternion(cam.quaternion));
  rifinitura.uniforms.t.value = G.t; rifinitura.uniforms.caldo.value = G.caldo; S.giri(G.giri); if (['gioco', 'menu'].includes(G.stato)) S.vive(dt);
}
function ciclo(ora) {
  requestAnimationFrame(ciclo); const vero = (ora - ultimo) / 1000; ultimo = ora; if (G.viaggio && !G.manuale) { if (!G.fermo) { G.viaggio(Math.min(vero, .05)); comp.render(); } return; } if (G.stato === 'carica' || !G.D || G.manuale) return;
  if (G.stato !== 'pausa') passoGioco(Math.min(vero, .05)); comp.render();
  if (G.stato === 'gioco' && vero < .5) { lento = vero > .034 ? lento + vero : Math.max(0, lento - vero * .5); if (lento > 3 && scala > .5) { scala *= .8; lento = 0; misura(); } }
}
window.GIOCO = G; Object.assign(G, { sposta, mats, tendi, guarda, pugno, pose: R.pose, scie: () => scia, suolo, chiuso, battito: () => battito?.visible ? battito.userData : null }); G.passoGioco = passoGioco; G.creaBattito = creaBattito; G.battitoGruppo = () => battito; G.disegna = () => comp.render(); G.scena = () => scena; G.quota = quota; G.raccolte = () => raccolte; G.cam = cam;
(async () => { misura(); await materiali(); await menu(); $('carica').remove(); requestAnimationFrame(ciclo); })().catch(e => { console.error(e); $('carica').textContent = 'Il 3D non si è avviato. Prova con Chrome, Edge o Firefox aggiornati.'; });
