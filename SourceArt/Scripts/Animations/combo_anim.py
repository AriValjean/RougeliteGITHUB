"""Turns sword/scythe pack clips into melee combos with real footwork: the pack's upper body, but a foot is either in a step or locked to the floor, wind-ups are slow and cuts are fast. With root motion.

Run: blender -b --factory-startup --python SourceArt/Scripts/Animations/combo_anim.py -- combo=darkknight_scythe [out=<folder>]
Why: in the packs the feet slide along the floor while the weapon cuts, so the attacks have no weight.
The moves live in the combo file (same folder): NAME (clip name, %d = attack number), OUT (folder in SourceArt/Animations), PACK (folder in Content), GRIP (how closed each hand is) and SPEC, one entry per attack, 60 frames a second:
  clip   pack clip            A     arms and back: (frame in the new clip, frame in the pack clip). Close together = slow wind-up, far apart = fast cut
  G      hips and forward movement, same idea           sc    how much of the pack's forward distance is kept
  steps  per foot, a list of (lifts, lands, step height cm, landing spot). Spot: a pack frame, None = the final stance, or (left cm, back cm) from where the attack ends. Height 0 = follow the pack through the air
  hit    (frame, strength) when the weight drops into the stance        end   pack frame the final stance is taken from
  hand   frame where the next attack takes over, None on the last one   J     frames used to take over from the last pose (9)
After the hold each clip keeps the pack's return to standing. After changing A or hand, change the bars in notifies.json too.
Reads the clips straight from their .uasset (the editor keeps the keys uncompressed) and Saved/SKM_Quinn.FBX. Uses the rig class in hammer_anim.py (same folder). assassin_daggers.py is the older version made only for her.
"""
import bpy, sys, os, math, struct, importlib
import numpy as np
from mathutils import Matrix, Vector, Quaternion
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
exec(open(os.path.join(HERE, 'hammer_anim.py')).read().split('def report(')[0])
sys.path.insert(0, HERE)
S = Matrix(((1, 0, 0), (0, -1, 0), (0, 0, 1)))
PAR = {'pelvis': 'root', 'neck_01': 'spine_05', 'neck_02': 'neck_01', 'head': 'neck_02'}
PAR.update({'spine_0%d' % i: 'spine_0%d' % (i - 1) if i > 1 else 'pelvis' for i in range(1, 6)})
for s in 'lr': PAR.update({a + '_' + s: b if b in ('spine_05', 'pelvis') else b + '_' + s for a, b in (('clavicle', 'spine_05'), ('upperarm', 'clavicle'), ('lowerarm', 'upperarm'), ('hand', 'lowerarm'), ('thigh', 'pelvis'), ('calf', 'thigh'), ('foot', 'calf'), ('ball', 'foot'))})
MAP = {b: b for b in PAR if b != 'neck_02'}


def read_clip(path):
    d=open(path,'rb').read();I=lambda o:struct.unpack_from('<i',d,o)[0];names=None
    for s in range(0,20000):
        L,p=[],s
        while True:
            n=I(p)
            if not 1<n<200 or d[p+3+n]!=0 or not all(32<=c<127 for c in d[p+4:p+3+n]):break
            L.append(d[p+4:p+3+n].decode());p+=8+n
        if len(L)>100:names=L;break
    ch,o=[],p
    while o<len(d)-16:
        n=I(o+4)
        if I(o)==4 and 0<=n<5000 and o+16+4*n<len(d) and I(o+8+4*n)==28 and I(o+12+4*n)==n:
            q=o+16+4*n;v=[struct.unpack_from('<f',d,q+28*k)[0] for k in range(n)];q+=28*n
            ch.append(v or [struct.unpack_from('<f',d,q)[0]]);o=q+16
        else:o+=1
    key=struct.pack('<ii',names.index('ParameterName'),0);out,o={},d.find(key,p)
    while o>=0:out[names[I(o+25)].replace('_CONTROL','')]=ch[9*len(out):9*len(out)+9];o=d.find(key,o+8)
    return out
def rot(r,p,y):
    r,p,y=map(math.radians,(r,p,y));cr,sr,cp,sp,cy,sy=math.cos(r),math.sin(r),math.cos(p),math.sin(p),math.cos(y),math.sin(y)
    return np.array(((cp*cy,sr*sp*cy-cr*sy,-(cr*sp*cy+sr*sy)),(cp*sy,sr*sp*sy+cr*cy,cy*sr-cr*sp*sy),(sp,-sr*cp,cr*cp)))


