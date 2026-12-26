"""Describes the weapon effects in Content/VFX/Weapons step by step: python build_effects.py <output folder>
writes effects.json. Unreal then carries the steps out through the Unreal MCP (run_in_unreal.py; each step is one NiagaraToolset call;
"$12" in a step means the module name that step 12 returned).
trail(s,True) and hit(...,test=True) make slow versions that play by themselves, for looking at them in Simulate."""
import re, sys
import json
N='NiagaraToolsets.NiagaraToolset_System.'
A='editor_toolset.toolsets.asset.AssetTools.'
F='/Game/VFX/Weapons/'
PLAN=[]
def c(n,**k):
    """Writes the step down. The answer of a step that adds a module is its module name, filled in while running."""
    PLAN.append([n,k]); return {'moduleName':'$%d'%(len(PLAN)-1)}
ref=lambda p:{'refPath':p}
S='/Script/Niagara.Niagara'; E='/Script/NiagaraEditor.NiagaraExt_StackInputData_'; U='/Script/CoreUObject.'
TY={'f':S+'Float','i':S+'Int32','b':S+'Bool','v3':U+'Vector3f','v2':U+'Vector2f','v4':U+'Vector4f','col':U+'LinearColor','pos':S+'Position','q':U+'Quat4f'}
fl=lambda v:{'struct':ref(S+'Float'),'value':{'value':v}}
it=lambda v:{'struct':ref(S+'Int32'),'value':{'value':v}}
bo=lambda v:{'struct':ref(S+'Bool'),'value':{'value':-1 if v else 0}}
hl=lambda t:{'struct':ref(E+'HlslExpression'),'value':{'hlslExpression':t}}
lk=lambda n,t:{'struct':ref(E+'Linked'),'value':{'linkedVariable':{'name':n,'type':{'classStructOrEnum':ref(TY[t])}}}}
en=lambda p,v:{'struct':ref(E+'Enum'),'value':{'enum':ref(p),'enumName':p.split('.')[-1]+'::'+v}}
# Leftover from a wrong theory about effects that didn't start; harmless, the saved effects were built with it.
# Real cause: a freshly built effect can stay broken in memory until it is loaded again from its saved file. See Docs/ClassNames.md.
EMITTER_READ={'f':' + Emitter.Age * 0.00001','v3':' + Emitter.Age * 0.00001'}
ZERO={'f':{'value':0},'i':{'value':0},'v3':{'x':0,'y':0,'z':0},'v2':{'x':0,'y':0},'v4':{'x':0,'y':0,'z':0,'w':0},'col':{'r':1,'g':1,'b':1,'a':1},'q':{'x':0,'y':0,'z':0,'w':1}}
class Em:
    def __init__(s,sy,name,template):
        s.sy,s.n=sy,name
        c(N+'AddEmitter',system=sy,templateEmitter=ref('/Niagara/DefaultAssets/Templates/Emitters/%s.%s'%(template,template)),emitterName=name)
    def r(s,**k): return dict(system=s.sy,emitterName=s.n,**k)
    def put(s,script,mod,name,data):
        d=c(N+'SetStackInputData',stackInputRef=s.r(scriptName=script,moduleName=mod,inputNameStack=[name]),inputData=data)
        if 'Enum' in data['struct']['refPath']: pass
    def add(s,script,path): return c(N+'AddModule',moduleLocationRef=s.r(scriptName=script),moduleAsset=ref('/Niagara/Modules/'+path+'.'+path.split('/')[-1]))['moduleName']
    def drop(s,script,mod): PLAN.append(['drop',{'emitterName':s.n,'scriptName':script,'moduleName':mod}])      # only if it is there
    def ensure(s,script,path): PLAN.append(['ensure',{'emitterName':s.n,'scriptName':script,'moduleName':path.split('/')[-1],'asset':'/Niagara/Modules/'+path+'.'+path.split('/')[-1]}])
    def params(s,script,**p):
        """name=(type, hlsl) pairs become one Set Parameters module"""
        if script==PS: p={k:(t,x+EMITTER_READ[t] if k in ('Velocity','StartSize') else x) for k,(t,x) in p.items()}
        ps=[{'variable':{'name':(k if '.' in k else 'Particles.'+k),'type':{'classStructOrEnum':ref(TY[t])}},'defaultValue':{'struct':ref(TY[t]),'value':ZERO[t]}} for k,(t,x) in p.items()]
        m=c(N+'AddSetParametersModule',moduleLocationRef=s.r(scriptName=script),parameters=ps)
        m=m['moduleName']
        for k,(t,x) in p.items(): s.put(script,m,k if '.' in k else 'Particles.'+k,hl(x))
        return m
    def blade_dir(s):
        for sc in (ES,EU): s.params(sc,**{'Emitter.BladeDir':('v3','Engine.Owner.SystemYAxis')})
    def rend(s,**p): c(N+'SetRendererData',renderer=s.r(rendererIndex=0),rendererData={'propertyValues':json.dumps(p)})
    def swap(s,cls,**p):
        c(N+'RemoveRenderer',rendererToRemove=s.r(rendererIndex=0)); c(N+'AddRenderer',newRendererLocation=s.r(),rendererClass=ref('/Script/Niagara.Niagara%sRendererProperties'%cls)); s.rend(**p)
    def data(s,**p): c(N+'SetEmitterData',emitter=s.r(),emitterData={'propertyValues':json.dumps(p)})
LCM='/Niagara/Enums/ENiagaraEmitterLifeCycleMode.ENiagaraEmitterLifeCycleMode'   # NewEnumerator1 = Self
LOOP='/Niagara/Enums/ENiagara_EmitterStateOptions.ENiagara_EmitterStateOptions'   # NewEnumerator0 = Infinite, 1 = Once
UN='/Niagara/Enums/Ribbons/ENiagara_UnsetDirectSet.ENiagara_UnsetDirectSet'
SPACE='/Script/Niagara.ENiagaraCoordinateSpace'
ES,EU,PS,PU='EmitterSpawnScript','EmitterUpdateScript','ParticleSpawnScript','ParticleUpdateScript'
def fresh(name,uservars):
    """The runner creates the system if it is missing and empties it first."""
    PLAN.clear(); sy=ref(F+name+'.'+name)
    c(N+'AddUserVariables',system=sy,variablesToAdd=[{'name':k,'description':d,'type':{'classStructOrEnum':ref(TY[t])},'defaultValue':{'struct':ref(TY[t]),'value':v}} for k,t,v,d in uservars])
    return sy
