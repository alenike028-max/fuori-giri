# Esegue uno script di pezzi con un Blender finto: controlla nomi, argomenti e materiali, e dice quanto e grande ogni pezzo. Non disegna niente.
#   python test/prova_pezzi.py Unreal/Strumenti/da_fare/fanale/crea_fanale.py        (serve numpy; gli script vecchi che toccano le mesh a mano non li capisce)
import sys, os, re, types, runpy, tempfile, math
from unittest.mock import MagicMock
import numpy as np
RADICE=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); STRUMENTI=os.path.join(RADICE,"Unreal","Strumenti"); FANALE=os.path.join(STRUMENTI,"da_fare","fanale")
class Vector:
    def __init__(s,v): s.v=np.array([float(x) for x in v])
    x=property(lambda s:s.v[0]); y=property(lambda s:s.v[1]); z=property(lambda s:s.v[2]); length=property(lambda s:float(np.linalg.norm(s.v)))
    def __iter__(s): return iter(s.v)
    def __len__(s): return len(s.v)
    def __getitem__(s,i): return s.v[i]
    def __add__(s,o): return Vector(s.v+np.array(list(o)))
    def __sub__(s,o): return Vector(s.v-np.array(list(o)))
    def __mul__(s,q): return Vector(s.v*q)
    __rmul__=__mul__
    def normalized(s): return Vector(s.v/(np.linalg.norm(s.v) or 1))
    def to_track_quat(s,avanti,su):
        assert avanti in("Z","-Z"); z=s.normalized().v*(1 if avanti=="Z" else -1); a=np.array([0,1,0]) if abs(z[1])<.99 else np.array([1,0,0]); x=np.cross(a,z); x/=np.linalg.norm(x)
        m=np.eye(4); m[:3,0],m[:3,1],m[:3,2]=x,np.cross(z,x),z; return types.SimpleNamespace(to_matrix=lambda:types.SimpleNamespace(to_4x4=lambda:Matrix(m)),to_euler=lambda:None)
class Matrix:
    def __init__(s,m): s.m=np.array(m,float)
    Identity=staticmethod(lambda n:Matrix(np.eye(n)))
    @staticmethod
    def Translation(v): m=np.eye(4); m[:3,3]=list(v); return Matrix(m)
    @staticmethod
    def Diagonal(v): return Matrix(np.diag(list(v)))
    @staticmethod
    def Rotation(a,n,asse):
        c,q=math.cos(a),math.sin(a); m=np.eye(4); i,j={"X":(1,2),"Y":(2,0),"Z":(0,1)}[asse]; m[i,i]=m[j,j]=c; m[i,j]=-q; m[j,i]=q; return Matrix(m)
    def __matmul__(s,o): return Matrix(s.m@o.m) if isinstance(o,Matrix) else Vector((s.m@np.append(np.array(list(o),float),1))[:3])
    def inverted(s): return Matrix(np.linalg.inv(s.m))
class Vert:
    def __init__(s,co): s.co=Vector(co)
class Lista(list):
    def new(s,x):
        if isinstance(x,(list,tuple)) and x and isinstance(x[0],Vert): assert len(x)>2 and len(set(map(id,x)))==len(x),"faccia con meno di tre punti o punti ripetuti"; f=types.SimpleNamespace(verts=list(x),material_index=0,smooth=False)
        else: assert len(x)==3,f"punto con {len(x)} numeri"; f=Vert(x)
        s.append(f); return f
class BM:
    def __init__(s): s.verts,s.faces,s.edges=Lista(),Lista(),Lista()
    def transform(s,m):
        assert isinstance(m,Matrix) and m.m.shape==(4,4),"dove non e una matrice 4x4"
        for v in s.verts: v.co=m@v.co
    def to_mesh(s,me): me.verts=list(s.verts); me.facce=len(s.faces)
    def from_mesh(s,me): s.verts.extend(me.verts); s.faces.extend([None]*me.facce)
    def free(s): pass
def punti(bm,lista,m):
    for q in lista: bm.verts.append(Vert((m or Matrix.Identity(4))@Vector(q)))
    bm.faces.append(types.SimpleNamespace(material_index=0,smooth=False))
