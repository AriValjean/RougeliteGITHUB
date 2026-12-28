"""Writes chain_effects.json: the build steps of the Dark Knight's chain effects. Run: python make_fx_chain.py [output folder]. Then run_chain_in_unreal.py inside Unreal.
NS_Astral_Chain        Chain FX of BP_WeaponProjectile_ReapingChain. The projectile sends BeamStart (hand) and BeamEnd (dart) every frame, and Color once.
                       Links (3D, one particle each, counted from the dart), Wisps, DartMass (dark cloud on the dart), DartTrail, HandSmoke, ChainSmoke, Bursts.
NS_Astral_ChainWindup  Timed Niagara Effect on the throw montage, on hand_l: the dart and the smoke in her hand before the shot leaves.
The chain's moments come from the dart's own movement (System.HookAge: the dart stopped = it caught something; it goes taut 0.1 s later, just before the pull).
Times and sizes are from the approved mockup (2026-12-27). Lengths are cm, times are seconds."""
import json, sys
OUT = sys.argv[1] if len(sys.argv) > 1 else '.'
F = '/Game/VFX/Weapons/'
N = 'NiagaraToolsets.NiagaraToolset_System.'
T = dict(f=('/Script/Niagara.NiagaraFloat', {'value': 0}), v3=('/Script/CoreUObject.Vector3f', dict(x=0, y=0, z=0)), v2=('/Script/CoreUObject.Vector2f', dict(x=0, y=0)),
         v4=('/Script/CoreUObject.Vector4f', dict(x=0, y=0, z=0, w=0)), q=('/Script/CoreUObject.Quat4f', dict(x=0, y=0, z=0, w=1)), c=('/Script/CoreUObject.LinearColor', dict(r=1, g=1, b=1, a=1)),
         p=('/Script/Niagara.NiagaraPosition', dict(x=0, y=0, z=0)))
PITCH, LINKS, STRANDS, SEGS = 10.3, 200, 4, 40