def finish(sy): return {'system':sy['refPath'],'steps':PLAN}
RED={'r':1.0,'g':0.012,'b':0.045,'a':1.0}
TRAIL_VARS=[('Color','col',RED,'Main color of the trail. Everything else (dark parts, glow, stars) follows from it.'),
      ('BladeLength','f',{'value':84.0},'Width of the slash in cm, measured from the blade tip toward the hand.'),
      ('TrailLife','f',{'value':0.24},'How long the slash hangs in the air, in seconds.'),
      ('SparkRate','f',{'value':70.0},'Star specks per second while swinging.')]
I='InitializeParticle'
SLOW=12.0   # the preview plays this many times slower, repeating every 6 seconds
def trail(sy,test):
    T=SLOW if test else 1.0
    if test:   # fake swing around the origin: a 0.22 s sweep
        AGE='(frac(Emitter.Age / 6.0) * 6.0 / %s)'%T; x='saturate(%s / 0.22)'%AGE; th='(-1.9 + 3.9 * %s * %s * (3.0 - 2.0 * %s))'%(x,x,x)
        DIR='normalize(float3(cos(%s), sin(%s), 0.35 * sin(%s)))'%(th,th,th)
        OFF='%s * (160.0 - User.BladeLength * 0.5)'%DIR
        SP=lambda k:'%s * (160.0 - User.BladeLength * %s)'%(DIR,k)
        ON='(%s < 0.22 ? 1 : 0)'%AGE
    else:
        # hilt to tip. Kept on the emitter, because Unreal smooths emitter values between frames like the position; the owner's rotation it does not (gives steps)
        DIR='normalize(Emitter.BladeDir)'; OFF='%s * User.BladeLength * -0.5'%DIR
        SP=lambda k:'%s * User.BladeLength * -%s'%(DIR,k); ON='1'
    # --- the slash
    e=Em(sy,'Slash','Minimal'); e.blade_dir()
    c(N+'RemoveRenderer',rendererToRemove=e.r(rendererIndex=0)); c(N+'AddRenderer',newRendererLocation=e.r(),rendererClass=ref('/Script/Niagara.NiagaraRibbonRendererProperties'))
    # Never set InterpolatedSpawnMode from a script: the emitter flag and the script type stop matching and Unreal crashes (2026-12-25).
    e.put(EU,'EmitterState','Life Cycle Mode',en(LCM,'NewEnumerator1')); e.put(EU,'EmitterState','Loop Behavior',en(LOOP,'NewEnumerator0'))
    e.ensure(EU,'Emitter/SpawnRate'); e.put(EU,'SpawnRate','SpawnRate',hl('90.0 * %s / %s'%(ON,T)) if test else fl(90.0))
    e.put(PS,I,'Lifetime',hl('User.TrailLife * %s'%T) if test else lk('User.TrailLife','f'))
    e.put(PS,I,'UsePositionOffset',bo(True)); e.put(PS,I,'Position Offset Coordinate Space',en(SPACE,'Simulation')); e.put(PS,I,'Position Offset',hl(OFF))
    e.put(PS,I,'Ribbon Width Mode',en(UN,'NewEnumerator1')); e.put(PS,I,'Ribbon Width',hl('User.BladeLength + Emitter.Age * 0.00001'))
    e.put(PS,I,'Ribbon Facing Mode',en(UN,'NewEnumerator1')); e.put(PS,I,'Ribbon Facing Vector',hl(DIR))
    e.drop(PU,'SolveForcesAndVelocity')
    e.params(PS,Color=('col','float4(User.Color.rgb, 1.0)'))
    e.params(PU,Color=('col','float4(User.Color.rgb, 1.0 - Particles.NormalizedAge)'))
    uv=dict(leadingEdgeMode='SmoothTransition',trailingEdgeMode='SmoothTransition',bEnablePerParticleUOverride=False,bEnablePerParticleVRangeOverride=False,offset={'x':0,'y':0},scale={'x':1,'y':1})
    e.rend(Material=ref(F+'M_FX_NebulaTrail.M_FX_NebulaTrail'),FacingMode='CustomSideVector',UV0Settings=dict(uv,distributionMode='ScaledUniformly',tilingLength=100),
        UV1Settings=dict(uv,distributionMode='TiledFromStartOverRibbonLength',tilingLength=160),TessellationMode='Custom',TessellationFactor=16,bUseConstantFactor=False,TessellationAngle=4,bCastShadows=False,bUseGeometryNormals=False)
    # --- star specks and wisps left behind
    for nm,rate,life,size,mix,spd in (('StarSpecks','User.SparkRate','lerp(0.22, 0.5, rand(1.0))','lerp(4.0, 11.0, pow(rand(1.0), 3.0))','float4(1, 0.35, 0, 0)','60'),
                                      ('Wisps','User.SparkRate * 0.35','lerp(0.25, 0.42, rand(1.0))','lerp(26.0, 52.0, rand(1.0))','float4(0, 0.06, 0.9, rand(1.0))','35')):
        e=Em(sy,nm,'Minimal'); e.blade_dir()
        e.put(EU,'EmitterState','Life Cycle Mode',en(LCM,'NewEnumerator1')); e.put(EU,'EmitterState','Loop Behavior',en(LOOP,'NewEnumerator0'))
        m='SpawnRate'; e.ensure(EU,'Emitter/SpawnRate'); e.ensure(PU,'Solvers/SolveForcesAndVelocity')
        e.put(EU,m,'SpawnRate',hl('%s * %s / %s'%(rate,ON,T)))
        e.put(PS,I,'Lifetime',hl('(%s) * %s'%(life,T)))
        e.put(PS,I,'UsePositionOffset',bo(True)); e.put(PS,I,'Position Offset Coordinate Space',en(SPACE,'Simulation')); e.put(PS,I,'Position Offset',hl(SP('(rand(1.0) * 0.85)')))
        e.params(PS,Velocity=('v3','%s * %s * rand(1.0) + (rand(float3(1, 1, 1)) - 0.5) * %s'%(DIR,float(spd)/T,float(spd)/T)),StartSize=('f',size),SpriteRotation=('f','rand(1.0) * 360.0' if nm=='Wisps' else '(rand(1.0) - 0.5) * 40.0'),
                 DynamicMaterialParameter=('v4',mix))
        grow='(1.0 - Particles.NormalizedAge * Particles.NormalizedAge)' if nm=='StarSpecks' else '(0.7 + 0.7 * Particles.NormalizedAge)'
        e.params(PU,Color=('col','float4(User.Color.rgb, 1.0 - Particles.NormalizedAge)'),SpriteSize=('v2','float2(1, 1) * Particles.StartSize * '+grow))
        e.rend(Material=ref(F+'M_FX_NebulaSprite.M_FX_NebulaSprite'),bCastShadows=False)

