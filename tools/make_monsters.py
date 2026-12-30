"""Bake the three original low-poly creatures. Run with Python 3 from the repo."""
from math import sin, cos, pi
import glb_mesh as mesh
from glb_mesh import lathe, face, beam, oval, save

# Mint jelly with a sprout, scalloped foot, cheek flecks and catchlights.
lathe((0,0,0),[(0,0,0,'157a71'),(.01,.41,.35,'137c74'),(.12,.54,.48,'159a82'),
               (.29,.52,.48,'19be96'),(.49,.47,.43,'35dbab'),(.64,.39,.36,'5fe9bc'),
               (.76,.23,.22,'82f5cd'),(.8,0,0,'ffffff')],24)
for s in [-1,1]:
    oval((s*.37,.105,-.22),(.19,.105,.2),'22ae8c')
    oval((s*.169,.371,-.448),(.067,.102,.037),'102238')
    oval((s*.169-.014,.415,-.482),(.024,.027,.013),'ffffff',8,6)
    oval((s*.298,.294,-.393),(.062,.029,.021),'ff867b')
    oval((s*.122,.891,0),(.14,.056,.062),'b0ea46' if s>0 else '6dbc3e')
    beam((0,.29,-.488),(s*.056,.312,-.485),.012,'1a4140')
beam((0,.76,0),(0,.9,0),.024,'509132')
oval((-.18,.665,-.286),(.071,.034,.019),'d7fff2')
oval((-.282,.583,-.282),(.025,.025,.02),'aeffee')
save('slime.glb')

# Night bat. The wing ribs and membranes share their shoulder node.
oval((0,.328,0),(.274,.303,.238),'38204f')
oval((0,.186,-.152),(.157,.173,.095),'9d70ad')
oval((0,.46,-.052),(.326,.249,.224),'503068')
for s in [-1,1]:
    lathe((s*.18,.51,0),[(0,0,0,'452259'),(.025,.15,.1,'603969'),(.36,0,0,'ffffff',s*.15)],7)
    face((s*.14,.609,-.108),(s*.284,.6,-.093),(s*.303,.805,-.038),'eb7996')
    oval((s*.132,.446,-.261),(.078,.067,.031),'ffb328')
    oval((s*.132,.444,-.29),(.019,.052,.01),'291a33',8,6)
    beam((s*.055,.49,-.28),(s*.222,.56,-.233),.023,'271732')
    lathe((s*.072,.311,-.235),[(-.1,0,0,'fff2d3'),(0,.036,.03,'fff2d3'),(.01,0,0,'ffffff')],6)
    mesh.node='left_wing' if s<0 else 'right_wing'
    def wing(x,y,z):return s*x,y,z
    shoulder=wing(.19,.39,0)
    wrist=wing(.631,.733,-.053)
    rim=[shoulder,wing(.412,.078,.12),wing(.514,.258,.108),wing(.69,.15,.135),
         wing(.796,.355,.084),wing(.947,.271,.082),wing(1.01,.451,.039),wing(1.16,.527,0)]
    for k in range(len(rim)-1):
        a,b=rim[k:k+2]
        face(wrist,a,b,'8d43ac' if k%2 else '682e93')
        face(wrist,b,a,'753690')
    for k in (0,1,3,5,7):beam(wrist,rim[k],.033 if k in (0,7) else .014,'381a52')
    oval(wrist,(.053,.057,.055),'dd8850',8,6)
    mesh.node='body'
save('night_bat.glb')

# Stacked chamfered basalt, golden inlays and moss shelves.
def stone(x,y,z,w,h,d,c):
    lathe((x,y,z),[(0,0,0,c),(0,w*.79,d*.79,c),(.14*h,w,d,c),
                   (.82*h,w,d,c),(h,w*.8,d*.8,c),(h,0,0,c)],8,pi/8)


