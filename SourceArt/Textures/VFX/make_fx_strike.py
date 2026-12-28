"""Writes strike_effects.json: the build steps of the Paladin's Radiant Strike effects. Run: python make_fx_strike.py [output folder]. Then run_chain_in_unreal.py inside Unreal with FILE = strike_effects.json.
NS_Astral_StrikeWarning   The mark on the ground, from the moment she casts until the bolt has landed. A decal, so it follows slopes and stairs. BP_Paladin_WeaponBase sets Radius and Delay (On Strike Telegraph).
NS_Astral_RadiantStrike   The bolt from the sky (20 m tall), a few sparks, a short light (On Strike).
NS_Astral_CastGlow        Timed Niagara Effect on AM_Paladin_Radiant_Strike, on hand_l: a small starseed star and two sparks.
Look: mockup v3, approved 2026-12-28. Lengths are cm, times are seconds."""
import json, sys
from make_fx_chain import Fx, PS, PU
from fx_paths import obj
OUT = sys.argv[1] if len(sys.argv) > 1 else '.'
COLOR = ('Color', 'c', dict(r=1, g=.55, b=.08, a=1), "The weapon's FX Color.")
SIZE = ('Size', 'f', {'value': 1.0}, 'Makes the whole effect bigger or smaller.')
EASE = '(1.0 - (1.0 - {0}) * (1.0 - {0}) * (1.0 - {0}))'


def swap(x, em, cls, **p):
    """another kind of renderer in place of the sprite one"""
    x.add('RemoveRenderer', rendererToRemove=x.ref2(em)); x.add('AddRenderer', newRendererLocation={'system': x.sys, 'emitterName': em}, rendererClass={'refPath': '/Script/Niagara.Niagara%sRendererProperties' % cls})
    x.add('SetRendererData', renderer=x.ref2(em), rendererData={'propertyValues': json.dumps(p)})


def sparks(x, em, n, start, speed, size, life, offset='0.0'):
    x.emitter(em, True, life, 1.0); x.burst(em, n)
    x.sets(em, PS, ('Particles.Rnd', 'v4', 'rand(float4(1,1,1,1))'))
    x.sets(em, PS, ('Particles.Vel', 'v3', speed), ('Particles.Born', 'v3', start), ('Particles.CameraOffset', 'f', offset), ('Particles.DynamicMaterialParameter', 'v4', 'float4(4.0, 1.0, 1.6, Particles.Rnd.w)'))
    x.sets(em, PS, ('Particles.Position', 'p', 'Particles.Born'))
    x.sets(em, PU, ('Particles.Now', 'v3', 'Particles.Vel - float3(0, 0, 980.0) * Particles.Age'))
    x.sets(em, PU, ('Particles.Position', 'p', 'Particles.Born + Particles.Vel * Particles.Age - float3(0, 0, 490.0) * Particles.Age * Particles.Age'), ('Particles.SpriteAlignment', 'v3', 'normalize(Particles.Now + float3(0.001, 0, 0))'),
           ('Particles.SpriteSize', 'v2', 'float2(%s, %s + length(Particles.Now) * 0.045)' % (size, size)), ('Particles.Color', 'c', 'float4(User.Color.rgb, 1.0 - Particles.NormalizedAge)'))
    x.sprite(em, 'M_FX_Radiant', Alignment='CustomAlignment')


def warning():
    x = Fx('NS_Astral_StrikeWarning', [COLOR, ('Radius', 'f', {'value': 200.0}, 'The size of the hit. The ring shows exactly this.'), ('Delay', 'f', {'value': 0.25}, 'Seconds until the bolt lands.')])
    em = 'Mark'; x.emitter(em, True, 'max(User.Delay, 0.01) + 0.2', 1.0); x.burst(em, 1)
    x.sets(em, PS, ('Particles.Turn', 'f', 'rand(6.283)'))
    x.sets(em, PU, ('Particles.Open', 'f', 'saturate(Particles.Age / max(User.Delay, 0.01) * 1.6)'), ('Particles.After', 'f', 'saturate((Particles.Age - User.Delay) / 0.2)'))
    x.sets(em, PU, ('Particles.Ease', 'f', EASE.format('Particles.Open')))
    x.sets(em, PU, ('Particles.Half', 'f', '0.5 * (Particles.Turn + (1.0 - Particles.Ease) * 0.8)'))
    # lying flat (the decal looks down) and turning a little while it opens
    x.sets(em, PU, ('Particles.Position', 'p', 'Engine.Owner.Position'), ('Particles.DecalOrientation', 'q', '0.70711 * float4(-sin(Particles.Half), cos(Particles.Half), sin(Particles.Half), cos(Particles.Half))'),
           ('Particles.DecalSize', 'v3', 'float3(200.0, 1.0, 1.0) * float3(1.0, 2.0 * User.Radius / 0.965 * lerp(0.5, 1.0, Particles.Ease), 2.0 * User.Radius / 0.965 * lerp(0.5, 1.0, Particles.Ease))'),
           ('Particles.DecalFade', 'f', 'saturate(Particles.Age / max(User.Delay * 0.25, 0.01)) * (1.0 - Particles.After)'), ('Particles.Color', 'c', 'float4(User.Color.rgb, 1.0)'))
    swap(x, em, 'Decal', material={'refPath': obj('M_FX_StarSigil')})
    return x