class Fx:
    def __init__(s, name, users):
        s.sys = {'refPath': F + name + '.' + name}; s.steps = []
        s.add('AddUserVariables', system=s.sys, variablesToAdd=[dict(name=n, description=d, type={'classStructOrEnum': {'refPath': T[t][0]}}, defaultValue={'struct': {'refPath': T[t][0]}, 'value': v}) for n, t, v, d in users])

    def add(s, n, **k): s.steps.append([N + n, k]); return '$%d' % (len(s.steps) - 1)
    def ref(s, em, sc, **k): return dict({'system': s.sys, 'scriptName': sc}, **({'emitterName': em} if em else {}), **k)

    def put(s, em, sc, mod, name, expr):
        s.add('SetStackInputData', stackInputRef=s.ref(em, sc, moduleName=mod, inputNameStack=[name]), inputData={'struct': {'refPath': '/Script/NiagaraEditor.NiagaraExt_StackInputData_HlslExpression'}, 'value': {'hlslExpression': expr}})

    def val(s, em, sc, mod, name, struct, value): s.add('SetStackInputData', stackInputRef=s.ref(em, sc, moduleName=mod, inputNameStack=[name]), inputData={'struct': {'refPath': struct}, 'value': value})

    def sets(s, em, sc, *entries):
        """One Set Parameters step. Entries: (name, type, hlsl). They can't read each other: use another sets() for that."""
        m = s.add('AddSetParametersModule', moduleLocationRef=s.ref(em, sc), parameters=[dict(variable=dict(name=n, type={'classStructOrEnum': {'refPath': T[t][0]}}), defaultValue={'struct': {'refPath': T[t][0]}, 'value': T[t][1]}) for n, t, _ in entries])
        for n, _, e in entries: s.put(em, sc, m, n, e)

    def emitter(s, em, once, life, dur=5.5):
        s.add('AddEmitter', system=s.sys, templateEmitter={'refPath': '/Niagara/DefaultAssets/Templates/Emitters/Minimal.Minimal'}, emitterName=em)
        en = '/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum'
        s.val(em, 'EmitterUpdateScript', 'EmitterState', 'Life Cycle Mode', en, {'enum': {'refPath': '/Niagara/Enums/ENiagaraEmitterLifeCycleMode.ENiagaraEmitterLifeCycleMode'}, 'enumName': 'ENiagaraEmitterLifeCycleMode::NewEnumerator1'})
        s.val(em, 'EmitterUpdateScript', 'EmitterState', 'Loop Behavior', en, {'enum': {'refPath': '/Niagara/Enums/ENiagara_EmitterStateOptions.ENiagara_EmitterStateOptions'}, 'enumName': 'ENiagara_EmitterStateOptions::NewEnumerator%d' % (1 if once else 0)})
        if once: s.val(em, 'EmitterUpdateScript', 'EmitterState', 'Loop Duration', '/Script/Niagara.NiagaraFloat', {'value': dur})
        s.put(em, 'ParticleSpawnScript', 'InitializeParticle', 'Lifetime', life)

    def burst(s, em, n):
        m = s.add('AddModule', moduleLocationRef=s.ref(em, 'EmitterUpdateScript'), moduleAsset={'refPath': '/Niagara/Modules/Emitter/SpawnBurst_Instantaneous.SpawnBurst_Instantaneous'})
        s.val(em, 'EmitterUpdateScript', m, 'Spawn Count', '/Script/Niagara.NiagaraInt32', {'value': n})

    def rate(s, em, e):
        s.steps.append(['ensure', dict(emitterName=em, scriptName='EmitterUpdateScript', moduleName='SpawnRate', asset='/Niagara/Modules/Emitter/SpawnRate.SpawnRate')])
        s.put(em, 'EmitterUpdateScript', 'SpawnRate', 'SpawnRate', e)

    def sprite(s, em, mat, **k): s.add('SetRendererData', renderer=s.ref2(em), rendererData={'propertyValues': json.dumps(dict({'Material': {'refPath': F + mat + '.' + mat}, 'bCastShadows': False, 'SortMode': 'ViewDepth'}, **k))})
    def ref2(s, em): return {'system': s.sys, 'emitterName': em, 'rendererIndex': 0}

    def mesh(s, em, path):
        s.add('RemoveRenderer', rendererToRemove=s.ref2(em)); s.add('AddRenderer', newRendererLocation={'system': s.sys, 'emitterName': em}, rendererClass={'refPath': '/Script/Niagara.NiagaraMeshRendererProperties'})
        s.add('SetRendererData', renderer=s.ref2(em), rendererData={'propertyValues': json.dumps({'meshes': [{'mesh': {'refPath': path}}], 'bCastShadows': True})})

    def smoke(s, em, spawn, pos, s0, s1, al, vel='float3(0,0,0)', once=False, life='0.1', n=0, rate=None, fade='1.0', grow=True, extra=()):
        """Dark smoke, one third of it purple. spawn / pos: where it is born / where it is now (hlsl). s0, s1: half size at the start and the end."""
        s.emitter(em, once, life)
        s.burst(em, n) if n else s.rate(em, rate)
        P, U = 'ParticleSpawnScript', 'ParticleUpdateScript'
        rn = 'normalize(rand(float3(2,2,2)) - 1.0 + float3(0.001,0,0))'
        s.sets(em, P, ('Particles.Purple', 'f', 'step(rand(1.0), 0.34)'), ('Particles.Rnd', 'v4', 'rand(float4(1,1,1,1))'), ('Particles.Off', 'v3', rn + ' * sqrt(rand(1.0))'), ('Particles.Dir', 'v3', rn), *extra)
        s.sets(em, P, ('Particles.Born', 'v3', spawn), ('Particles.Vel', 'v3', vel), ('Particles.StartSize', 'f', '%s * lerp(0.7, 1.3, Particles.Rnd.x) * lerp(1.0, 0.8, Particles.Purple)' % s0), ('Particles.EndSize', 'f', '%s * lerp(0.7, 1.3, Particles.Rnd.y) * lerp(1.0, 0.8, Particles.Purple)' % s1),
               ('Particles.DynamicMaterialParameter', 'v4', 'float4(0, 0, 0, Particles.Rnd.z)'))
        s.sets(em, P, ('Particles.Position', 'p', pos))
        a = '(1.0 - Particles.NormalizedAge)' if not once else '1.0'
        s.sets(em, U, ('Particles.Position', 'p', pos), ('Particles.SpriteRotation', 'f', 'Particles.Rnd.w * 360.0 + Particles.Age * lerp(-260.0, 260.0, Particles.Rnd.z)'),
               ('Particles.SpriteSize', 'v2', 'float2(2, 2) * lerp(Particles.StartSize, Particles.EndSize, %s)' % ('pow(Particles.NormalizedAge, 0.6)' if not once else '0.5 + 0.5 * sin(System.Clock * 9.0 + Particles.Rnd.x * 6.28)')),
               ('Particles.Color', 'c', 'float4(lerp(User.Color.rgb * 0.011, User.Color.rgb * float3(0.59, 0.69, 1.0), Particles.Purple), lerp(%s, %s, Particles.Purple) * %s * %s)' % (al[0], al[1], a, fade)))
        if once: s.sets(em, U, ('Particles.Lifetime', 'f', '(System.EndAge > 0.25) ? 0.0001 : Particles.Lifetime'))
        s.sprite(em, 'M_FX_DarkSmoke')


