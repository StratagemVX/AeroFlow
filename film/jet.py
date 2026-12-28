import numpy as np,moderngl as gl,sys
from math import *
from functools import lru_cache
C=gl.create_standalone_context(backend='egl')
W,H=720,580
fb=C.simple_framebuffer((W,H));fb.use()
A=np.array
shader="""
uniform sampler2D tex;
uniform float clock;
uniform vec3 sun;
float noise(vec2 p){return texture(tex,p/256.).r;}
float cloud(vec2 p){mat2 r=mat2(.8,.6,-.6,.8);float a=noise(p)*.52;p=r*p*2.13;a+=noise(p)*.26;p=r*p*2.15;a+=noise(p)*.13;p=r*p*2.03;return a+noise(p)*.066+noise(p*2.)*.033;}
vec3 env(vec3 d){
 float h=abs(d.y);
 vec3 col=mix(vec3(.99,.62,.38),vec3(.09,.25,.51),smoothstep(0.,.32,h));
 vec2 uv=d.xz/(.015+h)*2.25+vec2(clock*.12,0.);
 float n=cloud(uv);
 float c=smoothstep(.42,.75,n)*smoothstep(.009,.12,h);
 vec3 clouds=mix(vec3(1.,.77,.63),vec3(.28,.32,.47),smoothstep(.38,.83,n));
 if(d.y<0.){col=mix(vec3(.92,.54,.41),vec3(.08,.19,.32),smoothstep(0.,.15,h));
 c=smoothstep(.28,.76,n)*smoothstep(.0,.09,h);
 clouds=mix(vec3(1.,.72,.44),vec3(.28,.28,.43),smoothstep(.32,.76,n));}
 float g=max(dot(d,sun),0.);
 return mix(col,clouds,c)+vec3(1.,.55,.21)*(pow(g,8.)*.34+pow(g,135.)*.5+pow(g,940.)*.79+3.*smoothstep(.99956,.99986,g));
}
"""
sky=C.program(vertex_shader="""#version 330
out vec2 uv;
void main(){uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2)*2.-1.;gl_Position=vec4(uv,0.,1.);}""",fragment_shader="""#version 330
in vec2 uv;uniform mat3 cam;out vec4 frag;
"""+shader+"""
void main(){vec3 d=normalize(cam*vec3(uv.x*.52,uv.y*.419,1.));vec3 v=env(d);
float g=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.00583))))-.5;
frag=vec4(v*(1.-dot(uv,uv)*.13)+g*.022,1.);}""")
bg=C.vertex_array(sky,[])
pr=C.program(vertex_shader="""#version 330
uniform mat4 vp;
in vec3 p,n,col;out vec3 pos,no,al;
void main(){pos=p;no=n;al=col;gl_Position=vp*vec4(p,1.);}""",fragment_shader="""#version 330
in vec3 pos,no,al;uniform vec3 eye;out vec4 frag;
"""+shader+"""
void main(){
vec3 N=normalize(no),V=normalize(eye-pos);if(dot(V,N)<0.)N=-N;
float fres=pow(1.-max(0.,dot(N,V)),3.);
vec3 R=reflect(-V,N);float nl=max(.0,dot(N,sun));
vec3 col=al*(mix(vec3(.34,.35,.48),vec3(.58,.72,.93),.5+.5*N.y)+nl*vec3(.98,.6,.26));
col+=env(R)*(.108+.42*fres)+vec3(1.,.7,.35)*pow(max(dot(sun,R),0.),80.)*.79;
float radius=length(pos.yz);
if(radius<2.01&&abs(pos.x)<12.){float seam=smoothstep(.475,.499,abs(fract(pos.x*.54)-.5));col*=1.-seam*.1;}
if(al.x>1.5)col=al-vec3(2.,0.,0.);
frag=vec4(col,1.);
}""")
tex=C.texture((256,256),1,np.random.default_rng(15).integers(0,256,(256,256),dtype='uint8').tobytes());tex.build_mipmaps();tex.use(0)
def unit(x):return x/np.linalg.norm(x)
vs=[]
@lru_cache(None)
def rgb(h):
 if type(h)!=str:return h
 return tuple(int(h[i:i+2],16)/255 for i in (0,2,4))
def poly(ps,color,ns=None):
 if ns is None:
  a,b,c=map(A,ps[:3]);n=np.cross(b-a,c-a);ns=[unit(n)]*len(ps)
 for k in range(2,len(ps)):
  for j in [0,k-1,k]:vs.append((*ps[j],*ns[j],*rgb(color)))
def tube(profile,y,z,col,num=44):
 for idx,(x,r) in enumerate(profile):
  a,b=profile[max(0,idx-1)],profile[min(idx+1,len(profile)-1)]
  slope=atan2(a[1]-b[1],b[0]-a[0])
  pp=[];nn=[]
  for i in range(num):
   t=2*pi*i/num;pp.append([x,y+r*cos(t),z+r*sin(t)]);nn.append([sin(slope),cos(slope)*cos(t),cos(slope)*sin(t)])
  if idx:
   for i in range(num):poly([prev[i-1],prev[i],pp[i],pp[i-1]],col,[norm[i-1],norm[i],nn[i],nn[i-1]])
  prev,norm=pp,nn
