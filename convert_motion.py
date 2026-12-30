#!/usr/bin/env python3
"""Convert a CMU-style BVH capture into a Living Ink motion track."""
import numpy as np,struct,sys
def load(f):
    L=open(f).read().split('\n'); J=[];st=[];i=0
    for i,l in enumerate(L):
        s=l.split()
        if not s: continue
        if s[0] in('ROOT','JOINT'): J.append(dict(n=s[1],p=st[-1] if st else -1,o=None,c=[])); cur=len(J)-1
        elif s[0]=='End': J.append(dict(n=J[st[-1]]['n']+'_End',p=st[-1],o=None,c=[])); cur=len(J)-1
        elif s[0]=='{': st.append(cur)
        elif s[0]=='}': st.pop()
        elif s[0]=='OFFSET': J[st[-1]]['o']=np.array(list(map(float,s[1:4])))
        elif s[0]=='CHANNELS': J[st[-1]]['c']=s[2:]
        elif s[0]=='MOTION': break
    M=np.array([list(map(float,l.split())) for l in L[i+3:] if l.strip()]); n=len(M)
    def R(ax,a):
        a=np.radians(a);c,s=np.cos(a),np.sin(a);o=np.zeros((n,3,3)); k='XYZ'.index(ax); o[:,k,k]=1; a1,b1=(k+1)%3,(k+2)%3; o[:,a1,a1]=c;o[:,b1,b1]=c;o[:,a1,b1]=-s;o[:,b1,a1]=s; return o
    k=0;rot=[];root=None
    for j in J:
        r=np.tile(np.eye(3),(n,1,1)); pos=[]
        for c in j['c']:
            if c.endswith('position'): pos.append(M[:,k])
            else: r=r@R(c[0],M[:,k])
            k+=1
        if pos: root=np.stack(pos,1)
        rot.append(r)
    return J,np.stack(rot,1),root
def yaw(a): c,s=np.cos(a),np.sin(a); return np.array([[c,0,s],[0,1,0],[-s,0,c]])
def face(rot): f=rot[:,0]@np.array([0,0,1.]); return np.arctan2(f[:,0],f[:,2])

import argparse
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent
JOINTS = ["Hips","Spine","Spine1","Neck1","Head","Head_End","LeftArm","LeftForeArm","LeftHand","LeftHandIndex1_End","RightArm","RightForeArm","RightHand","RightHandIndex1_End","LeftUpLeg","LeftLeg","LeftFoot","LeftToeBase_End","RightUpLeg","RightLeg","RightFoot","RightToeBase_End","LThumb","RThumb"]

def convert(source):
    J, rot, root = load(str(source))
    text = Path(source).read_text()
    match = re.search(r"Frame Time:\s*([0-9.eE+-]+)", text)
    if not match:
        raise ValueError("BVH file has no Frame Time")
    dt = float(match.group(1))
    names = [j["n"] for j in J]
    def index(name):
        if name in names:
            return names.index(name)
        if name.endswith("_End") and name[:-4] in names:
            return names.index(name[:-4])
        raise ValueError(f"Unsupported BVH skeleton: missing joint {name}. Use the CMU conversion by Bruce Hahne.")
    n = len(rot)
    if n < 3 or dt <= 0 or root is None:
        raise ValueError("BVH file does not contain enough motion")
    scale = .92 / sum(np.linalg.norm(J[index(k)]["o"]) for k in ("LeftLeg","LeftFoot"))
    for j in J:
        if j["o"] is None:
            raise ValueError("BVH joint without an offset")
    P = np.zeros((n,len(J),3))
    G = np.zeros_like(rot)
    for k,j in enumerate(J):
        if j["p"] < 0:
            G[:,k] = rot[:,k]
            P[:,k] = root*scale
        else:
            G[:,k] = G[:,j["p"]] @ rot[:,k]
            P[:,k] = P[:,j["p"]] + G[:,j["p"]] @ (j["o"]*scale)
    # Drop the initial T-pose used by the CMU BVH conversion.
    drop = 1
    P, G = P[drop:], G[drop:]
    toes = np.minimum(P[:,index("LeftToeBase"),1],P[:,index("RightToeBase"),1])
    P[...,1] -= np.percentile(toes,10)
    feet_center = P[0,index("Hips")].copy()
    P[...,0] -= feet_center[0]
    P[...,2] -= feet_center[2]
    face_dir = G[:,index("Head")] @ np.array([0.,0.,1.])
    angle = np.arctan2(face_dir[0,0],face_dir[0,2])
    Y = yaw(-angle)
    P = P @ Y.T
    face_dir = face_dir @ Y.T
    cols=[]
    for k in JOINTS:
        if k in ("LThumb","RThumb") and k not in names:
            side="Left" if k=="LThumb" else "Right"
            cols.append(P[:,index(side+"Hand")]+G[:,index(side+"Hand")] @ np.array([0.,0.,.04]))
        else:
            cols.append(P[:,index(k)])
    data=np.concatenate([np.stack(cols,1),face_dir[:,None]],1)
    length=(len(data)-1)*dt
    # Ping-pong to fill 1.5 seconds of preroll without introducing a jump.
    times=np.arange(int(length*60)+1)/60.
    def sample(ts):
        x=np.clip(ts/dt,0,len(data)-1)
        i=np.minimum(x.astype(int),len(data)-2)
        f=(x-i)[:,None,None]
        return data[i]*(1-f)+data[i+1]*f
    body=sample(times)
    pre=90
    before=sample(np.minimum(np.arange(pre,0,-1)/60.,length))
    out=np.concatenate([before,body]).astype("<f4")
    return struct.pack("<iif",len(out),out.shape[1],1.5)+out.tobytes()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("bvh",type=Path,help="CMU-style BVH file with an initial T-pose")
    p.add_argument("--track",type=int,choices=range(1,6),default=1,help="track to replace, 1 through 5")
    p.add_argument("--output-dir",type=Path,default=Path("custom-motion"),help="output directory; pass it to render.py --motion-dir")
    a=p.parse_args()
    try:
        data=convert(a.bvh)
    except (ValueError,IndexError,OSError) as e:
        p.error(str(e))
    dest=(a.output_dir/"film").resolve()
    if dest==(ROOT/"film").resolve():
        p.error("choose a separate output directory to preserve the bundled motion")
    dest.mkdir(parents=True,exist_ok=True)
    for i in range(1,6):
        target=dest/f"m{i}.bin"
        if i==a.track:
            target.write_bytes(data)
        elif not target.exists():
            shutil.copy2(ROOT/"film"/f"m{i}.bin",target)
    print(dest/f"m{a.track}.bin")

if __name__=="__main__":
    main()