SS, SU, PS, PU = 'SystemSpawnScript', 'SystemUpdateScript', 'ParticleSpawnScript', 'ParticleUpdateScript'
DT = 'Engine.DeltaTime'
def turn(d):
    """Half angles that turn +X toward d: (sin yaw/2, cos yaw/2, -sin pitch/2, cos pitch/2). Only square roots: asin gives wrong angles in Niagara, smoothstep doesn't compile (found 2026-12-28)."""
    h = f'max(sqrt({d}.x * {d}.x + {d}.y * {d}.y), 0.0001)'; cp = f'sqrt(0.5 + 0.5 * saturate({h}))'
    return f'float4((({d}.y < 0.0) ? -1.0 : 1.0) * sqrt(saturate(0.5 - 0.5 * {d}.x / {h})), sqrt(saturate(0.5 + 0.5 * {d}.x / {h})), -{d}.z / (2.0 * {cp}), {cp})'
LOOK = 'float4(-Particles.Half.x * Particles.Half.z, Particles.Half.y * Particles.Half.z, Particles.Half.x * Particles.Half.w, Particles.Half.y * Particles.Half.w)'
END = ('System.EndAge', 'f', '(Engine.Owner.ExecutionState == 0) ? -1.0 : ((System.EndAge < 0.0) ? 0.0001 : System.EndAge + %s)' % DT)
COLOR = ('Color', 'c', dict(r=.36, g=.04, b=.9, a=1), "The weapon's FX Color. The dark smoke is almost black, with a hint of it.")