HIT_VARS=[('Color','col',RED,'Main color of the hit. Everything else follows from it.'),('Size','f',{'value':1.0},'Makes the whole hit bigger or smaller.')]
def hit(sy,crit,test,at=(0,0,0),pre=''):
    """A starseed star flashes, wisps puff out and star specks fly. Crits: bigger, a second star turned by half a point, more specks."""
    T=SLOW if test else 1.0
    SC='(User.Size * Engine.Owner.Scale.x)' if not test else '1.0'
    ball='normalize(rand(float3(2, 2, 2)) - 1.0 + float3(0.001, 0, 0))'
    k=1.0 if not crit else 1.6
    #        name      count life                              start size                        size over age (x = age 0..1)                            speed  drag material mix (star, glow, puff, offset)      turn                     toward camera
    rows=[('Glow',      1,'0.12',                             '%.1f'%(130*k),                    '(0.7 + 0.5 * x)',                                     None,  0,  'float4(0, %.2f, 0, 0)'%(.55 if not crit else .8), '0.0',               20),
          ('Star',      1,'%.2f'%(.16 if not crit else .22),  '%.1f'%(105*k),                    '(0.55 + 0.6 * (1.0 - (1.0 - x) * (1.0 - x)))',        None,  0,  'float4(1, 0, 0, 0)',                              '(rand(1.0) - 0.5) * 24.0', 26),
          ('Wisps',     5 if not crit else 9,'lerp(0.26, 0.42, rand(1.0))','lerp(28.0, 52.0, rand(1.0)) * %.2f'%(1+(k-1)*.6),'(0.6 + 0.9 * x)',      150*k,  6,  'float4(0, 0.05, 0.9, rand(1.0))',                 'rand(1.0) * 360.0',        12),
          ('StarSpecks',9 if not crit else 20,'lerp(0.22, 0.48, rand(1.0))','lerp(4.0, 12.0, pow(rand(1.0), 2.0)) * %.2f'%(1+(k-1)*.5),'(1.0 - x * x)',420*k,  5,  'float4(1, 0.35, 0, 0)',                           '(rand(1.0) - 0.5) * 40.0', 16)]
    if crit: rows.insert(2,('StarTurned',1,'0.17','%.1f'%(80*k),'(0.4 + 0.9 * x)',None,0,'float4(0.7, 0, 0, 0)','22.5',24))
    for nm,n,life,size,grow,spd,drag,mix,turn,cam in rows:
        e=Em(sy,pre+nm,'Minimal')
        e.put(EU,'EmitterState','Life Cycle Mode',en(LCM,'NewEnumerator1')); e.put(EU,'EmitterState','Loop Behavior',en(LOOP,'NewEnumerator0' if test else 'NewEnumerator1'))
        e.put(EU,'EmitterState','Loop Duration',fl(6.0 if test else 0.6))
        m=e.add(EU,'Emitter/SpawnBurst_Instantaneous'); e.put(EU,m,'Spawn Count',it(n))
        e.put(PS,I,'Lifetime',hl('(%s) * %s'%(life,T)))
        if test: e.put(PS,I,'UsePositionOffset',bo(True)); e.put(PS,I,'Position Offset',hl('float3(%s, %s, %s)'%at))
        p=dict(StartSize=('f','%s * %s'%(size,SC)),SpriteRotation=('f',turn),DynamicMaterialParameter=('v4',mix),CameraOffset=('f','%d.0'%cam))
        if spd: p['Velocity']=('v3','%s * %.2f * lerp(0.35, 1.0, rand(1.0)) * %s'%(ball,spd/T,SC))
        e.params(PS,**p)
        u=dict(Color=('col','float4(User.Color.rgb, 1.0 - Particles.NormalizedAge)'),SpriteSize=('v2','float2(1, 1) * Particles.StartSize * '+grow.replace('x','Particles.NormalizedAge')))
        if spd: u['Velocity']=('v3','Particles.Velocity * saturate(1.0 - %.3f * Engine.DeltaTime)'%(drag/T))
        e.params(PU,**u)
        if spd: e.ensure(PU,'Solvers/SolveForcesAndVelocity')
        e.rend(Material=ref(F+'M_FX_NebulaSprite.M_FX_NebulaSprite'),bCastShadows=False)

