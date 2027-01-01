"""Where each effect file lives in Unreal. The scripts here ask this file, so when something moves, change it only here (and move it inside Unreal, never in Windows).
Content/VFX/Weapons/<class> = only that class uses it. Shared = several classes. Old_Versions = nothing uses it, kept to go back to. A new class folder is made with its first effect."""
ROOT = '/Game/VFX/Weapons/'
FOLDERS = {
    'Paladin': 'NS_Astral_RadiantStrike NS_Astral_StrikeWarning NS_Astral_CastGlow M_FX_StrikeBolt M_FX_StarSigil T_FX_StrikeBolt T_FX_StarSigil',
    'Darkknight': 'NS_Astral_Chain NS_Astral_ChainWindup SM_FX_ChainLink M_FX_DarkSmoke',
    'Monk': 'NS_Astral_Aura_Fists',
    'Wizard': 'NS_Astral_Crescent NS_Astral_CrescentTrail M_FX_Crescent SM_FX_Crescent',
    'Old_Versions': 'NS_Hit_Burst NS_Hit_Burst_3D NS_Hit_Radiant NS_Astral_Hit NS_Astral_CritBurst_3D NS_Astral_Crit_Radiant',
}
_where = {n: d for d, names in FOLDERS.items() for n in names.split()}


def path(name): return ROOT + _where.get(name, 'Shared') + '/' + name
def obj(name): return path(name) + '.' + name
