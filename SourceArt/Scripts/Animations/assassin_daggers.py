"""Assassin dagger combo (AS_Assassin_Melee_01 to 04): the upper body of the Dual_Sword pack's Combo_Attack_01 on the player skeleton, with new footwork, sharper timing and root motion.

Run: blender -b --factory-startup --python SourceArt/Scripts/Animations/assassin_daggers.py -- [out=<folder>]
Why: in the pack the feet slide along the floor (up to 3 m in the dash) and the body freezes between slashes. Here a foot is either in a step or locked to the floor, and every cut comes from a planted stance.
SPEC, one entry per attack, 60 frames a second:
  A      arms and back: (frame in the new clip, frame in the pack clip). Close together = slow wind-up, far apart = fast cut
  G      hips and forward movement, same idea        sc    how much of the pack's forward distance is kept
  steps  per foot (lifts, lands, step height cm)     hit   when the weight drops into the stance        end   pack frame the stance is taken from
  hand   frame where the next attack takes over      hop   the leap of the finisher (from, to, height cm)      wide  extra stance width (left+, forward-, up)
After the hold each clip keeps the pack's return to standing for when the player stops. After changing A or hand, change the bars in notifies.json too.
Reads the clips straight from their .uasset (the editor keeps the keys uncompressed) and Saved/SKM_Quinn.FBX. Uses the rig class in hammer_anim.py (same folder).
"""
import bpy, sys, os, math, struct
import numpy as np
from mathutils import Matrix, Vector, Quaternion
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
exec(open(os.path.join(HERE, 'hammer_anim.py')).read().split('def report(')[0])
PACK = os.path.join(ROOT, 'Content', 'Animation_Packs', 'Dual_Sword', 'Animations', 'Sequence2', '02_Attack', '01_Combo_Attack_01', '')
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
def stream(rig,k,bones0):
    W=load_pack(PACK+'AS_Combo_Attack_01_0%d_Seq.uasset'%k);n=len(W);RP=[solve_clip(rig,w,np.zeros(3),bones0) for w in W];par=rig.par;d={'n':n}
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
SPEC=[
 dict(A=[(0,0),(6,5),(10,6.4),(14,10),(17,11.6),(21,15.3),(26,17),(34,20)],G=[(0,0),(5,2.5),(12,8.5),(17,12),(21,15.5),(26,16.6),(34,18)],sc=.68,end=17,steps=dict(l=(4,12,16),r=(10,16,10)),hit=(12,17),hand=31,wide=dict(l=(2,-3,0),r=(-4,5,0))),
 dict(A=[(0,0),(4,2.6),(8,5),(11,8),(14,10.4),(19,16),(24,19),(34,21.5)],G=[(0,.3),(4,3),(9,8),(14,12),(19,18),(24,20),(34,21.5)],sc=.57,end=21,steps=dict(r=(2,9,18),l=(11,16,10)),hit=(9,18),hand=31),
 dict(A=[(0,1),(5,2.4),(9,6),(13,7.6),(18,12.6),(23,14.6),(31,17)],G=[(0,.5),(8,6),(13,9.5),(18,15),(23,16),(31,17)],sc=.8,end=17,steps=dict(r=(1,8,12),l=(10,15,12)),hit=(8,17),hand=28),
 dict(A=[(0,0),(10,7.4),(17,8.7),(21,11),(26,16),(29,19),(36,21.5),(46,25)],G=[(0,0),(10,7.4),(17,8.8),(22,13),(27,17.2),(31,20),(38,23),(46,26)],sc=.66,end=27,steps=dict(l=(17,26,20),r=(18,29,24)),hit=(27,),hand=None,hop=(17,28,11))]
