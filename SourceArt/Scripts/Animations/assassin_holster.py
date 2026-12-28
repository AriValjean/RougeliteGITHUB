"""Poses for palm_anim.py: the Assassin puts both daggers back on her thighs. Same keys as monk_palms.py; notify = when they snap to the holsters (Holster Weapon notify).
SEAT puts the hands exactly where the daggers sit in their holsters, worked out from the sockets on SKM_Quinn: R_Assassin_Draw_Socket + R_Assassin_Holster_Socket. Move those and SEAT needs new numbers."""
from monk_palms import REST
from daredevil_holsters import both
READY = dict(REST, spit=3, rcurl=.9, lcurl=.9)
ABOVE = both(spit=-1, hpit=4, az=-76, r=41, h=111, f=(98, -4), p=(-170, 0), e=(-130, -5), curl=.9)
SEAT = both(spit=8, hpit=9, az=-72.1, r=34.6, h=90.3, f=(104.4, -11.7), p=(-166, 2.1), e=(-140, -20), curl=.9)
PRESS = dict(SEAT, spit=12, hpit=12)
RELAX = both(spit=4, hpit=5, az=-66, r=34, h=99, f=(40, -45), p=(120, -10), e=(-135, -30), curl=.4)
CLIPS = {'AS_Assassin_Holster_Daggers': dict(length=.85, notify=.30, sheet=(0, .08, .17, .29, .42, .62), keys=[(0, READY), (.17, ABOVE), (.28, SEAT), (.34, PRESS), (.54, RELAX), (.85, REST)])}
