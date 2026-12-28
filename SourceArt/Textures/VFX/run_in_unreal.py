"""Runs the steps of effects.json inside Unreal (Unreal MCP > ProgrammaticToolset > execute_tool_script). NAMES = which effects to build.
Not a normal Python script: execute_tool only exists there. Don't run it while one of the effects is open or playing.
MODE 'build' makes the effects. Then, in separate calls, MODE 'settle' (touches one script at a time and waits for it) and MODE 'check'.
Why settle (found 2026-12-25): while many steps follow each other quickly, Unreal stores the result of a HALF finished step under the name of the finished one.
It looks right until the effect is loaded again (after a restart): sizes, directions and colors are missing. A last small change to every script, one by one, makes a clean result.
Always finish with the restart test: save, delete in the editor, put the saved .uasset back, load, wait, 'check' must be empty, AND look at it playing (check can't see an effect that doesn't start). Do it with copies in a test folder: deleting the real one could clear it from the weapon table."""
import json
N='NiagaraToolsets.NiagaraToolset_System.'
A='editor_toolset.toolsets.asset.AssetTools.'
WHERE={}      # name: path, taken from the plans (fx_paths.py decides it)
NAMES=['NS_Hit_Radiant','NS_Astral_Crit_Radiant']
MODE='build'
D='C:/Users/ariva/Documents/Unreal Projects/testbackupfolder/RougeLiteProject/SourceArt/Textures/VFX/'
def c(n,**k):
    r=json.loads(json.dumps(execute_tool(n,json.dumps(k))))
    return r['returnValue'] if 'returnValue' in r else r
def fill(x,out):
    if isinstance(x,dict): return {k:fill(v,out) for k,v in x.items()}
    if isinstance(x,list): return [fill(v,out) for v in x]
    if isinstance(x,str) and x[:1]=='$' and x[1:].isdigit(): return out[int(x[1:])]
    return x
def build(name,plan):
    sy=plan['system']; path=WHERE[name]
    if not c(A+'exists',path=path): c(N+'CreateNiagaraSystem',assetName=name,assetPath=path.rsplit('/',1)[0],templateSystem={'refPath':'/Niagara/DefaultAssets/DefaultSystem.DefaultSystem'})
    for e in c(N+'GetSystemSummary',system={'refPath':sy})['emitters']: c(N+'RemoveEmitter',emitterToRemove={'system':{'refPath':sy},'emitterName':e['emitterName']})
    out={}
    for i,(n,k) in enumerate(plan['steps']):
        k=fill(k,out)
        if n in ('drop','ensure'):
            r={'system':{'refPath':sy},'emitterName':k['emitterName'],'scriptName':k['scriptName']}
            there='"'+k['moduleName']+'"' in json.dumps(c(N+'GetScriptStackTopology',scriptRef=r))
            if n=='drop' and there: c(N+'RemoveModule',moduleToRemove=dict(r,moduleName=k['moduleName']))
            if n=='ensure' and not there: c(N+'AddModule',moduleLocationRef=r,moduleAsset={'refPath':k['asset']})
            continue
        try: a=c(n,**k)
        except Exception as ex: raise RuntimeError(name+' step '+str(i)+' '+json.dumps(k)[:500]+' :: '+str(ex)[:500])
        if isinstance(a,dict) and 'moduleName' in a: out[i]=a['moduleName']
    return len(plan['steps'])
def settle(name):
    s={'refPath':WHERE[name]+'.'+name}; n=0
    for e in c(N+'GetSystemSummary',system=s)['emitters']:
        for sc in ('ParticleSpawnScript','ParticleUpdateScript'):
            for m in c(N+'GetScriptStackInputValues',scriptRef={'system':s,'emitterName':e['emitterName'],'scriptName':sc}):
                x=[i for i in m['inputs'] if m['moduleName'].startswith('SetVariables') and 'hlslExpression' in str(i['value'])]
                if not x: continue
                v=x[0]['value']; v['value']['hlslExpression']='('+v['value']['hlslExpression']+') * 1.0'
                c(N+'SetStackInputData',stackInputRef={'system':s,'emitterName':e['emitterName'],'scriptName':sc,'moduleName':m['moduleName'],'inputNameStack':[x[0]['name']]},inputData=v)
                c(N+'GetSystemCompileState',system=s); n+=1
                break
    # The script that starts the effect too, last. Without this the crit burst didn't start at all after a reload.
    for e in c(N+'GetSystemSummary',system=s)['emitters']:
        q={'system':s,'emitterName':e['emitterName'],'scriptName':'EmitterUpdateScript'}
        for m in c(N+'GetScriptStackInputValues',scriptRef=q):
            for i in m['inputs']:
                v=i['value']
                if i['name']=='SpawnRate' and 'hlslExpression' in str(v): v['value']['hlslExpression']='('+v['value']['hlslExpression']+') * 1.0'
                elif i['name']=='Loop Duration' and ('Hit' in name or 'Crit' in name): v={'struct':{'refPath':'/Script/Niagara.NiagaraFloat'},'value':{'value':1.2}}
                else: continue
                c(N+'SetStackInputData',stackInputRef=dict(q,moduleName=m['moduleName'],inputNameStack=[i['name']]),inputData=v)
                c(N+'GetSystemCompileState',system=s); n+=1
    return n
NEED=('Color','SpriteSize','SpriteRotation','DynamicMaterial','CameraOffset','MeshOrientation','Scale','Radius','Position')
def missing(name):
    """Settings a renderer can't find. Must be empty. CameraOffset on 3D shapes is normal: M_FX_HitMesh does that itself."""
    s={'refPath':WHERE[name]+'.'+name}; bad={}
    for e in c(N+'GetSystemSummary',system=s)['emitters']:
        v=json.loads(c(N+'GetRendererData',rendererRef={'system':s,'emitterName':e['emitterName'],'rendererIndex':0})['propertyValues'])
        m=[k for k in NEED if v.get(k+'Binding',{}).get('bBindingExistsOnSource') is False and not (k=='CameraOffset' and 'Mesh' in str(e['rendererClasses']))]
        if m: bad[e['emitterName']]=m
    return bad
def run():
    if c('EditorToolset.EditorAppToolset.IsPIERunning'): return {'stop':'the game is running'}
    with open(D+'effects.json','r') as f: plans=json.loads(f.read())
    WHERE.update({n:p['system'].split('.')[0] for n,p in plans.items()})
    if MODE=='build': return {n:build(n,plans[n]) for n in NAMES}
    if MODE=='settle': return {n:settle(n) for n in NAMES}
    return {n:missing(n) for n in NAMES}