def chain(meshes):
    x = Fx('NS_Astral_Chain', [('BeamStart', 'v3', dict(x=0, y=0, z=0), 'The hand (world). The projectile sets it every frame.'), ('BeamEnd', 'v3', dict(x=900, y=0, z=0), 'The dart (world). The projectile sets it every frame.'), COLOR])
    x.sets('', SS, ('System.CurStart', 'v3', 'User.BeamStart'), ('System.CurEnd', 'v3', 'User.BeamEnd'), ('System.LastStart', 'v3', 'User.BeamStart'), ('System.LastEnd', 'v3', 'User.BeamEnd'), ('System.Clock', 'f', '0.0'), ('System.HookAge', 'f', '-1.0'), ('System.EndAge', 'f', '-1.0'),
           ('System.Phase', 'f', '0.0'), ('System.Gathered', 'f', '0.0'), ('System.GatherHit', 'f', '0.0'), ('System.HookHit', 'f', '0.0'))
    x.sets('', SU, ('System.LastStart', 'v3', 'System.CurStart'), ('System.LastEnd', 'v3', 'System.CurEnd'), ('System.Clock', 'f', 'System.Clock + ' + DT))
    x.sets('', SU, ('System.CurStart', 'v3', 'User.BeamStart'), ('System.CurEnd', 'v3', 'User.BeamEnd'))
    x.sets('', SU, ('System.Speed', 'f', 'length(System.CurEnd - System.LastEnd) / max(%s, 0.0001)' % DT), ('System.Dir', 'v3', 'normalize(System.CurEnd - System.CurStart + float3(0.01, 0, 0))'), END)
    x.sets('', SU, ('System.HookHit', 'f', '(System.HookAge < 0.0 && System.Clock > 0.03 && System.Speed < 1500.0) ? 1.0 : 0.0'), ('System.Side', 'v3', 'normalize(cross(System.Dir, float3(0, 0, 1)) + float3(0.0001, 0, 0))'), ('System.Tail', 'v3', 'System.CurEnd - System.Dir * min(28.0, 0.5 * length(System.CurEnd - System.CurStart))'))
    x.sets('', SU, ('System.HookAge', 'f', '(System.HookHit > 0.5) ? 0.0 : ((System.HookAge < 0.0) ? -1.0 : System.HookAge + %s)' % DT), ('System.Up', 'v3', 'cross(System.Side, System.Dir)'), ('System.Len', 'f', 'max(length(System.Tail - System.CurStart), 1.0)'))
    x.sets('', SU, ('System.Ripple', 'f', '(System.HookAge < 0.0) ? 17.0 * min(1.0, System.Clock / 0.03) * (1.0 - 0.45 * saturate(System.Clock / 0.15)) : ((System.HookAge < 0.1) ? 9.5 + 38.0 * System.HookAge : 15.0 * exp(-(System.HookAge - 0.1) / 0.045))'),
           ('System.Sag', 'f', '0.007 * System.Len * ((System.HookAge < 0.0) ? 1.0 : ((System.HookAge < 0.1) ? 1.6 : 0.1))'), ('System.Phase', 'f', 'System.Phase + %s * ((System.HookAge < 0.1) ? 34.0 : 95.0)' % DT),
           ('System.GatherHit', 'f', '(System.Gathered < 0.5 && System.HookAge > 0.15 && System.Len < 260.0) ? 1.0 : 0.0'))
    x.sets('', SU, ('System.Gathered', 'f', 'max(System.Gathered, System.GatherHit)'))
    # the chain's curve: u = 0 hand, 1 dart
    def at(u): return ('(lerp(System.CurStart, System.Tail, {u}) + sin(3.14159 * saturate({u})) * (System.Up * (System.Ripple * sin({u} * System.Len * 0.022 - System.Phase) - System.Sag) + System.Side * (System.Ripple * 0.6 * sin({u} * System.Len * 0.017 + 1.0))))').format(u=u)
    FADE = '(1.0 - saturate(System.EndAge / %s))'
    def tangent(em, f):
        x.sets(em, PU, ('Particles.Tan', 'v3', 'normalize(%s - %s + float3(0.0001, 0, 0))' % (f('(Particles.U + 0.01)'), f('(Particles.U - 0.01)'))))
    # purple wisps that wind around the chain, broken into short streaks
    em = 'Wisps'; x.emitter(em, True, '5.0'); x.burst(em, STRANDS * SEGS)
    x.sets(em, PS, ('Particles.Strand', 'f', 'fmod(float(Particles.UniqueID), %d.0)' % STRANDS), ('Particles.U', 'f', '(floor(float(Particles.UniqueID) / %d.0) + 0.5) / %d.0' % (STRANDS, SEGS)), ('Particles.DynamicMaterialParameter', 'v4', 'float4(0, 1.0, 0, 0)'))
    def helix(u):
        ph = f'({u} * System.Len * 0.034 + Particles.Strand * 2.1 - System.Clock * 26.0)'
        return f'({at(u)} + (System.Side * cos{ph} + System.Up * sin{ph}) * (7.5 + 4.0 * sin({u} * System.Len * 0.02 + Particles.Strand * 4.0 + System.Clock * 9.0)) * sqrt(sin(3.14159 * saturate({u})) + 0.0001))'
    tangent(em, helix)
    x.sets(em, PU, ('Particles.Position', 'p', helix('Particles.U')), ('Particles.SpriteAlignment', 'v3', 'Particles.Tan'), ('Particles.SpriteSize', 'v2', 'float2(5.0, 1.9 * System.Len / %d.0 + 2.0)' % SEGS),
           ('Particles.Color', 'c', 'float4(User.Color.rgb * 2.2, pow(max(0.0, sin(Particles.U * System.Len * 0.019 + Particles.Strand * 1.7 + System.Clock * 18.0)), 1.5) * saturate(System.Len / 200.0) * %s)' % (FADE % .12)),
           ('Particles.Lifetime', 'f', '(System.EndAge > 0.25) ? 0.0001 : Particles.Lifetime'))
    x.sprite(em, 'M_FX_NebulaSprite', Alignment='CustomAlignment')
    drift = ' + Particles.Off * %s + Particles.Vel * Particles.Age'
    loose = 'float3(0, 0, 25) + Particles.Dir * 25.0'
    x.smoke('DartMass', 'float3(0,0,0)', 'System.CurEnd + System.Dir * lerp(-42.0, 16.0, Particles.Rnd.y) + Particles.Off * 7.0 + float3(0, 0, 2.0) * sin(System.Clock * 30.0 + Particles.Rnd.w * 6.28)', '18.0', '25.0', ('0.72', '0.45'), once=True, life='5.0', n=24, fade=FADE % .15)
    x.smoke('DartTrail', 'System.LastEnd + (System.CurEnd - System.LastEnd) * Particles.Rnd.z', 'Particles.Born' + drift % '5.0', '12.0', '18.0', ('0.7', '0.45'), vel=loose, life='lerp(0.055, 0.11, rand(1.0))', rate='(System.HookAge < 0.0) ? 320.0 : 95.0')
    x.smoke('HandSmoke', 'System.CurStart', 'Particles.Born' + drift % '4.0', '7.5', '16.0', ('0.8', '0.5'), vel=loose, life='lerp(0.14, 0.28, rand(1.0))', rate='110.0')
    x.smoke('ChainSmoke', 'float3(0,0,0)', at('Particles.Rnd.w') + drift % '3.0', '6.0', '16.0', ('0.7', '0.5'), vel=loose, life='lerp(0.08, 0.15, rand(1.0))', rate='10.0 + 0.13 * System.Len')
    x.smoke('Bursts', 'System.CurEnd', 'Particles.Born' + drift % '6.0', '10.0', '33.0', ('0.8', '0.7'), vel='Particles.Dir * lerp(80.0, 240.0, rand(1.0))', life='lerp(0.12, 0.22, rand(1.0))', rate='(System.HookHit * 28.0 + System.GatherHit * 20.0) / max(%s, 0.0001)' % DT)
    if meshes:
        em = 'Links'; x.emitter(em, True, '5.0'); x.burst(em, LINKS)
        x.sets(em, PS, ('Particles.Slot', 'f', 'float(Particles.UniqueID)'), ('Particles.U', 'f', '0.0'), ('Particles.Color', 'c', 'float4(1, 1, 1, 1)'))
        x.sets(em, PU, ('Particles.U', 'f', '1.0 - (Particles.Slot * %s + 5.0) / System.Len' % PITCH))
        x.sets(em, PU, ('Particles.Position', 'p', at('saturate(Particles.U)')), ('Particles.Scale', 'v3', 'float3(1, 1, 1) * saturate(Particles.U * System.Len / 8.0) * ' + FADE % .12))
        tangent(em, at)
        x.sets(em, PU, ('Particles.Half', 'v4', turn('Particles.Tan')), ('Particles.Roll', 'f', '0.5 * (1.5708 * fmod(Particles.Slot, 2.0) + 0.2)'))
        # yaw and pitch along the curve, then a quarter turn for every second link
        x.sets(em, PU, ('Particles.Look', 'v4', LOOK))
        L, b, w = 'Particles.Look', 'sin(Particles.Roll)', 'cos(Particles.Roll)'
        x.sets(em, PU, ('Particles.MeshOrientation', 'q', f'float4({L}.w * {b} + {L}.x * {w}, {L}.y * {w} + {L}.z * {b}, {L}.z * {w} - {L}.y * {b}, {L}.w * {w} - {L}.x * {b})'), ('Particles.Lifetime', 'f', '(System.EndAge > 0.25) ? 0.0001 : Particles.Lifetime'))
        x.mesh(em, F + 'SM_FX_ChainLink.SM_FX_ChainLink')
    return x


