"""Dark Knight scythe combo (AS_Darkknight_Melee_01 to 04), poses for combo_anim.py: three heavy sweeps from the Scythe pack's Combo_Attack_01 and the leap finisher from Combo_Attack_02.
What each key means: top of combo_anim.py. The finisher starts with the feet the other way round, so its first step is a run-up."""
NAME = 'AS_Darkknight_Melee_0%d'
OUT = 'Darkknight'
PACK = 'Animation_Packs/Scythe/Animation/Sequence/02_Attack'
GRIP = dict(r=.92, l=.55)     # the scythe is in the right hand
SPEC = [

 # 1: full circle sweep into a deep lunge
 dict(clip='01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq.uasset',
      A=[(0,0),(9,5),(17,9.6),(22,12.2),(26,15),(31,19.6),(36,21.6),(48,27)],
      G=[(0,0),(9,5.2),(16,10),(21,13),(25,17),(30,20.3),(48,27)],
      sc=.72,end=24,steps=dict(l=[(6,14,10,8.5),(19,25,10,None)],r=[(14,23,16,None)]),hit=[(14,.6),(25,1.2)],hand=40),

 # 2: overhead chop
 dict(clip='01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq.uasset',
      A=[(0,1),(7,4),(14,9),(20,13.6),(24,16),(28,19.6),(33,21.3),(48,30)],
      G=[(0,.5),(6,4.5),(12,10),(19,15.5),(24,19),(29,20.8),(48,30)],
      sc=.62,end=24,steps=dict(l=[(3,12,16,None)],r=[(13,23,14,None)]),hit=[(12,.6),(23,1.2)],hand=38),

 # 3: double spin, two hits
 dict(clip='01_Combo_Attack_01/AS_Combo_Attack_01_03_Seq.uasset',
      A=[(0,0),(7,4.6),(12,9),(15,12.6),(20,16),(26,21.6),(30,26.4),(36,30),(48,39.5)],
      G=[(0,0),(6,4.6),(11,9.4),(15,13.2),(20,17.5),(25,23),(29,26),(48,39.5)],
      sc=.56,end=30,steps=dict(l=[(1,13,16,None)],r=[(13,18,8,13.5),(20,28,14,None)]),hit=[(13,.8),(28,1.3)],hand=42),

 # 4: run-up step, flipping leap with a cut in the air, slam in a crouch
 dict(clip='02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq.uasset',
      A=[(0,1),(10,2.8),(15,6),(30,20),(36,27),(42,35.2),(46,39),(51,42),(54,45),(59,48.5),(76,58)],
      G=[(0,1),(10,3.2),(15,6.3),(30,20),(36,27),(42,35.4),(46,39),(51,43.4),(59,50),(76,58)],
      sc=.6,end=58,steps=dict(l=[(1,10,14,5),(14,42,0,36),(46,51,9,None)],r=[(9,46,0,(-60,8))]),hit=[(43,1.8),(51,1.0)],hand=None,J=13)]