WHITE={'r':1.0,'g':1.0,'b':1.0,'a':1.0}
def burst(sy,crit,test,at=(0,0,0),pre=''):
    """Spike burst (user's reference, 2026-12-25): thin needles of uneven length out of a hot center.
    Normal: white, the same for every weapon. Crit: bigger, in the weapon's nebula color, with the starseed star in the middle and nebula wisps."""
    T=SLOW if test else 1.0
    SC='(User.Size * Engine.Owner.Scale.x)' if not test else '1.0'
    n,L,life=(18,96.0,.24) if not crit else (30,135.0,.30)
    CAM=120   # drawn this many cm closer to the camera, so the player's body doesn't hide it
    ball='normalize(rand(float3(2, 2, 2)) - 1.0 + float3(0.001, 0, 0))'
    X='Particles.NormalizedAge'
    def base(nm,count,lf):
        e=Em(sy,pre+nm,'Minimal')
        e.put(EU,'EmitterState','Life Cycle Mode',en(LCM,'NewEnumerator1')); e.put(EU,'EmitterState','Loop Behavior',en(LOOP,'NewEnumerator0' if test else 'NewEnumerator1'))
        e.put(EU,'EmitterState','Loop Duration',fl(6.0 if test else 0.6))
        m=e.add(EU,'Emitter/SpawnBurst_Instantaneous'); e.put(EU,m,'Spawn Count',it(count))
        e.put(PS,I,'Lifetime',hl('(%s) * %s'%(lf,T)))
        if test: e.put(PS,I,'UsePositionOffset',bo(True)); e.put(PS,I,'Position Offset',hl('float3(%s, %s, %s)'%at))
        return e
    COL=('col','float4(User.Color.rgb, 1.0 - %s)'%X)
    # White needles get a gray edge and no glow around them, or they vanish on bright floors.
    # --- the needles: spread evenly around the circle, then shaken, a few long ones and many short ones
    e=base('Spikes',n,'%.3f * lerp(0.7, 1.0, rand(1.0))'%life)
    e.params(PS,StartSize=('f','%.1f * lerp(0.32, 1.0, pow(rand(1.0), 1.5)) * %s'%(L,SC)),SpriteRotation=('f','(float(Particles.UniqueID) + rand(1.0) * 0.95) * %.4f'%(360.0/n)),
             DynamicMaterialParameter=('v4','float4(1, %s, rand(1.0))'%('0.55, 0' if not crit else '1.6, 0.9')),CameraOffset=('f','%d.0'%CAM))
    e.params(PU,Color=COL,SpriteSize=('v2','float2((Particles.StartSize * 0.15 + %s) * (1.0 - 0.55 * %s), Particles.StartSize * (0.6 + 0.4 * (1.0 - pow(1.0 - %s, 3.0))))'%('9.0' if not crit else '6.0',X,X)))
    e.rend(Material=ref(F+'M_FX_Spike.M_FX_Spike'),PivotInUVSpace={'x':0.5,'y':1.0},bCastShadows=False)
    # --- round sprites
    k=1.0 if not crit else 1.7
    rows=[('Glow',1,'%.2f'%(.12 if not crit else .2),'%.1f'%(80*k),'(0.8 + 0.4 * x)',None,0,'float4(0, %s, 0, 0)'%('0.7' if not crit else '1.0'),'0.0',CAM-4),
          ('StarSpecks',6 if not crit else 16,'lerp(0.18, 0.36, rand(1.0))','lerp(3.0, 8.0, pow(rand(1.0), 2.0)) * %.2f'%(1+(k-1)*.6),'(1.0 - x * x)',430*k,5,'float4(1, 0.35, 0, 0)','(rand(1.0) - 0.5) * 40.0',CAM)]
    if crit: rows+=[('Wisps',7,'lerp(0.26, 0.42, rand(1.0))','lerp(34.0, 62.0, rand(1.0))','(0.6 + 0.9 * x)',230,6,'float4(0, 0.05, 0.9, rand(1.0))','rand(1.0) * 360.0',CAM-8),
                    ('Star',1,'0.26','88.0','(0.6 + 0.5 * (1.0 - (1.0 - x) * (1.0 - x)))',None,0,'float4(1, 0, 0, 0)','(rand(1.0) - 0.5) * 16.0',CAM+6)]
    for nm,cnt,lf,size,grow,spd,drag,mix,turn,cam in rows:
        e=base(nm,cnt,lf)
        p=dict(StartSize=('f','%s * %s'%(size,SC)),SpriteRotation=('f',turn),DynamicMaterialParameter=('v4',mix),CameraOffset=('f','%d.0'%cam))
        if spd: p['Velocity']=('v3','%s * %.2f * lerp(0.35, 1.0, rand(1.0)) * %s'%(ball,spd/T,SC))
        e.params(PS,**p)
        u=dict(Color=COL,SpriteSize=('v2','float2(1, 1) * Particles.StartSize * '+grow.replace('x',X)))
        if spd: u['Velocity']=('v3','Particles.Velocity * saturate(1.0 - %.3f * Engine.DeltaTime)'%(drag/T))
        e.params(PU,**u)
        if spd: e.ensure(PU,'Solvers/SolveForcesAndVelocity')
        e.rend(Material=ref(F+'M_FX_NebulaSprite.M_FX_NebulaSprite'),bCastShadows=False)