LAGP={'spine_01':-1.6,'spine_02':-1.3,'spine_03':-1.,'spine_04':-.6,'spine_05':-.3,'neck_01':-.5,'head':-.8,'lowerarm':.5,'hand':1.}
def ang(q):return 2*math.acos(min(1,abs(q.w)))
def make(rig,X=.3):
    bones0={b:rig.R0[b].transposed() for b in rig.names};D=[stream(rig,k,bones0) for k in(1,2,3,4)];P0=rig.P0;out=[];base=0.;pr=None;prevfoot=None
    LEN=(P0['calf_l']-P0['thigh_l']).length+(P0['foot_l']-P0['calf_l']).length
    for k,(d,s) in enumerate(zip(D,SPEC)):
        n=d['n'];tail=lambda K:K+[(K[-1][0]+(n-1-K[-1][1])/1.15,n-1)]
        A,G=tail(s['A']),tail(s['G']);N=int(min(A[-1][0],G[-1][0]));t=np.arange(N,dtype=float);H=s['hand'] or N-1
        # hips and root: travel scaled, root keeps the pack's distance to the hips
        g=pc(G,t);pel=ps(d['pel'],g);root=ps(d['root'],g);p0=d['pel'][0,1];rel=pel[:,1]-root[:,1]
        ny=p0+(pel[:,1]-p0)*s['sc']+base;pel[:,1]=ny;ry=ny-rel
        for h in s['hit']:
            x=np.clip((t-h)/4.,0,None);pel[:,2]-=5.5*x*np.exp(1-x)*(1.5 if k==3 else 1)     # weight drops into the stance on every landing
        pel[:,2]-=3*np.interp(t,[s['hit'][0],s['hit'][-1]+4,H+8,H+25],[0,1,1,0])
        if k==0:pel[:,2]-=9*np.interp(t,[0,4,10,16],[0,1,1,0])
        if 'hop' in s:
            a,b,h=s['hop'];u=np.clip((t-a)/(b-a),0,1);pel[:,2]+=h*4*u*(1-u)
        L={b:qs(d['L'][b],pc(A,np.clip(t-LAGP.get(b,LAGP.get(b[:-2],0)),0,None))) for b in d['L'] if b not in LEGS}
        L['pelvis']=qs(d['L']['pelvis'],(pc(A,t+1.5)+pc(G,t+1.5))/2)
        # feet
        E=s['end'];iend=max(b for a,b,_ in s['steps'].values());feet={}
        ryE=ry[min(H+6,N-1)] if s['hand'] else ry[46]
        for f in 'rl':
            a,b,lift=s['steps'][f];ball=lambda i:d['foot'][f][i]+np.array(Quaternion(d['fq'][f][i]).to_matrix()@(P0['ball_'+f]-P0['foot_'+f]))
            tgt=ball(E)-d['root'][E];tgt[1]+=ryE;tgt+=np.array(s.get('wide',{}).get(f,(0,0,0)),float);q1=Quaternion(d['fq'][f][E])
            if prevfoot is None:st=ball(0);q0=Quaternion(d['fq'][f][0])
            else:st,q0=prevfoot[f]
            if q0.dot(q1)<0:q1.negate()
            pos=np.zeros((N,3));qq=[];ta=s['A'][-1][0]+(5 if s['hand'] else 0);fr0=None;src0=float(pc(G,[ta])[0])
            for i in range(N):
                if i<=a:p,q=st,q0
                elif i<b:
                    u=(i-a)/(b-a);e=u*u*(3-2*u);e=e*.6+u*.4;
                    if 'hop' in s:ii=min(i+(1 if f=='l' else 0),b);e=max(0,min(1,(ny[ii]-ny[a])/(ny[b]-ny[a]))) if i<b-1 else e;
                    p=st+(tgt-st)*e;p=p+np.array([0,0,lift*(4*u*(1-u))**.8*(1.15-.3*u)])
                    q=q0.slerp(q1,e)@Quaternion();q=Quaternion((1,0,0),math.radians(22*math.sin(math.pi*u)*(1-u)))@q
                elif i<=ta:p,q=tgt,q1
                else:
                    x=float(g[i]);j=int(min(n-2,x));w=x-j;cur=ball(j)*(1-w)+ball(j+1)*w;ref=ball(E);rt=d['root'][E];v=np.linalg.norm((ball(j+1)-ball(j))[:2])
                    off=cur-(d['root'][j]*(1-w)+d['root'][j+1]*w);off[1]+=ry[i];fr0=off if fr0 is None else fr0;p=off+(tgt-fr0);p[2]=max(cur[2],0)+min(7,v*2.2);q=Quaternion(d['fq'][f][j]).slerp(Quaternion(d['fq'][f][j+1]),w)
                pos[i]=p;qq.append(q.copy())
            z0=st[2];feet[f]=(pos,qq)
        raw=dict(L=L,pel=pel,ry=ry)
        def cont(q):
            q=q.copy()
            for i in range(1,len(q)):
                if q[i]@q[i-1]<0:q[i:]*=-1
            return q
        if pr:       # take over from the pose the last attack handed over, over 9 frames
            J=9;w=np.zeros(N);w[:J]=(1+np.cos(np.pi*np.arange(J)/J))/2
            for b in L:
                a0=pr['L'][b][pr['H']].copy();q=L[b]
                if a0@q[0]<0:a0*=-1
                dq=Quaternion(a0)@Quaternion(q[0]).inverted()
                for i in range(J):q[i]=np.array(Quaternion().slerp(dq,w[i])@Quaternion(q[i]))
            pel+=(pr['pel'][pr['H']]-pel[0])*w[:,None];ry=ry+(pr['ry'][pr['H']]-ry[0])*w
        for b in L:
            q=cont(L[b]);sg=.9;
            pad=np.concatenate([pr['L'][b][max(0,pr['H']-12):pr['H']],q]) if pr else q;pad=cont(pad);c=len(pad)-len(q)
            q1=G1(pad,sg,axis=0,mode='nearest');q1/=np.linalg.norm(q1,axis=1)[:,None]
            if b.startswith(('spine','clavicle','upperarm','pelvis')):       # push the wind-ups and follow-throughs past the pack's own
                m=G1(pad,5.,axis=0,mode='nearest');q1=q1+(q1-m)*X*(.5 if b=='pelvis' else 1);q1/=np.linalg.norm(q1,axis=1)[:,None]
            L[b]=q1[c:]
        pp=np.concatenate([pr['pel'][max(0,pr['H']-12):pr['H']],pel]) if pr else pel;pel=G1(pp,1.2,axis=0,mode='nearest')[len(pp)-len(pel):]
        rr=np.concatenate([pr['ry'][max(0,pr['H']-12):pr['H']],ry]) if pr else ry;ry=G1(rr,1.8,mode='nearest')[len(rr)-len(ry):]
        fr=[];heel=[]
        for i in range(N):
            R,P=legs(rig,{b:q[i] for b,q in L.items()},pel[i],{f:(feet[f][0][i],feet[f][1][i]) for f in 'rl'},LEN,heel);fr.append((R,P,np.array([0,ry[i],0])))
        out.append(dict(name='AS_Assassin_Melee_0%d'%(k+1),fr=fr,hand=H,feet=feet,steps=s['steps']));print('clip',k+1,[(i//2,round(h[0]),h[1]) for i,h in enumerate(heel) if h[0]>1 or h[1]>30],N,'travel',round(ry[0]-ry[-1]),'to hand',round(ry[0]-ry[H]),'max stretch %.1f heel %.0f'%(max(h[0] for h in heel),max(h[1] for h in heel)))
        pr=dict(L=L,pel=pel,ry=ry,H=H);prevfoot={f:(feet[f][0][H],feet[f][1][H]) for f in 'rl'};base+= (pel[H][1]-base) - (D[k+1]['pel'][0,1] if k<3 else 0)
        
    return out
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


def finish(rig, R, P):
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
            for i, an in enumerate((a1, a2, a3)): tot += an * .92; b = '%s_0%d_%s' % (fi, i + 1, s); put(b); R[b] = R[h] @ Quaternion(axis, math.radians(tot)).to_matrix()
    for a, b in dict(ik_foot_l='foot_l', ik_foot_r='foot_r', ik_hand_gun='hand_r', ik_hand_r='hand_r', ik_hand_l='hand_l').items():
        if a in par: R[a], P[a] = R[b].copy(), P[b].copy()


info = {}


def main():
    args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []; out = next((a[4:] for a in args if a.startswith('out=')), os.path.join(ROOT, 'SourceArt', 'Animations', 'Assassin')); os.makedirs(out, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, 'Saved', 'SKM_Quinn.FBX')); arm = bpy.data.objects['root']
    for o in list(bpy.data.objects):
        if 'LOD1' in o.name or 'LOD2' in o.name: bpy.data.objects.remove(o)
    body = bpy.data.objects['SKM_Quinn_LOD0']; rig = Rig(arm); u = arm.scale[1]; sc = bpy.context.scene; sc.render.fps, sc.render.fps_base = 60, 1
    for c in make(rig):
        name, frames = c['name'], c['fr']; start = frames[0][2][1]; arm.animation_data_clear(); arm.animation_data_create().action = bpy.data.actions.new(name); rig.q = {}
        for k, (R, P, r) in enumerate(frames):
            finish(rig, R, P)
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
