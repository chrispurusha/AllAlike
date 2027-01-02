# Restrike's icon: a drum head struck off its centre, its rings. Run with a Python that has numpy.
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.environ.get('SYNTHLIB_DIR', os.path.join(here, '../../../SynthLib')), 'tools'))
from iconDraw import *

m = tile()
paint(circle(.5, .5, .33), (.86, .84, .80))
paint(circle(.5, .5, .30), (.30, .42, .55))
for r, a in ((.25, .35), (.19, .55), (.13, .75)):
    paint(circle(.5, .5, .30) & circle(.56, .45, r) & ~circle(.56, .45, r - .018), (1., .78, .35), a)
paint(circle(.56, .45, .07), (1., .78, .35))
write(os.path.join(here, 'AppIcon-1024.png'))