def load_pack(path):
    """Every frame of a pack clip as {bone: (rotation, position)} in the character's space."""
    c = read_clip(path); out = []; g = lambda x, f: x[0] if len(x) == 1 else x[min(f, len(x) - 1)]
    for f in range(max(len(x) for v in c.values() for x in v)):
        W = {}
        def pos(b):
            if b in W: return W[b]
            v = c.get(b); R, P = (np.eye(3), np.zeros(3)) if not v else (rot(*[g(x, f) for x in v[3:6]]), np.array([g(x, f) for x in v[:3]]))
            if b != 'root': A, Q = pos(PAR[b]); R, P = A @ R, Q + A @ P
            W[b] = (R, P); return W[b]
        for b in ['root'] + list(PAR): pos(b)
        out.append(W)
    return out


def G1(a, sigma, axis=0, mode='nearest'):
    """Gaussian smoothing along the frames."""
    r = int(4 * sigma + .5); k = np.exp(-.5 * (np.arange(-r, r + 1) / sigma) ** 2); k /= k.sum(); a = np.asarray(a, float)
    b = a.reshape(len(a), -1); p = np.concatenate([np.repeat(b[:1], r, 0), b, np.repeat(b[-1:], r, 0)])
    return np.stack([np.convolve(p[:, i], k, 'valid') for i in range(b.shape[1])], 1).reshape(a.shape)


def solve_clip(rig, W, base, bones0):
    P0, par = rig.P0, rig.par; R, P = {}, {}
    for b in rig.names:
        p = par[b]; R[b] = S @ Matrix([list(map(float, r)) for r in W[MAP[b]][0]]) @ S @ bones0[b] if b in MAP else (R[p].copy() if p else Matrix.Identity(3))
        P[b] = S @ Vector(map(float, W['pelvis'][1])) if b == 'pelvis' else (P[p] + R[p] @ (P0[b] - P0[p]) if p else P0[b].copy())
    return R, P


LEGS=[x+s for s in('_r','_l') for x in('thigh','calf','foot','ball')]
def qarr(L): # (n,3,3)->continuous quats
    q=np.array([list(Matrix(m).to_quaternion()) for m in L])
    for i in range(1,len(q)):
        if q[i]@q[i-1]<0:q[i:]*=-1
    return q
def qs(q,t):
    i=np.clip(np.floor(t).astype(int),0,len(q)-2);a=np.clip(t-i,0,1)[:,None];v=q[i]*(1-a)+q[i+1]*a;return v/np.linalg.norm(v,axis=1)[:,None]
def ps(p,t):
    i=np.clip(np.floor(t).astype(int),0,len(p)-2);a=np.clip(t-i,0,1)[:,None];return p[i]*(1-a)+p[i+1]*a
def stream(rig,path,bones0):
    W=load_pack(path);n=len(W);RP=[solve_clip(rig,w,np.zeros(3),bones0) for w in W];par=rig.par;d={'n':n}
    M3=lambda m:np.array(m)
    d['L']={b:qarr([M3(R[par[b]].transposed()@R[b]) if par[b] else M3(R[b]) for R,P in RP]) for b in rig.names if b in MAP}
    d['pel']=np.array([P['pelvis'] for R,P in RP]);d['foot']={s:np.array([P['foot_'+s] for R,P in RP]) for s in 'rl'}
    d['fq']={s:qarr([M3(R['foot_'+s]) for R,P in RP]) for s in 'rl'}
    d['root']=np.array([S@Vector(map(float,w['root'][1])) for w in W])
    act=np.zeros(n)
    for b,w in(('hand_r',.8),('hand_l',.8),('spine_05',1.2),('pelvis',1.),('foot_r',.5),('foot_l',.5)):
        p=np.array([P[b] for R,P in RP]);v=np.linalg.norm(np.gradient(p,axis=0),axis=1);act+=w*v
    d['act']=G1(act,1.2);return d
