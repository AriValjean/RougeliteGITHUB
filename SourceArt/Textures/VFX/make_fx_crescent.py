"""The Wizard's star crescent (right click). Run: python make_fx_crescent.py [output folder]. Writes SM_FX_Crescent.obj and crescent_effects.json. Then run_chain_in_unreal.py inside Unreal with FILE = crescent_effects.json.
NS_Astral_Crescent       a component of BP_WeaponProjectile_StarCrescent: one 3D crescent that opens, flies and breaks into wisps. It takes the projectile's size and slant.
NS_Astral_CrescentTrail  Trail FX of the melee slot: starseed stars and dust left behind. They stay in the air when the crescent is gone.
FLIGHT = seconds in the air = the slot's Trace Range / the projectile's Speed (500 / 1600). Change one of those and this must follow.
Lengths are cm, times are seconds."""
import json, sys
from make_fx_chain import Fx, PS, PU
from fx_paths import obj
OUT = sys.argv[1] if len(sys.argv) > 1 else '.'
COLOR = ('Color', 'c', dict(r=.9, g=.94, b=1, a=1), "The weapon's FX Color.")
FLIGHT = .3125
W, OUTER, INNER, LEAN, LONG, WIDE = 80.0, 66.0, 20.0, .8, 48, 8      # half width, how far the outer / inner edge bulges forward, how much the front rises (the camera looks from behind), pieces
TURN = '({v} + 2.0 * cross({q}.xyz, cross({q}.xyz, {v}) + {q}.w * {v}))'      # a direction turned by a rotation
Q = 'Engine.Owner.Rotation'


def mesh():
    """a sickle in the XY plane, points at Y -80 and +80, cutting edge toward +X, tilted up toward the front"""
    v, vt, f = [], [], []
    for i in range(LONG + 1):
        t = -1 + 2 * i / LONG; k = (1 - t * t) ** .5
        for j in range(WIDE + 1):
            s = j / WIDE; x = (INNER + (OUTER - INNER) * s) * k - 25
            v.append((x, W * t, (x + 25) * LEAN - 14)); vt.append((i / LONG, 1 - s))      # Unreal turns V around
    for i in range(LONG):
        for j in range(WIDE):
            a = i * (WIDE + 1) + j + 1; f.append((a, a + WIDE + 1, a + WIDE + 2, a + 1))
    with open(OUT + '/SM_FX_Crescent.obj', 'w') as h:
        h.write('\n'.join(['o SM_FX_Crescent'] + ['v %.4f %.4f %.4f' % p for p in v] + ['vt %.5f %.5f' % p for p in vt] + ['vn 0 0 1'] + ['f ' + ' '.join('%d/%d/1' % (n, n) for n in q) for q in f]) + '\n')


def crescent():
    x = Fx('NS_Astral_Crescent', [COLOR])
    em = 'Crescent'; x.emitter(em, True, str(FLIGHT), 1.0); x.burst(em, 1)
    x.sets(em, PS, ('Particles.Off', 'f', 'rand(1.0)'))
    x.sets(em, PU, ('Particles.Open', 'f', '1.0 - (1.0 - saturate(Particles.Age / 0.09)) * (1.0 - saturate(Particles.Age / 0.09))'), ('Particles.Gone', 'f', 'saturate((Particles.Age - 0.16) / 0.15)'))
    x.sets(em, PU, ('Particles.Position', 'p', 'Engine.Owner.Position'), ('Particles.MeshOrientation', 'q', Q), ('Particles.Scale', 'v3', 'Engine.Owner.Scale * float3(lerp(0.7, 1.0, Particles.Open), lerp(0.45, 1.0, Particles.Open), lerp(0.7, 1.0, Particles.Open))'),
           ('Particles.Color', 'c', 'float4(User.Color.rgb, 1.0 - Particles.Gone)'), ('Particles.DynamicMaterialParameter', 'v4', 'float4(0.0, Particles.NormalizedAge, 1.0, Particles.Off)'))
    x.mesh(em, obj('SM_FX_Crescent'))
    x.add('SetRendererData', renderer=x.ref2(em), rendererData={'propertyValues': json.dumps({'bCastShadows': False})})
    return x


def trail():
    x = Fx('NS_Astral_CrescentTrail', [COLOR])
    #   name     per second  life                         size                                     shape in M_FX_Radiant  heat  bright
    for em, n, life, size, kind, heat, bright in (('Stars', 70, 'lerp(0.25, 0.5, rand(1.0))', 'lerp(9.0, 22.0, pow(rand(1.0), 2.0))', 3, 1.1, 1.5),
                                                  ('Dust', 170, 'lerp(0.18, 0.42, rand(1.0))', 'lerp(3.0, 7.0, rand(1.0))', 5, 1.3, 1.6),
                                                  ('Mist', 40, 'lerp(0.25, 0.45, rand(1.0))', 'lerp(30.0, 55.0, rand(1.0))', 6, .55, .7)):
        x.emitter(em, False, life); x.rate(em, '%d.0' % n)
        x.sets(em, PS, ('Particles.Side', 'f', 'rand(2.0) - 1.0'), ('Particles.Rnd', 'v4', 'rand(float4(1,1,1,1))'), ('Particles.StartSize', 'f', size))
        x.sets(em, PS, ('Particles.Local', 'v3', 'float3((lerp(%.1f, %.1f, Particles.Rnd.x) * sqrt(max(1.0 - Particles.Side * Particles.Side, 0.0))) - 25.0, Particles.Side * %.1f, 0.0)' % (INNER, OUTER, W)))
        x.sets(em, PS, ('Particles.Lift', 'v3', 'float3(Particles.Local.x, Particles.Local.y, (Particles.Local.x + 25.0) * %.2f - 14.0)' % LEAN))
        x.sets(em, PS, ('Particles.Born', 'v3', 'Engine.Owner.Position + ' + TURN.format(v='Particles.Lift', q=Q)), ('Particles.Drift', 'v3', TURN.format(v='float3(170.0, 0.0, 0.0)', q=Q) + ' * Particles.Rnd.y + (Particles.Rnd.yzw - 0.5) * 70.0'))
        x.sets(em, PS, ('Particles.Position', 'p', 'Particles.Born'), ('Particles.SpriteRotation', 'f', '(Particles.Rnd.w - 0.5) * 40.0' if kind == 3 else 'Particles.Rnd.w * 360.0'), ('Particles.CameraOffset', 'f', '6.0'),
               ('Particles.DynamicMaterialParameter', 'v4', 'float4(%d.0, %s, %s, Particles.Rnd.z)' % (kind, heat, bright)))
        x.sets(em, PU, ('Particles.Position', 'p', 'Particles.Born + Particles.Drift * Particles.Age * (1.0 - 0.45 * Particles.NormalizedAge)'), ('Particles.Color', 'c', 'float4(User.Color.rgb, 1.0 - Particles.NormalizedAge)'),
               ('Particles.SpriteSize', 'v2', 'float2(1, 1) * Particles.StartSize * %s' % ('(0.8 + 0.6 * Particles.NormalizedAge)' if kind == 6 else 'saturate(Particles.Age / 0.04) * (1.0 - 0.7 * Particles.NormalizedAge)')))
        x.sprite(em, 'M_FX_Radiant')
    return x


if __name__ == '__main__':
    mesh()
    d = {n: {'system': f.sys['refPath'], 'steps': f.steps} for n, f in (('NS_Astral_Crescent', crescent()), ('NS_Astral_CrescentTrail', trail()))}
    json.dump(d, open(OUT + '/crescent_effects.json', 'w')); print({n: len(v['steps']) for n, v in d.items()})
