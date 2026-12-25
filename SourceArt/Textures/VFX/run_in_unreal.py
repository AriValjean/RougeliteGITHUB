"""Runs the steps of effects.json inside Unreal (Unreal MCP > ProgrammaticToolset > execute_tool_script). NAMES = which effects to build.
Not a normal Python script: execute_tool only exists there. Don't run it while one of the effects is open or playing.
AFTER BUILDING, always (found 2026-12-25): what is in memory now is half compiled. 1. Save the effects. 2. Console: fx.ForceCompileOnLoad 1
3. Delete them in the editor, put the saved .uasset files back in the folder, load them (they compile cleanly), check missing(), save again.
4. Console: fx.ForceCompileOnLoad 0"""
import json
N='NiagaraToolsets.NiagaraToolset_System.'
A='editor_toolset.toolsets.asset.AssetTools.'
F='/Game/VFX/Weapons/'
NAMES=['NS_Hit_Burst','NS_Astral_CritBurst']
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
    sy=plan['system']; path=F+name
    if not c(A+'exists',path=path): c(N+'CreateNiagaraSystem',assetName=name,assetPath=F[:-1],templateSystem={'refPath':'/Niagara/DefaultAssets/DefaultSystem.DefaultSystem'})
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
        a=c(n,**k)
        if isinstance(a,dict) and 'moduleName' in a: out[i]=a['moduleName']
    return len(plan['steps'])
NEED=('Color','SpriteSize','SpriteRotation','DynamicMaterial','CameraOffset')
def missing(folder,name):
    """Settings a renderer can't find. Must be empty, otherwise that part shows as a small white square."""
    s={'refPath':folder+name+'.'+name}; bad={}
    for e in c(N+'GetSystemSummary',system=s)['emitters']:
        if 'Sprite' not in str(e['rendererClasses']): continue
        v=json.loads(c(N+'GetRendererData',rendererRef={'system':s,'emitterName':e['emitterName'],'rendererIndex':0})['propertyValues'])
        m=[k for k in NEED if not v[k+'Binding']['bBindingExistsOnSource']]
        if m: bad[e['emitterName']]=m
    return bad
def run():
    with open(D+'effects.json','r') as f: plans=json.loads(f.read())
    return {n:build(n,plans[n]) for n in NAMES}