def strike():
    x = Fx('NS_Astral_RadiantStrike', [COLOR, SIZE])
    em = 'Bolt'; x.emitter(em, True, '0.267', 1.0); x.burst(em, 1)
    x.sets(em, PS, ('Particles.Rnd', 'v4', 'rand(float4(1,1,1,1))'), ('Particles.CameraOffset', 'f', '45.0'), ('Particles.SpriteSize', 'v2', 'float2(170.0, 2000.0) * User.Size'), ('Particles.SpriteAlignment', 'v3', 'float3(0, 0, 1)'))
    # picture 0 and 1 = the bolt (either one first), 2 and 3 = loose pieces
    x.sets(em, PU, ('Particles.Pic', 'f', 'min(floor(Particles.Age / 0.0667), 3.0)'))
    x.sets(em, PU, ('Particles.Position', 'p', 'Engine.Owner.Position + float3(0, 0, 1000.0) * User.Size'), ('Particles.Color', 'c', 'float4(User.Color.rgb, 1.0 - 0.75 * saturate((Particles.Age - 0.2) / 0.067))'),
           ('Particles.DynamicMaterialParameter', 'v4', 'float4((Particles.Pic < 1.5) ? abs(Particles.Pic - step(0.5, Particles.Rnd.x)) : Particles.Pic, 1.2, 0.8, step(0.5, Particles.Rnd.y))'))
    x.sprite(em, 'M_FX_StrikeBolt', Alignment='CustomAlignment')
    sparks(x, 'Sparks', 11, 'Engine.Owner.Position + float3(0, 0, 14.0)', 'float3(cos(Particles.Rnd.x * 6.283), sin(Particles.Rnd.x * 6.283), 0) * lerp(80.0, 240.0, Particles.Rnd.y) + float3(0, 0, 1) * lerp(150.0, 400.0, Particles.Rnd.z)', '3.0 * User.Size', 'lerp(0.25, 0.42, rand(1.0))', '45.0')
    em = 'Light'; x.emitter(em, True, '0.14', 1.0); x.burst(em, 1)
    x.sets(em, PU, ('Particles.Position', 'p', 'Engine.Owner.Position + float3(0, 0, 120.0) * User.Size'), ('Particles.LightRadius', 'f', '450.0 * User.Size'), ('Particles.Color', 'c', 'float4(User.Color.rgb * 6.0 * (1.0 - Particles.NormalizedAge), 1.0)'))
    swap(x, em, 'Light', bUseInverseSquaredFalloff=False, defaultExponent=2.0, radiusScale=1.0, bOverrideInverseExposureBlend=True, inverseExposureBlend=1.0)
    return x


def glow():
    x = Fx('NS_Astral_CastGlow', [COLOR, SIZE])
    for em, kind, bright, size, life in (('Star', 3, 1.3, 44, .26), ('Glow', 5, .7, 60, .22)):
        x.emitter(em, True, str(life), 1.0); x.burst(em, 1)
        x.sets(em, PS, ('Particles.CameraOffset', 'f', '12.0'), ('Particles.SpriteRotation', 'f', '0.0'), ('Particles.DynamicMaterialParameter', 'v4', 'float4(%d.0, 1.0, %s, rand(1.0))' % (kind, bright)))
        x.sets(em, PU, ('Particles.Position', 'p', 'Engine.Owner.Position'), ('Particles.SpriteSize', 'v2', 'float2(1, 1) * %d.0 * User.Size * lerp(0.35, 1.0, sin(1.5708 * saturate(Particles.NormalizedAge * 2.5)))' % size), ('Particles.Color', 'c', 'float4(User.Color.rgb, 1.0 - Particles.NormalizedAge)'))
        x.sprite(em, 'M_FX_Radiant')
    sparks(x, 'Sparks', 4, 'Engine.Owner.Position', '(rand(float3(2,2,2)) - 1.0) * 110.0 + float3(0, 0, 60.0)', '1.6 * User.Size', 'lerp(0.18, 0.3, rand(1.0))')
    return x


if __name__ == '__main__':
    d = {n: {'system': f.sys['refPath'], 'steps': f.steps} for n, f in (('NS_Astral_StrikeWarning', warning()), ('NS_Astral_RadiantStrike', strike()), ('NS_Astral_CastGlow', glow()))}
    json.dump(d, open(OUT + '/strike_effects.json', 'w')); print({n: len(v['steps']) for n, v in d.items()})
