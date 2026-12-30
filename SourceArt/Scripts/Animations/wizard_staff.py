"""Wizard staff combo (AS_Wizard_Unused_Staff_01 to 04), poses for combo_anim.py: the floor attacks of the staff pack's Combo_Attack_01 and _03.
What each key means: top of combo_anim.py. Circle sweep, low backhand sweep, full spin, lunging finisher."""
NAME = 'AS_Wizard_Unused_Staff_0%d'
OUT = 'Wizard'
PACK = 'Animations/Classes/Wizard/Attack/02_Attack'
GRIP = dict(r=.92, l=.3)      # the staff is in the right hand
SPEC = [

 # 1: circle sweep, the right foot steps in
 dict(clip='01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq.uasset',
      A=[(0,0),(9,4.2),(16,6.6),(20,9.6),(24,14.6),(27,17),(31,18.2),(46,20)],
      G=[(0,0),(9,5.5),(16,9),(21,13.5),(25,16),(46,20)],
      sc=1.,end=20,steps=dict(l=[(3,10,5,None)],r=[(10,21,13,None)]),hit=[(21,1.2)],hand=38),

 # 2: low backhand sweep, the left foot steps in, deep stance
 dict(clip='01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq.uasset',
      A=[(0,0),(8,1.9),(14,3.6),(18,6.2),(22,10),(25,12),(30,13),(44,14.6)],
      G=[(0,0),(8,2.4),(14,5.6),(19,9.6),(23,11.6),(44,14.6)],
      sc=1.,end=14,steps=dict(l=[(5,18,14,None)],r=[(18,24,5,None)]),hit=[(18,1.2)],hand=36),

 # 3: full spin on the right foot, lands on both feet
 dict(clip='03_Combo_Attack_03/AS_Combo_Attack_03_01_Seq.uasset',
      A=[(0,3),(8,6),(13,8.8),(17,11),(21,14),(24,16),(29,16.9),(44,19)],
      G=[(0,2),(8,5.5),(14,9.5),(19,13),(23,15.5),(44,19)],
      sc=1.1,end=17,flat=dict(l=(16,23,20),r=(14,21,-60)),steps=dict(l=[(7,22,0,(12,-14))],r=[(0,7,8,(-26,40)),(14,21,7,(-52,26))]),hit=[(22,1.4)],hand=37),

 # 4: loads on the back leg, then sweeps through into a long lunge (the hardest hit)
 dict(clip='03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq.uasset',
      A=[(0,0),(9,.3),(15,.8),(18,1.9),(21,4.4),(24,7.4),(27,10),(31,11.8),(50,15),(64,38)],
      G=[(0,0),(9,.7),(16,2.6),(20,5.2),(25,9.2),(30,11.8),(50,15),(64,38)],
      sc=.8,end=15,steps=dict(r=[(9,25,16,None)],l=[(20,27,5,None)]),hit=[(25,1.8)],hand=None)]
