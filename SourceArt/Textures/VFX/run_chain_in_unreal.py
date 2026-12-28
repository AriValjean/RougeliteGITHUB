"""Builds the chain effects from chain_effects.json (made by make_fx_chain.py) inside Unreal (Unreal MCP > ProgrammaticToolset > execute_tool_script). Not a normal Python script: execute_tool only exists there.
Works in parts of COUNT steps, so Unreal doesn't run out of memory (16 GB PC): call it again and again with MODE 'build' until it says done. The place it got to is kept in Saved/chain_fx_state.json. RESTART True = from the first step.
Then 'check' (compile errors). Read run_in_unreal.py about settling and the restart test: they count here too. Settle the system scripts and the emitter update scripts as well, or the effect doesn't start.
In Niagara code: asin gives wrong angles and smoothstep doesn't compile (2026-12-28). Use square roots / saturate."""
import json
N='NiagaraToolsets.NiagaraToolset_System.'
A='editor_toolset.toolsets.asset.AssetTools.'
F=''      # the folder, taken from the plan (fx_paths.py decides it)
P='C:/Users/ariva/Documents/Unreal Projects/testbackupfolder/RougeLiteProject/'
FILE='chain_effects.json'      # or strike_effects.json (make_fx_strike.py)
NAME='NS_Astral_Chain'
MODE='build'
RESTART=False
COUNT=30
def c(n,**k):
    r=json.loads(json.dumps(execute_tool(n,json.dumps(k))))
    return r['returnValue'] if r and 'returnValue' in r else r
def fill(x,out):
    if isinstance(x,dict): return {k:fill(v,out) for k,v in x.items()}
    if isinstance(x,list): return [fill(v,out) for v in x]
    if isinstance(x,str) and x[:1]=='$' and x[1:].isdigit(): return out[x[1:]]
    return x
def build(plan):
    sy=plan['system']; state=P+'Saved/chain_fx_state_'+NAME+'.json'
    if RESTART:
        if not c(A+'exists',path=F+NAME): c(N+'CreateNiagaraSystem',assetName=NAME,assetPath=F[:-1],templateSystem={'refPath':'/Niagara/DefaultAssets/DefaultSystem.DefaultSystem'})
        for e in c(N+'GetSystemSummary',system=sy_(sy))['emitters']: c(N+'RemoveEmitter',emitterToRemove={'system':sy_(sy),'emitterName':e['emitterName']})
        for sc in ('SystemSpawnScript','SystemUpdateScript'):
            for m in c(N+'GetScriptStackTopology',scriptRef={'system':sy_(sy),'scriptName':sc})['modules']:
                if m['bIsSetParametersModule']: c(N+'RemoveModule',moduleToRemove={'system':sy_(sy),'scriptName':sc,'moduleName':m['moduleName']})
        at=0; out={}
    else:
        s=json.loads(c(A+'read_file',file_path=state)); at=s['at']; out=s['out']
    end=min(at+COUNT,len(plan['steps']))
    while at<end:
        n,k=plan['steps'][at]; k=fill(k,out)
        try:
            if n=='ensure':
                r={'system':sy_(sy),'emitterName':k['emitterName'],'scriptName':k['scriptName']}
                if '"'+k['moduleName']+'"' not in json.dumps(c(N+'GetScriptStackTopology',scriptRef=r)): c(N+'AddModule',moduleLocationRef=r,moduleAsset={'refPath':k['asset']})
            else:
                a=c(n,**k)
                if isinstance(a,dict) and 'moduleName' in a: out[str(at)]=a['moduleName']
        except Exception as ex:
            c(A+'write_file',file_path=state,content=json.dumps({'at':at,'out':out}))
            return {'failed at':at,'step':json.dumps([n,k])[:700],'error':str(ex)[:900]}
        at+=1
    c(A+'write_file',file_path=state,content=json.dumps({'at':at,'out':out}))
    c(A+'save_assets',asset_paths=[F+NAME])
    return {'at':at,'of':len(plan['steps'])}
def sy_(p): return {'refPath':p}
def check(sy):
    s=c(N+'GetSystemCompileState',system=sy_(sy))
    return {'status':s['aggregateStatus'],'bad':[[x['emitterName'],x['scriptName'],x['errorSummary'][:300],[e['message'][:300] for e in x['compileEvents'] if e['severity'] in ('Error','Warning')][:4]] for x in s['scripts'] if x['lastCompileStatus'] not in ('UpToDate',)]}
def run():
    global F
    if c('EditorToolset.EditorAppToolset.IsPIERunning'): return {'stop':'the game is running'}
    with open(P+'SourceArt/Textures/VFX/'+FILE,'r') as f: plan=json.loads(f.read())[NAME]
    if isinstance(plan['system'],dict): plan['system']=plan['system']['refPath']
    F=plan['system'].rsplit('/',1)[0]+'/'
    return build(plan) if MODE=='build' else check(plan['system'])