def pc(keys,t):return np.array([pchip([a for a,_ in keys],[b for _,b in keys],x) for x in t])
LAGP={'spine_01':-1.6,'spine_02':-1.3,'spine_03':-1.,'spine_04':-.6,'spine_05':-.3,'neck_01':-.5,'head':-.8,'lowerarm':.5,'hand':1.}
def legs(rig,l,pel,ft,LEN,heel):
    P0,par=rig.P0,rig.par;R,P={},{}
    def put(b):
        p=par[b];L=Quaternion(l[b]).to_matrix() if b in l else Matrix.Identity(3);R[b]=R[p]@L if p else L;P[b]=Vector(pel) if b=='pelvis' else (P[p]+R[p]@(P0[b]-P0[p]) if p else P0[b].copy())
    for b in rig.names:put(b)
    for s in 'rl':
        th,ca,fo,ba=(x+'_'+s for x in('thigh','calf','foot','ball'));H=P[th];A,B=(P0[ca]-P0[th]).length,(P0[fo]-P0[ca]).length
        bp,q=ft[s];bp=Vector(bp);Rf=q.to_matrix();an=P0[fo]-P0[ba];side=(Rf@Vector((1,0,0)));side.z=0;side.normalize();k=0
        W=bp+Rf@an
        while (W-H).length>LEN*.985 and k<56:k+=2;Rk=Quaternion(side,math.radians(k)).to_matrix()@Rf;W=bp+Rk@an
        if k:Rf=Quaternion(side,math.radians(k)).to_matrix()@Rf
        v=W-H;dist=v.length;dd=min(dist,LEN*.993);heel.append((dist-dd,k));v.normalize()
        toe=Rf@Vector((0,-1,0));toe.z=0;toe.normalize();pf=R['pelvis']@Vector((0,-1,0));pf.z=0;pf.normalize();out=Vector((1 if s=='l' else -1,0,0));out=R['pelvis']@out;out.z=0
        fw=toe*.75+pf*.35+out*.18+Vector((0,0,.25));pv=(fw-v*fw.dot(v)).normalized()
        co=(A*A+dd*dd-B*B)/(2*A*dd);K=H+v*A*co+pv*A*math.sqrt(max(0,1-co*co));W2=H+v*dd;lat=Vector((1,0,0));n=pv.cross(v).normalized()
        R[th]=frame(K-H,n)@frame(P0[ca]-P0[th],lat).transposed();R[ca]=frame(W2-K,n)@frame(P0[fo]-P0[ca],lat).transposed();P[ca]=K;P[fo]=W2;R[fo]=Rf;P[ba]=W2+Rf@(P0[ba]-P0[fo]);R[ba]=q.to_matrix() if k else Rf
        if k==0 and P[ba].z<P0[ba].z+2: # flat toes when the heel is up
            f=Rf@Vector((0,-1,0));f.z=0;R[ba]=RZ(math.degrees(math.atan2(f.x,-f.y)))
        for b in rig.names:
            if b.startswith(('thigh_twist','calf_twist')) and b.endswith('_'+s):p=par[b];R[b]=R[p].copy();P[b]=P[p]+R[p]@(P0[b]-P0[p])
    return R,P