QUAT='normalize(float4(0.0, -Particles.Dir.z, Particles.Dir.y, 1.0001 + Particles.Dir.x))'   # turns +X toward Dir
def burst3d(sy,crit):
    """The hit with real depth (user: the flat burst "looks flat", 2026-12-25). Lessons from the SlashHitVFX pack (NS_Hit_Sword, _Stick, _Fist): many layers with different
    lifetimes, a blinding short flash that blooms, lots of tiny sparks that really fly and slow down, smoke a moment later. Added here: 3D needles, chips and ring.
    +X of the effect points at the attacker, so the needles lean out of the enemy instead of into it."""
    SC='(User.Size * Engine.Owner.Scale.x)'; X='Particles.NormalizedAge'; k=1.5 if not crit else 2.1   # user, 2026-12-25: hits were not noticeable (was 1.0 / 1.45)
    CAM=110   # everything is drawn this much closer to the camera (the 3D shapes: CameraOffset in M_FX_HitMesh)
    OUT='Engine.Owner.SystemXAxis'
    ball='(rand(float3(2, 2, 2)) - 1.0 + float3(0.001, 0, 0))'
    COL=('col','float4(User.Color.rgb, 1.0 - %s)'%X)
    slow=lambda d:('v3','Particles.Velocity * saturate(1.0 - %.2f * Engine.DeltaTime)'%d)
    def base(nm,count,life,at=0.0):
        e=Em(sy,nm,'Minimal')
        e.put(EU,'EmitterState','Life Cycle Mode',en(LCM,'NewEnumerator1')); e.put(EU,'EmitterState','Loop Behavior',en(LOOP,'NewEnumerator1')); e.put(EU,'EmitterState','Loop Duration',fl(0.8))
        m=e.add(EU,'Emitter/SpawnBurst_Instantaneous'); e.put(EU,m,'Spawn Count',it(count))
        if at: e.put(EU,m,'Spawn Time',fl(at))
        e.put(PS,I,'Lifetime',hl(life)); return e
    mesh=lambda n: dict(meshes=[{'mesh':ref(F+n+'.'+n)}],bCastShadows=False)
    # 1. flash: so bright that it blooms, gone at once
    for nm,size,b,lf in (('Flash',120,3.2,.07),('Halo',230,.4,.16)):
        e=base(nm,1,'%.2f'%(lf*(1 if not crit else 1.3)))
        e.params(PS,StartSize=('f','%.1f * %s'%(size*k,SC)),DynamicMaterialParameter=('v4','float4(0, %.2f, 0, 0)'%(b*(1 if not crit else 1.5))),CameraOffset=('f','%d.0'%(CAM-10)))
        e.params(PU,Color=COL,SpriteSize=('v2','float2(1, 1) * Particles.StartSize * (0.8 + 0.4 * %s)'%X)); e.rend(Material=ref(F+'M_FX_NebulaSprite.M_FX_NebulaSprite'),bCastShadows=False)
    # 1b. dark smoke behind it for a moment, so white and pale colors also stand out on a bright floor
    e=base('Backing',6 if not crit else 9,'lerp(0.2, 0.32, rand(1.0))' if not crit else 'lerp(0.26, 0.4, rand(1.0))')
    e.params(PS,Dir=('v3','normalize(%s)'%ball))
    e.params(PS,StartSize=('f','lerp(70.0, 105.0, rand(1.0)) * %.2f * %s'%(k/1.5,SC)),SpriteRotation=('f','rand(1.0) * 360.0'),Velocity=('v3','Particles.Dir * lerp(120.0, 330.0, rand(1.0)) * %.2f * %s'%(k/1.5,SC)),
             DynamicMaterialParameter=('v4','float4(0, 0, 2.2, rand(1.0))'),CameraOffset=('f','%d.0'%(CAM-60)))
    e.params(PU,Color=('col','float4(User.Color.rgb * %s, 1.0 - %s)'%('0.02' if not crit else '0.05',X)),SpriteSize=('v2','float2(1, 1) * Particles.StartSize * (0.7 + 0.6 * %s)'%X),Velocity=slow(7))
    e.ensure(PU,'Solvers/SolveForcesAndVelocity'); e.rend(Material=ref(F+'M_FX_NebulaSprite.M_FX_NebulaSprite'),bCastShadows=False)
    # 2. needles in all directions, some right at the camera
    n,L,lf=(22,165.0,.32) if not crit else (36,240.0,.42)
    e=base('Needles',n,'%.2f * lerp(0.65, 1.0, rand(1.0))'%lf)
    e.params(PS,Dir=('v3','normalize(normalize(%s) + %s * 0.5)'%(ball,OUT)))
    e.params(PS,StartSize=('f','%.4f * lerp(0.35, 1.0, pow(rand(1.0), 1.4)) * %s'%(L/100,SC)),MeshOrientation=('q',QUAT),Velocity=('v3','Particles.Dir * %.1f * %s'%(150*k,SC)),
             DynamicMaterialParameter=('v4','float4(%s, 1, %s, rand(1.0))'%(('0.9','1.0') if not crit else ('0.45','1.1'))))
    e.params(PU,Color=COL,Scale=('v3','float3(0.5 + 0.5 * (1.0 - pow(1.0 - {0}, 4.0)), 1.0 - 0.7 * {0}, 1.0 - 0.7 * {0}) * Particles.StartSize'.format(X)),Velocity=slow(7))
    e.ensure(PU,'Solvers/SolveForcesAndVelocity'); e.swap('Mesh',**mesh('SM_FX_Spike'))
    # 3. shockwave ring(s), tilted
    e=base('Ring',1 if not crit else 2,'%.2f * lerp(0.8, 1.0, rand(1.0))'%(.22 if not crit else .3))
    e.params(PS,Dir=('v3','normalize(%s + %s * %s)'%(OUT,ball,'0.45' if not crit else '0.75')))
    e.params(PS,StartSize=('f','%.2f * lerp(0.85, 1.1, rand(1.0)) * %s'%(1.35*k,SC)),MeshOrientation=('q',QUAT),DynamicMaterialParameter=('v4','float4(%s, 0, %s, rand(1.0))'%(('0.5','0.9') if not crit else ('0.2','1.0'))))
    e.params(PU,Color=COL,Scale=('v3','float3(1.0 - 0.7 * {0}, 1, 1) * Particles.StartSize * (0.25 + 0.75 * (1.0 - pow(1.0 - {0}, 3.0)))'.format(X))); e.swap('Mesh',**mesh('SM_FX_Ring'))
    # 4. crystal chips that tumble and fall
    e=base('Chips',7 if not crit else 15,'lerp(0.35, 0.6, rand(1.0))')
    e.params(PS,Dir=('v3','normalize(normalize(%s) + %s * 0.6 + float3(0, 0, 0.35))'%(ball,OUT)),Axis=('v3','normalize(%s)'%ball),Spin=('f','lerp(6.0, 16.0, rand(1.0))'))
    e.params(PS,StartSize=('f','lerp(0.35, 1.0, pow(rand(1.0), 2.0)) * %s'%SC),Velocity=('v3','Particles.Dir * lerp(180.0, 430.0, rand(1.0)) * %.2f * %s'%(k,SC)),DynamicMaterialParameter=('v4','float4(%s, 1, 1.1, rand(1.0))'%('0.6' if not crit else '0.35')))
    e.params(PU,Color=COL,MeshOrientation=('q','float4(Particles.Axis * sin(Particles.Age * Particles.Spin), cos(Particles.Age * Particles.Spin))'),Scale=('v3','float3(1, 1, 1) * Particles.StartSize * (1.0 - {0} * {0})'.format(X)),
             Velocity=('v3','Particles.Velocity * saturate(1.0 - 2.5 * Engine.DeltaTime) + float3(0, 0, -900) * Engine.DeltaTime'))
    e.ensure(PU,'Solvers/SolveForcesAndVelocity'); e.swap('Mesh',**mesh('SM_FX_Shard'))
    # 5. fine sparks: fast, thin, slowing down hard; the last few hang in the air
    e=base('Sparks',40 if not crit else 80,'lerp(0.12, %s, pow(rand(1.0), 2.0))'%('0.45' if not crit else '0.6'))
    e.params(PS,Dir=('v3','normalize(normalize(%s) + %s * 0.35)'%(ball,OUT)))
    e.params(PS,StartSize=('f','lerp(9.0, 26.0, rand(1.0)) * %s'%SC),Velocity=('v3','Particles.Dir * lerp(250.0, 1150.0, rand(1.0)) * %.2f * %s'%(k,SC)),
             DynamicMaterialParameter=('v4','float4(1, 2.0, 0.6, rand(1.0))'),CameraOffset=('f','%d.0'%CAM))
    e.params(PU,Color=COL,SpriteSize=('v2','float2(3.2 - 1.8 * {0}, clamp(length(Particles.Velocity) * 0.045, 3.0, Particles.StartSize))'.format(X)),
             Velocity=('v3','Particles.Velocity * saturate(1.0 - 8.0 * Engine.DeltaTime) + float3(0, 0, -160) * Engine.DeltaTime'))
    e.ensure(PU,'Solvers/SolveForcesAndVelocity'); e.rend(Material=ref(F+'M_FX_Spike.M_FX_Spike'),Alignment='VelocityAligned',bCastShadows=False)
    # 6. a moment later: nebula mist behind it all
    e=base('Mist',5 if not crit else 10,'lerp(0.3, 0.55, rand(1.0))',.04)
    e.params(PS,Dir=('v3','normalize(%s)'%ball))
    e.params(PS,StartSize=('f','lerp(34.0, 62.0, rand(1.0)) * %.2f * %s'%(k,SC)),SpriteRotation=('f','rand(1.0) * 360.0'),Velocity=('v3','Particles.Dir * lerp(60.0, 200.0, rand(1.0)) * %.2f * %s'%(k,SC)),
             DynamicMaterialParameter=('v4','float4(0, 0, %s, rand(1.0))'%('0.45' if not crit else '0.95')),CameraOffset=('f','%d.0'%(CAM-45)))
    e.params(PU,Color=COL,SpriteSize=('v2','float2(1, 1) * Particles.StartSize * (0.6 + 0.9 * %s)'%X),Velocity=slow(6))
    e.ensure(PU,'Solvers/SolveForcesAndVelocity'); e.rend(Material=ref(F+'M_FX_NebulaSprite.M_FX_NebulaSprite'),bCastShadows=False)
    if crit:
        # 7. the starseed star, so a crit also has its own shape on white weapons
        e=base('Star',1,'0.38')
        e.params(PS,StartSize=('f','165.0 * %s'%SC),SpriteRotation=('f','(rand(1.0) - 0.5) * 16.0'),DynamicMaterialParameter=('v4','float4(1.2, 0, 0, 0)'),CameraOffset=('f','%d.0'%(CAM+12)))
        e.params(PU,Color=COL,SpriteSize=('v2','float2(1, 1) * Particles.StartSize * (0.55 + 0.55 * (1.0 - (1.0 - {0}) * (1.0 - {0})))'.format(X))); e.rend(Material=ref(F+'M_FX_NebulaSprite.M_FX_NebulaSprite'),bCastShadows=False)
        # 8. light on the enemy and the floor (no shadows)
        e=base('Light',1,'0.16')
        e.params(PS,LightRadius=('f','420.0 * %s'%SC)); e.params(PU,Color=('col','float4(User.Color.rgb * 8.0 * (1.0 - {0}) * (1.0 - {0}), 1.0)'.format(X))); e.swap('Light',bAlphaScalesBrightness=False)