def cubo(bm,size=1,matrix=None): punti(bm,[(x*size/2,y*size/2,z*size/2) for x in(-1,1) for y in(-1,1) for z in(-1,1)],matrix)
def cono(bm,segments=8,cap_ends=True,radius1=1,radius2=1,depth=1,matrix=None): punti(bm,[(r*math.cos(2*math.pi*k/segments),r*math.sin(2*math.pi*k/segments),z) for k in range(segments) for r,z in((radius1,-depth/2),(radius2,depth/2))],matrix)
def palla(bm,subdivisions=2,radius=1,matrix=None): punti(bm,[(radius*math.cos(a)*math.sin(b),radius*math.sin(a)*math.sin(b),radius*math.cos(b)) for a in np.arange(0,6.28,.4) for b in np.arange(0,3.2,.3)],matrix)
def smussa(bm,geom=None,offset=0,segments=1,affect=None,profile=.5): assert offset>0 and affect=="EDGES","smusso sbagliato"
mu=types.ModuleType("mathutils"); mu.Vector,mu.Matrix=Vector,Matrix; mu.noise=types.SimpleNamespace(noise=lambda v:0.,fractal=lambda *a:0.); sys.modules["mathutils"]=mu
bm_=types.ModuleType("bmesh"); bm_.new=BM; bm_.ops=types.SimpleNamespace(create_cube=cubo,create_cone=cono,create_icosphere=palla,bevel=smussa,recalc_face_normals=lambda bm,faces:None,solidify=lambda bm,geom,thickness:{"geom":geom}); sys.modules["bmesh"]=bm_
bpy=types.ModuleType("bpy"); bpy.ops,bpy.context,bpy.data=MagicMock(),MagicMock(),MagicMock(); bpy.data.meshes.new=lambda n:types.SimpleNamespace(verts=[],facce=0); sys.modules["bpy"]=bpy

script=os.path.abspath(sys.argv[1]); usati={}; misure={}; errori=[]
sys.argv=["blender","--",tempfile.mkdtemp()]; sys.dont_write_bytecode=True; sys.path.insert(0,STRUMENTI); import pezzi
def salva(s,cubo=4.0):
    if s.nome in misure: errori.append(f"{s.nome}: due pezzi con lo stesso nome")
    p=np.array([v.co.v for v in s.bm.verts]); misure[s.nome]=(p.min(0),p.max(0)); usati[s.nome]=set(s.mats); print(f"{s.nome:24} misure {np.round(p.max(0)-p.min(0),2)}  da {np.round(p.min(0),2)} a {np.round(p.max(0),2)}  {len(s.bm.faces)} facce"); return MagicMock()
pezzi.Pezzo.salva=salva; runpy.run_path(script,run_name="__main__")
# I materiali devono esistere gia: quelli della tabella in importa_sala.py piu "luce".
noti=set(re.findall(r'^\s+"([a-z_0-9]+)": \(',open(os.path.join(RADICE,"Unreal","Content","Python","importa_sala.py"),encoding="utf-8").read(),re.M))|{"luce"}
for n,m in usati.items():
    if m-noti: errori.append(f"{n}: materiali sconosciuti {sorted(m-noti)}")
if "fanale" in os.path.basename(script):
    # Il codice e i pezzi devono parlare degli stessi oggetti, e i piani avere le misure della prova delle regole.
    codice=open(os.path.join(FANALE,"FanaleGameMode.cpp"),encoding="utf-8").read(); regole=open(os.path.join(FANALE,"LogicaFanale.h"),encoding="utf-8").read()
    voluti=set(re.findall(r'TEXT\("(fanale_[a-z_0-9]+)"\)',codice))
    if voluti!=set(misure): errori.append(f"nel codice ma non tra i pezzi {sorted(voluti-set(misure))}, tra i pezzi ma non nel codice {sorted(set(misure)-voluti)}")
    piani=[tuple(float(x) for x in re.findall(r"-?\d+\.",r)) for r in re.findall(r"^\t\t\{ (.+?) \},\s+// \d",regole,re.M)]; vestiti=["tappo","connettore","centralina","mensola","passerella","lamina"]
    if len(piani)!=10: errori.append(f"piani letti: {len(piani)}, attesi 10")
    for k,n in enumerate(vestiti):
        a,b=misure["fanale_"+n]; lx,ly=(3.,3.) if n=="mensola" else (piani[k][3]/100,piani[k][4]/100)
        if abs(b[0]-a[0]-lx)>.35 and n not in("connettore","tappo"): errori.append(f"{n}: lungo {b[0]-a[0]:.2f}, le regole dicono {lx}")
        if abs(b[1]-a[1]-ly)>.35: errori.append(f"{n}: largo {b[1]-a[1]:.2f}, le regole dicono {ly}")
        if n!="tappo" and not -.01<=b[2]<=.14: errori.append(f"{n}: la faccia di sopra e a {b[2]:.2f}, non a zero")
for e in errori: print("ERRORE",e)
print("CI SONO ERRORI" if errori else "tutto bene"); sys.exit(bool(errori))