def make(rig,SP,pack,NAME,X=.2):
    bones0={b:rig.R0[b].transposed() for b in rig.names};P0=rig.P0;out=[];pr=None;prevfoot=None;base=0.
    D=[stream(rig,os.path.join(pack,*s['clip'].split('/')),bones0) for s in SP]
    LEN=(P0['calf_l']-P0['thigh_l']).length+(P0['foot_l']-P0['calf_l']).length
    for k,(d,s) in enumerate(zip(D,SP)):
        n=d['n'];tail=lambda K:K+[(K[-1][0]+(n-1-K[-1][1])/1.15,n-1)];A,G=tail(s['A']),tail(s['G']);N=int(min(A[-1][0],G[-1][0]));t=np.arange(N,dtype=float);H=s['hand'] or N-1;tE=s['A'][-1][0]
        g=pc(G,t);a_=pc(A,t);pel=ps(d['pel'],g);root=ps(d['root'],g);p0=float(ps(d['pel'],g[:1])[0,1]);rel=pel[:,1]-root[:,1]
        pel[:,1]=p0+(pel[:,1]-p0)*s['sc']+base
        if pr:pel[:,1]+=pr['pel'][pr['H']][1]-pel[0,1]
        ry=pel[:,1]-rel
        for h,m in s['hit']:x=np.clip((t-h)/4.,0,None);pel[:,2]-=5.*m*x*np.exp(1-x)
        L={}
        for b in d['L']:
            if b in LEGS:continue
            lg=LAGP.get(b,LAGP.get(b[:-2],0));L[b]=qs(d['L'][b],pc(A,np.clip(t-lg,0,None)))
        L['pelvis']=qs(d['L']['pelvis'],(pc(A,t+1.5)+pc(G,t+1.5))/2)
        feet={}
        for f in 'rl':
            bv=P0['ball_'+f]-P0['foot_'+f];bs=np.array([d['foot'][f][i]+np.array(Quaternion(d['fq'][f][i]).to_matrix()@bv) for i in range(n)])-d['root']
            B=ps(bs,g);B[:,1]+=ry;Q=qs(d['fq'][f],g)
            spot=lambda src,tl:np.array([*(ps(bs,np.array([src]))[0][[0]]),ps(bs,np.array([src]))[0][1]+float(np.interp(tl,t,ry)),1.0])
            yE=float(ry[min(int(tE),N-1)]);fin=ps(bs,np.array([float(s['end'])]))[0].copy();fin[1]+=yE;fin[2]=max(.8,fin[2]) if fin[2]<8 else 1.
            cur=(B[0].copy() if prevfoot is None else prevfoot[f]);pos=np.zeros((N,3));i0=0
            for (a,b,hh,src) in s['steps'][f]:
                pos[i0:a+1]=cur;tgt=fin if src is None else (np.array([src[0],src[1]+yE,1.0]) if isinstance(src,tuple) else spot(src,b));c0=cur-B[a];c1=tgt-B[b]
                for i in range(a,b+1):
                    u=(i-a)/(b-a);e=u*u*(3-2*u);p=B[i]+c0*(1-e)+c1*e;arc=hh*(4*u*(1-u))**.8;zl=cur[2]*(1-e)+tgt[2]*e;p[2]=max(p[2] if hh==0 else 0,zl+arc);pos[i]=p
                cur=tgt.copy();i0=b
            pos[i0:]=cur;ta=int(tE)
            if N>ta+1:
                c=cur-B[ta];v=np.linalg.norm(np.gradient(B[:,:2],axis=0),axis=1);cv=np.cumsum(v[ta:]);cv/=max(cv[-1],1e-6);pp=B[ta:]+c*(1-cv[:,None]);pp[:,2]=np.maximum(B[ta:,2],.8)+np.minimum(7,v[ta:]*2.2);pos[ta:]=pp
            feet[f]=(pos,Q)
        def cont(q):
            q=q.copy()
            for i in range(1,len(q)):
                if q[i]@q[i-1]<0:q[i:]*=-1
            return q
        J=s.get('J',9);w=np.zeros(N);w[:J]=(1+np.cos(np.pi*np.arange(J)/J))/2
        def jq(q,a0):
            q=q.copy();a0=a0.copy()
            if a0@q[0]<0:a0*=-1
            dq=Quaternion(a0)@Quaternion(q[0]).inverted()
            for i in range(J):q[i]=np.array(Quaternion().slerp(dq,w[i])@Quaternion(q[i]))
            return q
        if pr:
            for b in L:L[b]=jq(L[b],pr['L'][b][pr['H']])
            for f in 'rl':feet[f]=(feet[f][0],jq(feet[f][1],pr['fq'][f][pr['H']]))
            pel=pel+(pr['pel'][pr['H']]-pel[0])*w[:,None];ry=ry+(pr['ry'][pr['H']]-ry[0])*w
        for b in L:
            q=cont(L[b]);pad=cont(np.concatenate([pr['L'][b][max(0,pr['H']-12):pr['H']],q])) if pr else q;c=len(pad)-len(q)
            q1=G1(pad,.9);q1/=np.linalg.norm(q1,axis=1)[:,None]
            if b.startswith(('spine','clavicle','upperarm')):m=G1(pad,5.);q1=q1+(q1-m)*X;q1/=np.linalg.norm(q1,axis=1)[:,None]
            L[b]=q1[c:]
        fq={}
        for f in 'rl':q=G1(cont(feet[f][1]),1.);fq[f]=q/np.linalg.norm(q,axis=1)[:,None]
        pp=np.concatenate([pr['pel'][max(0,pr['H']-12):pr['H']],pel]) if pr else pel;pel=G1(pp,1.2)[len(pp)-len(pel):]
        rr=np.concatenate([pr['ry'][max(0,pr['H']-12):pr['H']],ry]) if pr else ry;ry=G1(rr,1.8)[len(rr)-len(ry):]
        fr=[];heel=[]
        for i in range(N):
            R,P=legs(rig,{b:q[i] for b,q in L.items()},pel[i],{f:(feet[f][0][i],Quaternion(fq[f][i])) for f in 'rl'},LEN,heel);fr.append((R,P,np.array([0,ry[i],0])))
        print('clip',k+1,N,'hand',H,'travel',round(ry[0]-ry[H]),'stretch',[(i//2,'rl'[i%2],round(h[0]),h[1]) for i,h in enumerate(heel) if h[0]>2 and i//2<=max(H,0)][:40])
        out.append(dict(name=NAME%(k+1),fr=fr,hand=H,feet=feet));pr=dict(L=L,pel=pel,ry=ry,H=H,fq=fq);prevfoot={f:feet[f][0][H].copy() for f in 'rl'};base=0.
    return out


def finish(rig, R, P, grip):
    """Fingers closed on the handles, forearm and upper arm twist, and the IK bones on the hands and feet."""
    P0, R0, par = rig.P0, rig.R0, rig.par
    def put(b): p = par[b]; P[b] = P[p] + R[p] @ (P0[b] - P0[p]); R[b] = R[p].copy()
    for s in 'rl':
        sg = 1 if s == 'l' else -1; u, l, h, cl = ('%s_%s' % (x, s) for x in ('upperarm', 'lowerarm', 'hand', 'clavicle'))
        def twist(base, tip, bone, src, ref):
            ax = (P0[tip] - P0[base]).normalized(); dq = (R[ref].transposed() @ R[src]).to_quaternion(); an = 2 * math.atan2(Vector((dq.x, dq.y, dq.z)).dot(ax), dq.w)
            return ax, (an + math.pi) % (2 * math.pi) - math.pi, (P0[bone] - P0[base]).dot(ax) / (P0[tip] - P0[base]).length
        for i in '12':
            t = 'lowerarm_twist_0%s_%s' % (i, s); ax, an, k = twist(l, h, t, h, l); put(t); R[t] = R[l] @ Quaternion(ax, an * k).to_matrix(); info[s] = max(info.get(s, 0), abs(math.degrees(an)))
            t = 'upperarm_twist_0%s_%s' % (i, s); ax, an, k = twist(u, l, t, u, cl); put(t); R[t] = R[u] @ Quaternion(ax, -an * (1 - k) * .8).to_matrix()
        for fi, (a1, a2, a3) in dict(index=(45, 65, 40), middle=(52, 70, 45), ring=(58, 72, 45), pinky=(62, 70, 45), thumb=(8, 22, 35)).items():
            m = '%s_metacarpal_%s' % (fi, s)
            if m in par: put(m)
            axis = R0[h].col[2] if fi != 'thumb' else (R0[h] @ Vector((-.55 * sg, 0, 1))).normalized(); tot = 0
            for i, an in enumerate((a1, a2, a3)): tot += an * grip[s]; b = '%s_0%d_%s' % (fi, i + 1, s); put(b); R[b] = R[h] @ Quaternion(axis, math.radians(tot)).to_matrix()
    for a, b in dict(ik_foot_l='foot_l', ik_foot_r='foot_r', ik_hand_gun='hand_r', ik_hand_r='hand_r', ik_hand_l='hand_l').items():
        if a in par: R[a], P[a] = R[b].copy(), P[b].copy()


info = {}


def main():
    args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []; data = importlib.import_module(next(a[6:] for a in args if a.startswith('combo='))); out = next((a[4:] for a in args if a.startswith('out=')), os.path.join(ROOT, 'SourceArt', 'Animations', data.OUT)); os.makedirs(out, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, 'Saved', 'SKM_Quinn.FBX')); arm = bpy.data.objects['root']
    for o in list(bpy.data.objects):
        if 'LOD1' in o.name or 'LOD2' in o.name: bpy.data.objects.remove(o)
    body = bpy.data.objects['SKM_Quinn_LOD0']; rig = Rig(arm); u = arm.scale[1]; sc = bpy.context.scene; sc.render.fps, sc.render.fps_base = 60, 1
    for c in make(rig, data.SPEC, os.path.join(ROOT, 'Content', *data.PACK.split('/')), data.NAME):
        name, frames = c['name'], c['fr']; start = frames[0][2][1]; arm.animation_data_clear(); arm.animation_data_create().action = bpy.data.actions.new(name); rig.q = {}
        for k, (R, P, r) in enumerate(frames):
            finish(rig, R, P, data.GRIP)
            for b in P:
                if b != 'root' and not b.startswith('ik_') or b in ('ik_foot_l', 'ik_foot_r', 'ik_hand_gun', 'ik_hand_r', 'ik_hand_l'): P[b] = P[b] - Vector((0, r[1], 0))
            rig.apply(R, P, fr=k); arm.location = (0, (r[1] - start) * u, 0); arm.keyframe_insert('location', frame=k)
        sc.frame_start, sc.frame_end = 0, len(frames) - 1
        for o in bpy.data.objects: o.select_set(o in (arm, body))
        bpy.ops.export_scene.fbx(filepath=os.path.join(out, name + '.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=True,
            bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z')
        print('== %s: %d frames, next attack from frame %d, moves %.0f cm' % (name, len(frames), c['hand'], start - frames[-1][2][1]))
    print('most forearm twist, degrees:', info)


if __name__ == '__main__': main()