def windup(meshes):
    x = Fx('NS_Astral_ChainWindup', [COLOR])
    x.sets('', SS, ('System.Clock', 'f', '0.0'), ('System.EndAge', 'f', '-1.0'))
    x.sets('', SU, ('System.Clock', 'f', 'System.Clock + ' + DT), END, ('System.Hand', 'v3', 'Engine.Owner.Position'), ('System.Dir', 'v3', 'Engine.Owner.SystemXAxis'))
    x.smoke('Mass', 'float3(0,0,0)', 'System.Hand + System.Dir * lerp(-37.0, 21.0, Particles.Rnd.y) + Particles.Off * 7.0 + float3(0, 0, 2.0) * sin(System.Clock * 30.0 + Particles.Rnd.w * 6.28)', '18.0', '25.0', ('0.72', '0.45'), once=True, life='5.0', n=24,
            fade='saturate(System.Clock / 0.12) * (1.0 - saturate(System.EndAge / 0.08))')
    x.smoke('HandSmoke', 'System.Hand', 'Particles.Born + Particles.Off * 4.0 + Particles.Vel * Particles.Age', '9.0', '18.0', ('0.8', '0.5'), vel='float3(0, 0, 25) + Particles.Dir * 25.0', life='lerp(0.14, 0.28, rand(1.0))', rate='135.0')
    if meshes:
        em = 'Dart'; x.emitter(em, True, '5.0'); x.burst(em, 1)
        x.sets(em, PS, ('Particles.Color', 'c', 'float4(1, 1, 1, 1)'))
        x.sets(em, PU, ('Particles.Position', 'p', 'System.Hand + System.Dir * 5.0'), ('Particles.Half', 'v4', turn('System.Dir')),
               ('Particles.Scale', 'v3', 'float3(1, 1, 1) * saturate((System.Clock - 0.03) / 0.09) * step(System.EndAge, 0.0)'), ('Particles.Lifetime', 'f', '(System.EndAge > 0.05) ? 0.0001 : Particles.Lifetime'))
        x.sets(em, PU, ('Particles.MeshOrientation', 'q', LOOK))
        x.mesh(em, '/Game/items/Weapons/Darkknight_Weapon/SM_AstralChainDart.SM_AstralChainDart')
    return x


if __name__ == '__main__':      # make_fx_strike.py uses the class Fx too
    m = 'nomesh' not in sys.argv
    json.dump({n: {'system': f.sys['refPath'], 'steps': f.steps} for n, f in (('NS_Astral_Chain', chain(m)), ('NS_Astral_ChainWindup', windup(m)))}, open(OUT + '/chain_effects.json', 'w'))
    print({n: len(f.steps) for n, f in (('chain', chain(m)), ('windup', windup(m)))})
