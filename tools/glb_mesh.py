"""Shared low-poly vertex colour GLB writer."""
import json
import math
import struct
from pathlib import Path
from math import sin, cos, pi

OUT = Path(__file__).resolve().parents[1] / "assets" / "models"
groups = {}
node = "body"


def rgb(h):
    return tuple(int(h[i:i+2],16)/255 for i in (0,2,4))


def face(a,b,c,col):
    groups.setdefault(node, []).extend((v,rgb(col)) for v in (a,b,c))


def lathe(center, profile, sides=12, phase=0):
    """Horizontal rings (y, radius x, radius z, colour, optional x offset)."""
    x,y,z=center
    def vertex(row,k):
        h,w,d,*_=row
        a=2*pi*k/sides+phase
        return x+w*cos(a)+(row[4] if len(row)>4 else 0), y+h, z+d*sin(a)
    for lo,hi in zip(profile,profile[1:]):
        for k in range(sides):
            a,b,c,d=vertex(lo,k),vertex(hi,k),vertex(hi,k+1),vertex(lo,k+1)
            if hi[1]: face(a,b,c,lo[3])
            if lo[1]: face(c,d,a,lo[3])


def oval(p,r,col,n=12,m=8):
    bands=[]
    for j in range(m+1):
        a=pi*(j/m-.5)
        s=0 if j in (0,m) else cos(a)
        bands.append((r[1]*sin(a),s*r[0],s*r[2],col))
    lathe(p,bands,n)


def beam(a,b,r,c):
    def cross(v,w):
        return tuple(v[i-2]*w[i-1]-v[i-1]*w[i-2] for i in range(3))
    def unit(v):
        return tuple(q/math.hypot(*v) for q in v)
    axis=unit(tuple(y-x for x,y in zip(a,b)))
    u=unit(cross(axis,(1,0,0) if abs(axis[1])>.9 else (0,1,0)))
    v=cross(axis,u)
    def point(p,i):
        t=pi*i/3
        return tuple(q+r*(cos(t)*s+sin(t)*d) for q,s,d in zip(p,u,v))
    for i in range(6):
        face(point(a,i),point(a,i+1),point(b,i),c)
        face(point(b,i),point(a,i+1),point(b,i+1),c)


def save(name):
    data=bytearray()
    doc=dict(asset=dict(version="2.0",generator="3dGameTest creature workshop"),
             scene=0,scenes=[dict(nodes=list(range(len(groups))))],nodes=[],meshes=[],
             accessors=[],bufferViews=[],materials=[dict(name="Paint",doubleSided=True,
             pbrMetallicRoughness=dict(metallicFactor=0,roughnessFactor=.83))])
    for part,vertices in groups.items():
        doc['nodes'].append(dict(name=part,mesh=len(doc['meshes'])))
        fields={}
        for field,values in zip(('POSITION','COLOR_0'),zip(*vertices)):
            offset=len(data)
            for v in values:data.extend(struct.pack('<3f',*v))
            idx=len(doc['accessors'])
            fields[field]=idx
            doc['bufferViews'].append(dict(buffer=0,byteOffset=offset,byteLength=len(data)-offset,target=34962))
            accessor=dict(bufferView=idx,componentType=5126,count=len(values),type='VEC3')
            if field=='POSITION':
                accessor.update(min=list(map(min,zip(*values))),max=list(map(max,zip(*values))))
            doc['accessors'].append(accessor)
        doc['meshes'].append(dict(name=part,primitives=[dict(attributes=fields,material=0)]))
    doc['buffers']=[dict(byteLength=len(data))]
    meta=json.dumps(doc,separators=(',',':')).encode()
    meta+=b' '*(-len(meta)%4)
    glb=struct.pack('<4sIIII',b'glTF',2,28+len(meta)+len(data),len(meta),0x4e4f534a)+meta
    (OUT/name).write_bytes(glb+struct.pack('<I4s',len(data),b'BIN\0')+data)
    groups.clear()
