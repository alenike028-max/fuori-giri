import json,os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import battute, numpy as np
D="D:/AQuarterTurn_voci/battute2/"; s=json.load(open(D+"scelte.json",encoding="utf-8")); b,_=battute.leggi()
print("scelte",len(s),"nel codice",len(b))
nuove=[n for n in b if n not in s and b[n]["chi"]!="RADIO"]; print("DA REGISTRARE",len(nuove))
for n in nuove: print("  ",b[n]["chi"],"|",b[n]["umore"],"|",b[n]["testo"])
print("non piu nel codice",[n for n in s if n not in b])
# outlier: lettere al secondo, accordo, semitoni
r=[]
for n,v in s.items():
    l=len([c for c in v["detta"] if c.isalpha()]); r.append((n,l/max(v["durata"],.1),v["accordo"],v["semitoni"],v["volume"],l,v))
for k,nome in((1,"lettere/s"),(2,"accordo"),(3,"semitoni"),(4,"volume")):
    a=np.array([x[k] for x in r]); print(nome,"min/5/50/95/max",np.round(np.percentile(a,[0,5,50,95,100]),2))
print("SOSPETTE")
for x in r:
    m=[]
    if x[5]>8 and (x[1]<5 or x[1]>19): m.append("ritmo %.1f"%x[1])
    if x[2]>.33: m.append("accordo %.2f"%x[2])
    if x[3]<4 or x[3]>20: m.append("semitoni %.1f"%x[3])
    if m: print("  ",x[0][5:35],x[6]["umore"],x[6]["durata"],m,"|",x[6]["detta"])