def crystal(x,y,z,r,h):
    lathe((x,y,z),[(-h,0,0,'c45616'),(0,r,r*.58,'ff9b1d'),
                   (h,0,0,'ffff99')],5)


stone(0,.66,0,.49,.56,.35,'39414b')
stone(0,1.11,0,.62,.69,.414,'5b6873')
stone(0,1.69,0,.415,.62,.382,'303947')
stone(0,2.208,0,.456,.184,.395,'829b3e')
crystal(0,1.46,-.416,.192,.28)
crystal(0,1.46,-.508,.095,.148)
for s in [-1,1]:
    oval((s*.154,2.019,-.356),(.11,.044,.028),'ffb927',8,6)
    beam((s*.05,2.07,-.36),(s*.31,2.136,-.328),.063,'69747e')
    beam((s*.185,1.46,-.396),(s*.409,1.6,-.318),.025,'ffac2f')
    mesh.node='left_thigh' if s<0 else 'right_thigh'
    stone(s*.265,0,-.09,.284,.315,.438,'4a515b')
    stone(s*.265,.26,0,.221,.523,.303,'313845')
    stone(s*.265,.345,-.252,.18,.25,.127,'78848a')
    mesh.node='left_upper_arm' if s<0 else 'right_upper_arm'
    stone(s*.669,.545,-.09,.296,.556,.367,'505e69')
    stone(s*.669,1.02,0,.211,.64,.278,'293342')
    stone(s*.669,1.426,0,.358,.465,.462,'687480')
    stone(s*.669,1.833,0,.357,.118,.454,'88ad43')
    crystal(s*.72,1.96,0,.084,.179)
    for k in [-1,0,1]:
        stone(s*.669+k*.146,.532,-.384,.077,.242,.098,'303843')
    mesh.node='body'
save('rock_golem.glb')

# River koi, nose along +Z. The narrow caudal peduncle is the tail hinge.
mesh.node='koi'
rings=[(-.19,.013,.021),(-.13,.028,.045),(-.045,.049,.066),
       (.04,.054,.069),(.12,.046,.056),(.181,.029,.032),(.205,.011,.012)]
def flank(section,i):
    z,w,h=rings[section]
    a=i*pi/6
    return w*cos(a),h*sin(a),z

for j in range(len(rings)-1):
    for i in range(12):
        a,b,c,d=flank(j,i),flank(j,i+1),flank(j+1,i+1),flank(j+1,i)
        paint='fff1ce' if i<6 else 'edd8af'
        if (j==4 and i<6) or (j==2 and 2<=i<=6) or (j==1 and i<3):
            paint='ff4d09' if i in (2,3) else 'f23508'
        if (j==3 and i in (0,1)) or (j==1 and i in (4,5)):
            paint='302f39'
        face(a,b,c,paint)
        face(a,c,d,paint)
for i in range(12):
    face((0,0,.206),flank(-1,i),flank(-1,i+1),'f8a568')
    face((0,0,-.191),flank(0,i+1),flank(0,i),'ed9634')

def fan(base,points):
    for i,(a,b) in enumerate(zip(points,points[1:])):
        face(base,a,b,('ff9324','ffbd51','ffe4a4')[i%3])

fan((0,0,-.16),[(0,.02,-.18),(0,.071,-.265),(0,.045,-.257),
                 (0,0,-.225),(0,-.044,-.257),(0,-.069,-.264),(0,-.02,-.18)])
fan((0,.052,-.01),[(0,.037,-.139),(0,.078,-.08),(0,.089,.019),(0,.054,.05)])
for side in (-1,1):
    fan((side*.043,0,.09),[(side*.05,0,.048),(side*.084,-.011,-.012),
                           (side*.113,-.015,.012),(side*.099,-.012,.048),(side*.055,0,.082)])
    oval((side*.037,.015,.145),(.01,.012,.012),'13131b',8,4)
    oval((side*.043,.021,.149),(.004,.004,.004),'fffdea',6,3)
save('river_koi.glb')