AURA_VARS=lambda amount,size,bright: [('Color','col',RED,'Main color of the aura. The game sets it from FX Color in DT_WeaponDataCPP.'),
           ('Amount','f',{'value':amount},'How many wisps and star specks. Half the number = half as many.'),
           ('Size','f',{'value':size},'Makes every wisp and speck bigger or smaller.'),
           ('Brightness','f',{'value':bright},'How strong the wisps and the glow look. Lower it if the aura hides too much.')]
def aura(sy,fists):
    """Nebula flames on a drawn weapon (started and stopped by AWeaponBase::UpdateAuras). Weapon: born on the nebula parts of the mesh the effect is attached to
    (material slot 0 = M_Nebula on every weapon; the mesh needs Allow CPU Access and Support Uniformly Distributed Sampling). Fists: born around the knuckles.
    They keep most of the hand's speed, so they lean back while running instead of leaving a long trail behind."""
    ball='normalize(rand(float3(2, 2, 2)) - 1.0 + float3(0.001, 0, 0))'
    X='Particles.NormalizedAge'
    FADE='saturate(%s * 7.0) * (1.0 - %s * %s)'%(X,X,X)
    q,k=(.5,.8) if fists else (1.0,1.0)
    # Heavy on purpose (user, 2026-12-25: "a lot more, I want it to really cover the blade", rather too much than too little). Amount turns it down.
    #      name     per second life                              size (cm)                             size over age (width, height)                                  up  material mix (star, glow, puff, offset)                      camera
    rows=[('Glow',   26,'lerp(0.5, 0.8, rand(1.0))',  'lerp(44.0, 70.0, rand(1.0))',          'float2(1, 1) * (0.8 + 0.3 * x)',                              8, 'float4(0, 0.13 * User.Brightness, 0, 0)',                    0),
          ('Shroud', 130,'lerp(0.25, 0.42, rand(1.0))','lerp(18.0, 32.0, rand(1.0))',         'float2(1, 1) * (0.8 + 0.35 * x)',                             22,'float4(0, 0.03, 1.05 * User.Brightness, rand(1.0))',         2),
          ('Flames', 150,'lerp(0.4, 0.8, rand(1.0))', 'lerp(16.0, 34.0, rand(1.0))',          'float2(0.75 - 0.35 * x, 1.45 - 0.4 * x)',                     95,'float4(0, 0.03, 1.2 * User.Brightness, rand(1.0))',          4),
          ('Specks', 40,'lerp(0.5, 1.1, rand(1.0))',  'lerp(4.0, 11.0, pow(rand(1.0), 2.0))', 'float2(1, 1) * (1.0 - x * x)',                                60,'float4(1.2, 0.5, 0, 0)',                                     6)]
    rows=[(nm,rate*q,life,size+' * %.2f'%k,grow,up,mix,cam) for nm,rate,life,size,grow,up,mix,cam in rows]
    for nm,rate,life,size,grow,up,mix,cam in rows:
        e=Em(sy,nm,'Minimal')
        e.put(EU,'EmitterState','Life Cycle Mode',en(LCM,'NewEnumerator1')); e.put(EU,'EmitterState','Loop Behavior',en(LOOP,'NewEnumerator0'))
        e.ensure(EU,'Emitter/SpawnRate'); e.put(EU,'SpawnRate','SpawnRate',hl('%d.0 * User.Amount'%rate))
        e.put(PS,I,'Lifetime',hl(life))
        if fists:
            e.put(PS,I,'UsePositionOffset',bo(True)); e.put(PS,I,'Position Offset Coordinate Space',en(SPACE,'Simulation')); e.put(PS,I,'Position Offset',hl('%s * lerp(2.0, 6.5, rand(1.0))'%ball))
        else:
            m=e.add(PS,'Spawn/Location/StaticMeshLocation')
            e.put(PS,m,'Static Mesh',{'struct':ref(E+'DataInterface'),'value':{'propertyValues':json.dumps({'sourceMode':'Default','previewMesh':ref(SWORD),'sectionFilter':{'allowedMaterialSlots':[0]},'bCaptureTransformsPerFrame':True})}})
            e.put(PS,m,'Triangle Sampling Mode',en('/Niagara/Enums/StaticMesh/ENiagara_StaticTriangleMode.ENiagara_StaticTriangleMode','NewEnumerator1'))   # Random (Section Filter)
        e.params(PS,Velocity=('v3','{0} * min(1.0, 550.0 / max(length({0}), 1.0)) + float3(0, 0, {1:.1f}) * lerp(0.6, 1.4, rand(1.0)) + {2} * {3:.1f}'.format('Engine.Owner.Velocity * 0.85',up,ball,up*.22)))
        e.params(PS,StartSize=('f','%s * User.Size'%size),SpriteRotation=('f','(rand(1.0) - 0.5) * 40.0' if nm in ('Specks','Flames') else 'rand(1.0) * 360.0'),
                 DynamicMaterialParameter=('v4',mix),CameraOffset=('f','%d.0'%cam))
        e.params(PU,Color=('col','float4(User.Color.rgb, %s)'%FADE),SpriteSize=('v2','Particles.StartSize * '+re.sub(r'\bx\b',X,grow)),
                 Velocity=('v3','Particles.Velocity * saturate(1.0 - 1.2 * Engine.DeltaTime)'))
        e.ensure(PU,'Solvers/SolveForcesAndVelocity')
        e.rend(Material=ref(F+'M_FX_NebulaSprite.M_FX_NebulaSprite'),bCastShadows=False)
