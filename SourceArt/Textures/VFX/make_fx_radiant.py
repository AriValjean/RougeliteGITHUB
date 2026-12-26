"""Makes the animated texture of the radiant hits. Run: python make_fx_radiant.py <output folder>
T_FX_Radiant   4 x 4 pictures (left to right, top to bottom) = the life of one hit. The channels hold HEAT, not color: the material M_FX_Radiant
               turns heat into white, light, main and deep color of the weapon.
               R = burst of soft rays: shoots out, lets go of the center, breaks up
               G = energy ring: opens, thins out, tears into pieces
               B = curling wisps that drift out last"""
import sys, numpy as np, cv2
out=sys.argv[1] if len(sys.argv)>1 else '.'
S=512; SS=2; N=S*SS
yy,xx=np.mgrid[0:N,0:N].astype(np.float32); X=(xx+.5)/N*2-1; Y=(yy+.5)/N*2-1
R=np.hypot(X,Y)+1e-6; A=np.arctan2(Y,X)
sm=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def noise(seed,k,oct=4):
    r=np.random.default_rng(seed); n=np.zeros((N,N),np.float32); a=1; s=0
    for o in range(oct):
        q=int(k*2**o)+3; n+=a*cv2.resize(r.random((q,q)).astype(np.float32),(N,N),interpolation=cv2.INTER_CUBIC); s+=a; a*=.5
    return np.clip(n/s,0,1)
def polar(seed,ka,kr,oct=3):
    """noise that runs along the rays: fine around the circle, long outward (wraps around)"""
    r=np.random.default_rng(seed); n=np.zeros((N,N),np.float32); a=1; s=0
    for o in range(oct):
        g=r.random((kr*2**o+2,ka*2**o)).astype(np.float32); g=np.hstack([g,g[:,:1]])
        u=((A/(2*np.pi))%1)*(ka*2**o); v=np.clip(R,0,1)*(kr*2**o)
        n+=a*cv2.remap(g,u.astype(np.float32),v.astype(np.float32),cv2.INTER_LINEAR); s+=a; a*=.5
    return n/s
rng=np.random.default_rng(5)
# rays: angle, length, width, delay, strength, bend. A few big ones, many short ones, never evenly spread
rays=[]
for n,lo,hi,w in ((11,.66,.97,.088),(20,.36,.66,.058),(30,.20,.38,.040)):
    for i in range(n): rays.append((2*np.pi*(i+rng.random()*1.1)/n+w,lo+(hi-lo)*rng.random()**1.2,w*(.6+.75*rng.random()),.10*rng.random(),.8+.4*rng.random(),(rng.random()-.5)*.10))
P1,P2=polar(1,60,3),polar(2,24,4); W1,W2,W3=noise(3,5),noise(4,5),noise(5,9)
def burst(t):
    f=np.zeros_like(R)
    ax=X+(W1-.5)*.022*(1+t); ay=Y+(W2-.5)*.022*(1+t)
    for a,L,w,d,b,bend in rays:
        q=np.clip((t-d*.4)/(1-d*.4),0,1); tip=L*(1-.55*(1-min(q/.2,1))**2.5)*(1+.05*q); root=L*.95*sm(.16,1.0,q)**1.25
        if tip-root<.012: continue
        ca,sa=np.cos(a),np.sin(a); u=ax*ca+ay*sa; v=-ax*sa+ay*ca+bend*u*u*.4
        x=(u-root)/(tip-root); on=(x>0)&(x<1); x=np.clip(x,0,1)
        prof=w*(1-.5*q)*(1-x)**.95*np.clip(x*(2+12*q)+(.7 if q<.16 else .12),0,1)+1e-4
        s=np.clip(1.25-np.abs(v)/prof,0,1)**1.15*(1-x)**.38*on
        f=np.maximum(f,s*b*(1.12-.5*q))
    f*=.70+.55*P1
    er=sm(.42,1.,t); f*=sm(er*.92-.12,er*.92+.12,P2*.55+W3*.55+.06*(1-t))
    core=np.exp(-(R/(.17*(1-t)**.8+.02))**2)*1.3*(1-sm(.10,.44,t)); jag=np.exp(-((R/(.30*(1-t)**.7+.02))/(.5+1.05*P1))**4)*.6*(1-sm(.08,.42,t))
    return np.maximum(f,jag)+core
LOW=polar(12,3,1,2); LOW=(LOW-LOW.min())/(LOW.max()-LOW.min())
def ring(t):
    q=1-(1-t)**2.8; rad=.18+.50*q; wd=.075*(1-.6*q)*(.45+1.5*LOW); d=(R+(W1-.5)*.035-rad)/wd
    f=np.where(d<0,np.exp(-(d/2.6)**2)*.55+np.exp(-(d/.8)**2)*.5,np.exp(-(d*1.5)**2)*1.05)
    f*=(.6+.7*P2)*(.55+.7*LOW); cut=.20+.55*sm(.1,1.,t); f*=sm(cut-.10,cut+.16,LOW*.75+P2*.25); return f*(1-.45*t)*sm(0,.08,t+.02)
def wisps(t):
    q=1-(1-t)**2; s=1/(.35+.75*q); an=.9*(1-R)*q
    mx=((X*np.cos(an)-Y*np.sin(an))*s*.5+.5)*N; my=((X*np.sin(an)+Y*np.cos(an))*s*.5+.5)*N
    m=lambda im:cv2.remap(im,mx.astype(np.float32),my.astype(np.float32),cv2.INTER_LINEAR,borderMode=cv2.BORDER_REFLECT)
    a,b,c=m(W1),m(W2),m(W3); fil=(1-np.clip(np.abs(a-b)*7,0,1))**2.2
    env=np.exp(-((R-(.14+.40*q))/(.17+.08*q))**2); er=.34+.42*t
    return np.clip(fil*.95+.35*c,0,1.2)*env*sm(er-.15,er+.15,c*.7+a*.4)*(1-.65*t)*sm(0,.1,t+.04)
edge=sm(1.0,.90,R)
sheet=np.zeros((S*4,S*4,3),np.float32)
for i in range(16):
    t=(i/15)**1.12*.93; fr=[f(t)*edge for f in (burst,ring,wisps)]
    im=np.dstack([cv2.resize(a.astype(np.float32),(S,S),interpolation=cv2.INTER_AREA) for a in fr]); r,c=divmod(i,4); sheet[r*S:r*S+S,c*S:c*S+S]=im
sheet=np.clip(sheet/1.35,0,1)       # heat 1.35 = 1.0 in the picture
cv2.imwrite(out+'/T_FX_Radiant.png',(sheet[...,::-1]*255+.5).astype(np.uint8))
