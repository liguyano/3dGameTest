"""Run with Python 3 to rebuild the bow and arrow held and world models."""
from math import sin, cos, pi
from glb_mesh import face, beam, save

# Yew limbs with a pale inset, brass collars and wrapped leather grip.
for sign in [-1,1]:
    sections=[(0,0,.019,.021),(.088,0,.018,.021),(.104,0,.022,.024),
              (.127,.003,.019,.02),(.19,.009,.018,.016),(.27,-.012,.017,.013),
              (.34,-.054,.015,.011),(.405,-.115,.013,.009),
              (.461,-.159,.011,.008),(.497,-.166,.008,.007),(.52,-.15,.006,.006)]
    def point(section,i):
        y,z,w,d=section
        a=pi*i/4
        return (cos(a)*w,sign*y,z+sin(a)*d)
    for j,(a,b) in enumerate(zip(sections,sections[1:])):
        for i in range(8):
            col=['9c4721','e48a3d','e48a3d','9c4721','512919','e4ad61','e4ad61','512919'][i]
            if j==0: col='40262a'
            if j in (1,8):col='efb64a'
            if j==9:col='37242a'
            u,v,w,t=point(a,i),point(b,i),point(b,i+1),point(a,i+1)
            face(u,v,w,col)
            face(u,w,t,col)
    for i in range(7):
        beam((0,sign*(.003+.012*i),0),(0,sign*(.011+.012*i),0),.023,'77402c')
    beam((0,sign*.52,-.15),(0,0,-.15),.0019,'f3e2b8')
save('yew_bow.glb')

# Nock at zero, steel broadhead at +0.72 m.
beam((0,0,0),(0,0,.655),.006,'cb873f')
for z in (.018,.132,.637):
    beam((0,0,z),(0,0,z+.012),.007,'edca6e')
for i in range(3):
    a=i*2*pi/3
    x,y=.023*cos(a),.023*sin(a)
    face((0,0,.032),(x,y,.024),(x,y,.095),'b53520')
    face((0,0,.032),(x,y,.095),(0,0,.136),'f5d698')
for sign in (-1,1):
    for side in (-1,1):
        face((0,0,.72),(sign*.026,0,.644),(0,side*.009,.662),'b6d6e2' if sign==side else '54748a')
save('broadhead_arrow.glb')