SWORD='/Game/items/Weapons/Rogue_Weapons/SM_AstralSword.SM_AstralSword'

COOL={'r':0.93,'g':0.97,'b':1.0,'a':1.0}
def radiant(sy,crit):
    """The hits since 2026-12-25 (user: light and color like the asset pack, blending color ranges instead of flat). Everything uses M_FX_Radiant, which turns heat into
    white > light > main > deep color of the weapon. The burst is an animated picture (T_FX_Radiant, 16 frames), so it opens, lets go of the center and breaks up."""
    SC='(User.Size * Engine.Owner.Scale.x)'; X='Particles.NormalizedAge'; S=290.0 if not crit else 350.0; k=S/290.0
    W='max(%s * 1.25, 0.35)'%SC   # thickness of the sparks: follows Size, but never thinner than you can see
    CAM=110; OUT='Engine.Owner.SystemXAxis'
    ball='(rand(float3(2, 2, 2)) - 1.0 + float3(0.001, 0, 0))'
    COL=('col','float4(User.Color.rgb, 1.0 - %s)'%X)
    out='(1.0 - pow(1.0 - %s, 3.0))'%X
    def base(nm,count,life,at=0.0):
        e=Em(sy,nm,'Minimal')
        e.put(EU,'EmitterState','Life Cycle Mode',en(LCM,'NewEnumerator1')); e.put(EU,'EmitterState','Loop Behavior',en(LOOP,'NewEnumerator1')); e.put(EU,'EmitterState','Loop Duration',fl(0.8))
        m=e.add(EU,'Emitter/SpawnBurst_Instantaneous'); e.put(EU,m,'Spawn Count',it(count))
        if at: e.put(EU,m,'Spawn Time',fl(at))
        e.put(PS,I,'Lifetime',hl(life)); return e
    mat=lambda e,**p: e.rend(Material=ref(F+'M_FX_Radiant.M_FX_Radiant'),bCastShadows=False,**p)
    def card(nm,at,life,size,kind,heat,bright,grow,cam,count=1,squash='1.0',turn='rand(1.0) * 360.0'):
        """flat pictures that face the camera"""
        e=base(nm,count,life,at)
        e.params(PS,StartSize=('f','%s * %s'%(size,SC)),Squash=('f',squash),SpriteRotation=('f',turn),CameraOffset=('f','%d.0'%cam),
                 DynamicMaterialParameter=('v4','float4(%d, %s, %s, rand(1.0))'%(kind,heat,bright)))
        e.params(PU,Color=COL,SpriteSize=('v2','float2(1.0, Particles.Squash) * Particles.StartSize * %s'%grow)); mat(e)
    # behind everything: smoke in the darkest color, so the bright parts stand out on any floor
    e=base('Smoke',6 if not crit else 10,'lerp(0.26, 0.5, rand(1.0))')
    e.params(PS,Dir=('v3','normalize(%s)'%ball))
    e.params(PS,StartSize=('f','lerp(70.0, 120.0, rand(1.0)) * %.2f * %s'%(k,SC)),SpriteRotation=('f','rand(1.0) * 360.0'),Velocity=('v3','Particles.Dir * lerp(90.0, 280.0, rand(1.0)) * %.2f * %s'%(k,SC)),
             DynamicMaterialParameter=('v4','float4(6, lerp(0.35, 0.95, rand(1.0)), 0.8, rand(1.0))'),CameraOffset=('f','%d.0'%(CAM-55)))
    e.params(PU,Color=COL,SpriteSize=('v2','float2(1, 1) * Particles.StartSize * (0.6 + 0.8 * %s)'%out),Velocity=('v3','Particles.Velocity * saturate(1.0 - 6.0 * Engine.DeltaTime)'))
    e.ensure(PU,'Solvers/SolveForcesAndVelocity'); mat(e)
    # the flash: gone after a few frames
    card('Glow',0,'0.09' if not crit else '0.12','%.0f'%(S*1.05),5,'1.5','1.1','(0.8 + 0.3 * %s)'%X,CAM-10)
    # thin lens streak across the hit
    card('Streak',0,'0.13' if not crit else '0.17','%.0f'%(S*1.45),4,'0.95','1.2','(0.7 + 0.3 * %s) * float2(0.022, 1.0)'%out,CAM+4,count=1 if not crit else 2,turn='90.0 + (rand(1.0) - 0.5) * 24.0')
    # rings: tilted by squashing them
    card('Ring',.015,'0.36' if not crit else '0.42','%.0f'%(S*1.12),1,'0.95','1.0','(0.94 + 0.12 * %s)'%X,CAM+1,count=1 if not crit else 2,squash='lerp(%s, 1.0, rand(1.0))'%('0.7' if not crit else '0.5'))
    card('Wisps',.03,'0.5' if not crit else '0.6','%.0f'%(S*1.05),2,'0.8','0.9','(0.9 + 0.25 * %s)'%X,CAM-4,count=1 if not crit else 2)
    # the burst, and a smaller one right after it
    card('Burst',0,'0.34' if not crit else '0.42','%.0f'%S,0,'1.0','1.15','(0.9 + 0.12 * %s)'%out,CAM)
    card('BurstEcho',.035,'0.26' if not crit else '0.34','%.0f'%(S*(.62 if not crit else .78)),0,'0.9','1.05','(0.85 + 0.25 * %s)'%out,CAM+2)
    # fast sparks that slow down hard
    e=base('Sparks',46 if not crit else 84,'lerp(0.12, %s, pow(rand(1.0), 1.6))'%('0.4' if not crit else '0.52'))
    e.params(PS,Dir=('v3','normalize(normalize(%s) + %s * 0.35)'%(ball,OUT)))
    e.params(PS,StartSize=('f','lerp(12.0, 40.0, rand(1.0)) * %s'%SC),Velocity=('v3','Particles.Dir * lerp(320.0, 1350.0, rand(1.0)) * %.2f * %s'%(k,SC)),
             DynamicMaterialParameter=('v4','float4(4, lerp(0.75, 1.15, rand(1.0)), 1.3, rand(1.0))'),CameraOffset=('f','%d.0'%(CAM+3)))
    e.params(PU,Color=COL,SpriteSize=('v2','float2((6.5 - 3.5 * {0}) * {1}, clamp(length(Particles.Velocity) * 0.05, 5.0 * {1}, max(Particles.StartSize, 5.0 * {1})))'.format(X,W)),
             Velocity=('v3','Particles.Velocity * saturate(1.0 - 7.5 * Engine.DeltaTime) + float3(0, 0, -160) * %s * Engine.DeltaTime'%SC))
    e.ensure(PU,'Solvers/SolveForcesAndVelocity'); mat(e,Alignment='VelocityAligned')
    # small embers that hang in the air and swirl
    e=base('Embers',26 if not crit else 48,'lerp(0.4, %s, rand(1.0))'%('0.8' if not crit else '1.0'))
    e.params(PS,Dir=('v3','normalize(%s)'%ball),Swirl=('v3','rand(float3(6.28, 6.28, 6.28))'))
    e.params(PS,StartSize=('f','lerp(3.0, 7.5, pow(rand(1.0), 2.0)) * %s'%SC),Velocity=('v3','Particles.Dir * lerp(80.0, 520.0, rand(1.0)) * %.2f * %s'%(k,SC)),
             DynamicMaterialParameter=('v4','float4(4, 1.1, 1.3, rand(1.0))'),CameraOffset=('f','%d.0'%(CAM-20)))
    e.params(PU,Color=COL,SpriteSize=('v2','float2(1.0, 1.4 + length(Particles.Velocity) * 0.006) * Particles.StartSize * max(1.0, 0.28 / max(%s, 0.01))'%SC),
             Velocity=('v3','Particles.Velocity * saturate(1.0 - 4.0 * Engine.DeltaTime) + (sin(Particles.Swirl + Particles.Age * float3(9.0, 11.0, 7.0)) * 420.0 + float3(0, 0, -60)) * %s * Engine.DeltaTime'%SC))
    e.ensure(PU,'Solvers/SolveForcesAndVelocity'); mat(e,Alignment='VelocityAligned')
    if crit:
        card('Star',0,'0.36','150',3,'1.0','1.5','(0.5 + 0.6 * %s)'%out,CAM+14,turn='(rand(1.0) - 0.5) * 16.0')
        e=base('Light',1,'0.18')
        e.params(PS,LightRadius=('f','420.0 * %s'%SC)); e.params(PU,Color=('col','float4(User.Color.rgb * 8.0 * (1.0 - {0}) * (1.0 - {0}), 1.0)'.format(X))); e.swap('Light',bAlphaScalesBrightness=False)

