"""Paladin two-handed warhammer combo (AS_Paladin_Melee_01 to 03), poses for combo_anim.py. From the Great Sword pack's attacks that no other class uses; slower wind-ups than a sword, both hands always on the handle.
What each key means: top of combo_anim.py. The user picked this combo (A, "grounded") from two previews on 2026-12-28. Retimed the same day after playing it ("clunky"): first hit at 0.30 s, next attack at 0.60 s."""
NAME = 'AS_Paladin_Melee_0%d'
OUT = 'Paladin'
PACK = 'Great_Sword/Animations/Sequence/02_Attack'
UE4 = True
GRIP = dict(r=.92, l=.92)
TWO_HANDS = dict(mesh='SourceArt/Weapons/SM_AstralWarhammer.fbx', palm=(-10, 3, 0), grip=13, gap=28, head=(84, 130), face=(-1, 0, 0))      # palm and grip = the Paladin_M2_Draw socket
SPEC = [

 # 1: rising uppercut
 dict(clip='11_Attack_Up/AS_Attack_Up_Seq.uasset',
      A=[(0,0),(6,5),(12,10.2),(17,11.8),(22,18.4),(26,20.4),(36,23),(54,31)],
      G=[(0,0),(6,5.3),(11,10.4),(16,13.4),(21,18),(25,20.2),(36,23),(54,31)],
      sc=.95,end=26,steps=dict(l=[],r=[(8,19,15,None)]),hit=[(19,1.7)],hand=36),

 # 2: wide sweep at waist height
 dict(clip='03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq.uasset',
      A=[(0,1),(6,6.4),(12,11.6),(17,13),(21,20.8),(25,23.4),(36,26),(54,38)],
      G=[(0,1),(6,6),(11,11.4),(16,14),(20,20.2),(25,23.4),(36,26),(54,38)],
      sc=.9,end=32,steps=dict(r=[],l=[(9,19,15,None)]),hit=[(19,1.6)],hand=36),

 # 3: leap, a short hang at the top, overhead slam into the ground
 dict(clip='12_Run_Attack/AS_Run_Attack_01_Seq.uasset',
      A=[(0,.5),(8,5),(15,11),(24,18.6),(31,22.6),(35,29.6),(64,50),(74,56)],
      G=[(0,.5),(8,5),(15,11),(24,18.6),(31,23.4),(35,29.6),(64,50),(74,56)],
      sc=.40,end=34,steps=dict(l=[(3,34,0,None)],r=[(8,35,0,None)]),hit=[(34,2.8)],slam=(35,66),chest=27,hand=None,J=14)]