white='eaf2fc';blue='0044bd';dark='061124';silver='adbcd2'
tube([(-18,.1),(-16,.94),(-13,1.46),(-10,1.81),(-8,1.93),(12,1.93),(14,1.84),(15.4,1.6),(16.5,1.19),(17.5,.8),(17.91,.45),(18,.022)],0,0,white,72)
for k in [-1,1]:
 def panel(points,color):poly([(x,y,z*k) for x,y,z in points],color)
 for i in range(34):
  x=-8.4+i*.635
  for r,col,z in [(.193,silver,1.914),(.156,dark,1.924)]:
   panel([(x+r*sin(t*pi/8),.36+r*1.33*cos(t*pi/8),z) for t in reversed(range(16))],col)
 for x in [-9,13.12]:
  for w,h,z,col in [(.49,.87,1.91,'5c738b'),(.44,.82,1.92,white),(.15,.21,1.933,dark)]:
   panel([(x+sx*w,.02+sy*h,z) for sx,sy in [(-1,-1),(1,-1),(1,1),(-1,1)]],col)
 for j in range(7):
  y=-.32-j*.075
  panel([(x,t,sqrt(1.942**2-t*t))for x,t in [(-9,y),(12,y),(12,y-.079),(-9,y-.079)]],blue if j<5 else '24bad1')
 for x,b,r,s in [(14.12,15.18,1.87,1.71),(15.28,16.14,1.67,1.43),(16.21,17.35,1.42,.88)]:
  panel([(x,.2,r),(b,.2,s),(b-.48,.89,s-.06),(x-.42,.89,r-.14)],dark)
 panel([(4,-.5,1),(-5,-.5,1),(-9,1.05,17),(-7.3,1.05,17)],'b6cadd')
 panel([(4,-.49,1),(-7.3,1.06,17),(-6.6,1.06,17),(4.7,-.49,1)],white)
 for j in range(1,9):
  def wing(u,v):return (4-11.3*u-v*(9-7.3*u),-.477+1.55*u,1+16*u)
  u=j/9
  panel([wing(u,.02),wing(u,.99),wing(u+.006,.99),wing(u+.006,.02)],'516d85')
 for f in [.16,.68,.84]:
  panel([wing(.11,f),wing(1,f),wing(1,f+.008),wing(.11,f+.008)],'52687f')
 panel([(-9,1.05,17),(-6.6,1.05,17),(-8.54,3.54,17.95),(-9.52,3.54,17.95)],blue)
 tube([(-8.88,.01),(-8.72,.125),(-8.53,.005)],3.49,17.95*k,(3.,.1,.19) if k<0 else (2.2,1.,.56),10)
 panel([(-12,.52,0),(-16,.53,0),(-18,1.28,6.87),(-16,1.28,6.87)],white)
 panel([(-11,1,.14),(-16.9,.4,.14),(-18.47,6.98,.1),(-16.42,6.98,.1)],blue)
 for h in [2.45,3.36]:panel([(-17.22,h,.19),(-17.38,h+.52,.19),(-14.9,h+1.52,.19),(-14.3,h+.97,.19)],white)
 panel([(3,.05,5.5),(-1,-.29,5.5),(1,-2.11,5.5),(4,-1.91,5.5)],silver)
 z=k*5.5
 for profile,col in [([(-.73,.14),(.6,.78),(1.4,.98)],'485973'),([(.45,.84),(1,1.27),(2,1.42),(4,1.46),(4.7,1.32)],blue),([(4.67,1.32),(4.87,1.28),(4.94,1.18),(4.78,1.1)],white),([(4.4,.01),(4.42,1.26)],'020816'),([(4.42,.3),(4.99,.01)],silver)]:
  tube(profile,-1.94,z,col)
 for j in range(23):
  a=j*pi*2/23
  poly([(4.52,-1.94+cos(a+t)*r,z+sin(a+t)*r)for t,r in [(0,.22),(.08,.22),(.33,1.16),(.22,1.16)]],'485373')
vao=C.vertex_array(pr,[(C.buffer(A(vs,'f4')),'3f 3f 3f','p','n','col')])
def render(t,end):
 q=t/18
 angle=(1.02+q*2.82) if not end else (3.86+1.84*q)
 el=-.055+.398*sin(q*pi) if not end else .42-.49*q
 d=(54-14*sin(q*pi)) if not end else 45+57*q*q
 eye=A([sin(angle)*cos(el),sin(el),cos(angle)*cos(el)])*d
 D=unit(-eye);R=unit(np.cross(D,[0,1,0]));B=np.cross(R,D)
 bank=.103*sin(q*2*pi)
 R,B=R*cos(bank)+B*sin(bank),B*cos(bank)-R*sin(bank)
 view=np.eye(4);view[:3,:3]=[R,-B,D];view[:3,3]=-view[:3,:3]@eye
 vp=A([[1/.52,0,0,0],[0,1/.419,0,0],[0,0,1.001,-1],[0,0,1,0]])@view
 fb.clear();C.disable(gl.DEPTH_TEST)
 for prog in [sky,pr]:prog['clock']=t;prog['sun']=tuple(unit(A([-.91,.136,-.28]) if not end else unit(A([1.,.12,-.1]))))
 sky['cam'].write(view[:3,:3].astype('f4').tobytes());bg.render(vertices=3)
 C.enable(gl.DEPTH_TEST);pr['eye']=tuple(eye);pr['vp'].write(vp.T.astype('f4').tobytes());vao.render()
 return fb.read(components=3,alignment=1)
if len(sys.argv)==1:
 from PIL import Image
 for i in range(6):Image.frombytes('RGB',(W,H),render(i%3*6+2,i>2)).resize((305,246)).save('air%d.jpg'%i)
else:
 for i in range(540):sys.stdout.buffer.write(render(i/30,int(sys.argv[1])))