def make(name,uservars,*parts):
    sy=fresh(name,uservars)
    for p in parts: p(sy)
    return finish(sy)
if __name__=='__main__':
    json.dump({'NS_Astral_Trail':json.loads(json.dumps(make('NS_Astral_Trail',TRAIL_VARS,lambda s:trail(s,False)))),
               'NS_Astral_Hit':json.loads(json.dumps(make('NS_Astral_Hit',HIT_VARS,lambda s:hit(s,False,False)))),
               'NS_Astral_Hit_Crit':json.loads(json.dumps(make('NS_Astral_Hit_Crit',HIT_VARS,lambda s:hit(s,True,False)))),
               'NS_Hit_Burst':json.loads(json.dumps(make('NS_Hit_Burst',[(HIT_VARS[0][0],'col',WHITE,HIT_VARS[0][3]),HIT_VARS[1]],lambda s:burst(s,False,False)))),
               'NS_Astral_CritBurst':json.loads(json.dumps(make('NS_Astral_CritBurst',HIT_VARS,lambda s:burst(s,True,False)))),
               'NS_Hit_Burst_3D':json.loads(json.dumps(make('NS_Hit_Burst_3D',[(HIT_VARS[0][0],'col',WHITE,HIT_VARS[0][3]),HIT_VARS[1]],lambda s:burst3d(s,False)))),
               'NS_Astral_CritBurst_3D':json.loads(json.dumps(make('NS_Astral_CritBurst_3D',[HIT_VARS[0],('Size','f',{'value':0.7},HIT_VARS[1][3])],lambda s:burst3d(s,True)))),
               'NS_Hit_Radiant':json.loads(json.dumps(make('NS_Hit_Radiant',[(HIT_VARS[0][0],'col',COOL,HIT_VARS[0][3]),('Size','f',{'value':0.16},HIT_VARS[1][3])],lambda s:radiant(s,False)))),
               'NS_Astral_Crit_Radiant':json.loads(json.dumps(make('NS_Astral_Crit_Radiant',[HIT_VARS[0],('Size','f',{'value':0.15},HIT_VARS[1][3])],lambda s:radiant(s,True)))),
               'NS_Astral_Aura':json.loads(json.dumps(make('NS_Astral_Aura',AURA_VARS(1.0,1.0,1.0),lambda s:aura(s,False)))),
               'NS_Astral_Aura_Fists':json.loads(json.dumps(make('NS_Astral_Aura_Fists',AURA_VARS(1.0,1.0,1.0),lambda s:aura(s,True))))},open(sys.argv[1]+'/effects.json','w'))
