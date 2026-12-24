"""Turns the renders into the plugin's pictures.   python3 assets.py RENDERDIR ../../res
Light is stored as the root of what it is, so the plugin only has to square it (ui/Display.cpp, ui/FxEditor.cpp)."""
import sys, random, math
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFilter
src,out=sys.argv[1:3]; S=960; PW,PH=2400,1312; rng=np.random.default_rng(7)
def exr(n,size):
    import bpy; i=bpy.data.images.load(f'{src}/{n}.exr'); w,h=i.size; a=np.empty(w*h*4,np.float32); i.pixels.foreach_get(a); a=np.nan_to_num(a.reshape(h,w,4)[::-1,:,:3]).clip(0,60)
    if (w,h)!=size: a=cv2.resize(a,size,interpolation=cv2.INTER_AREA if w>size[0] else cv2.INTER_CUBIC).clip(0)
    return a.astype(np.float64)
def jpg(a,n,q=92): Image.fromarray((np.clip(a,0,1)*255+rng.random(a.shape)*.999).clip(0,255).astype('uint8')).save(f'{out}/{n}.jpg',quality=q,subsampling=0)
def root(L,knee=.55): t=np.where(L>knee,knee+(1-knee)*(1-1/(1+(L-knee).clip(0)/(1-knee))),L); return np.sqrt(t.clip(0,1))      # a soft shoulder, then the root
blur=lambda a,r: cv2.GaussianBlur(a.astype(np.float32),(0,0),r).astype(np.float64)
yy,xx=np.mgrid[0:S,0:S].astype(float)/S
def noise(o,s,seed):      # soft clouds
    r=np.random.default_rng(seed); a=np.zeros((S,S)); k=1.
    for i in range(o): n=s*2**i; g=r.random((n+2,n+2)).astype(np.float32); a+=k*cv2.resize(g,(S,S),interpolation=cv2.INTER_CUBIC); k*=.52
    return (a-a.min())/(a.max()-a.min())
# ---- the sky: dark above, the last light behind the hills, the milky way, thin clouds, stars
t=(yy/.42).clip(0,1); sky=np.array((.0016,.0052,.0085))*(1-t)[...,None]+np.array((.020,.066,.066))*(t**2.4)[...,None]
b=np.exp(-(((xx-.30)*.62+(yy-.02)*.90-.05)/.075)**2); d=noise(6,5,4); band=b*(d**1.6)*(1-.75*np.exp(-(((xx-.30)*.62+(yy-.02)*.90-.052)/.016)**2)*noise(5,9,9)); sky+=band[...,None]*np.array((.030,.040,.046))*(1-t)[...,None]**.6
cl=(noise(6,3,12)*np.exp(-((yy-.30)/.09)**2)-.42).clip(0)*1.7; sky+=cl[...,None]*np.array((.016,.034,.034)); sky*=1+.0*xx[...,None]
st=np.zeros((S,S,3))
for i in range(900):
    x,y=rng.random()*S,rng.random()**1.25*.40*S; mag=rng.pareto(1.55)*.020+.012
    if rng.random()<.45: q=rng.random(); x,y=q*S,(.055-(q-.30)*.62)/.90*S+.02*S+rng.normal(0,38)
    if not(1<x<S-3 and 1<y<S*.41): continue
    c=np.array(((1,.86,.70),(.80,.90,1),(.95,1,1))[rng.integers(3)])*min(mag,.85)*(1-(y/S/.43)**3); xi,yi=int(x),int(y); st[yi,xi]+=c; st[yi,xi+1]+=c*.45; st[yi+1,xi]+=c*.45; st[yi+1,xi+1]+=c*.2
    if mag>.22: st[yi-2:yi+4,xi-2:xi+4]+=c*.06
sky+=st+blur(st,3)*.8
n=Image.open(f'{src}/night.png').convert('RGBA').resize((S,S),Image.LANCZOS); a=np.asarray(n).astype(float)/255; al=a[...,3:]; haze=np.exp(-((yy-.415)/.022)**2)[...,None]*np.array((.010,.030,.029))
L=sky*(1-al)+(a[...,:3]**2)*al*.95+haze*(.35+.65*(1-al)); jpg(np.sqrt(L.clip(0,1)),'night',94)
# ---- the lights
jpg(root(exr('beam',(S,S))*1.05),'beam'); jpg(root(exr('glow',(S,S))*np.array((1.5,1.0,1.4))*.62+blur(exr('glow',(S,S)),9)*.35),'glow'); f=exr('farm',(S,S)); jpg(root(f*np.array((.021,.017,.013))+f.clip(0,.35)*np.array((.42,.38,.34))+blur(f.clip(0,6),6)*.045+blur(f.clip(0,6),26)*.10),'farm')
# ---- the beam in the air: from the ship's belly down to the corn, soft at its edges, dust in it
y0,yg=.215,.735; q=((yy-y0)/(yg-y0)); h=.062+(.40-.062)*q.clip(0,1.4); u=(xx-.5)/h; core=(1-u*u).clip(0)**1.7+.45*(1-(u/1.0)**2).clip(0)**.6*.35; fall=(.062/h)**.95; rays=np.interp(u.clip(-1.2,1.2),np.linspace(-1.2,1.2,64),.78+.44*np.convolve(np.random.default_rng(3).random(66),np.ones(3)/3,'valid'))
bottom=1-((yy-(yg+.12*np.sqrt((1-u*u).clip(0))))/.07).clip(0,1); I=core*fall*rays*(q>0)*(q/.03).clip(0,1)*bottom*(.80+.40*noise(6,6,31)); I+=np.exp(-((xx-.5)/.10)**2-((yy-y0)/.07)**2)*.20
du=np.zeros((S,S))
for i in range(420): x,y=rng.random(),y0+rng.random()*(yg-y0); du[int(y*S),int(x*S)]=rng.random()**3*3
du=blur(du,.9)*2.2*core*(q>0)*bottom; C=(I*.50+du*.16)[...,None]*np.array((.26,1,.17))+(I**3*.55)[...,None]*np.array((.5,.6,.35)); jpg(root(C),'cone',93)
# ---- what the pane mirrors: a tall window far off to the left, the rim's light, a breath of dust
def pane():
    m=Image.new('L',(S*2,S*2),0); d=ImageDraw.Draw(m)
    def P(u,v): r=.80-.17*u; a=math.radians(203+48*v); return (S+S*r*math.cos(a)*1.0,S+S*r*math.sin(a))
    for u0,u1 in((0,.44),(.52,.96)):
        for v0,v1 in((0,.46),(.54,1)): d.polygon([P(u0,v0+(v1-v0)*k/12) for k in range(13)]+[P(u1,v1+(v0-v1)*k/12) for k in range(13)],fill=255)
    return np.asarray(m.filter(ImageFilter.GaussianBlur(9)).resize((S,S),Image.LANCZOS)).astype(float)/255
R=np.hypot(xx-.5,yy-.5)*2; ang=np.arctan2(yy-.5,xx-.5); g=pane()*.030*(1-.55*noise(4,4,2))+blur(pane(),22)*.018+np.exp(-((R-.965)/.030)**2)*(.020+.030*np.cos(ang+2.3).clip(0))+np.exp(-((R-.93)/.05)**2)*.022*np.cos(ang-.75).clip(0)**2
sp=np.zeros((S,S)); 
for i in range(70): a_=rng.random()*6.28; r=.5*(.60+.38*rng.random()**.6); sp[int(S*(.5+r*math.sin(a_)*.98)),int(S*(.5+r*math.cos(a_)*.98))]=.35*rng.random()**2
G=g[...,None]*np.array((.86,.97,1))+blur(sp,.8)[...,None]*np.array((.8,.9,.85)); jpg(np.sqrt(G.clip(0,1)),'glass',95)
# the pane's edge lies in shadow: in the night picture itself
# ---- the ship, the cow
for a_,b_ in(('ship','ship'),): Image.open(f'{src}/{a_}.png').convert('RGBA').save(f'{out}/{b_}.png')
w,h=Image.open(f'{src}/ship.png').size; jpg(root(exr('shipglow',(w,h))*1.1),'shipglow')
import os
c0=Image.open(f'{src}/cow00.png'); w,h=c0.size; sh=Image.new('RGBA',(w*8,h*7),(0,0,0,0))
for i in range(56): p=f'{src}/cow{i:02d}.png'; sh.paste(Image.open(p if os.path.exists(p) else f'{src}/cow00.png').convert('RGBA').resize((w,h)),(i%8*w,i//8*h))
sh.save(f'{out}/cow.png',optimize=False)
# ---- the panel: rendered, then lived with - dust, prints and hair-thin scratches, only between the parts
M=6.55; ring=lambda r:r*1.27+(.10 if r<.8 else .17); k=PW/15
def wells(pro):
    if not pro: return [(s*(M-ring(.74)),y,ring(.74)) for s in(-1,1) for y in(1.55,-1.25)]
    e=M-ring(.44); return [(x,y,ring(.44)) for x in(-e,-e+1.60,e-1.60,e) for y in(1.55,-1.25)]
for name in('easy','pro'):
    im=Image.open(f'{src}/{name}.png').convert('RGB').resize((PW,PH),Image.LANCZOS); random.seed(12)
    if os.path.exists(f'{src}/easy_name.png'):       # the same lettering on both, from the finer picture; its edge runs out softly
        nm=Image.open(f'{src}/easy_name.png').convert('RGB'); nw,nh=nm.size[0]//2,nm.size[1]//2; nm=nm.resize((nw,nh),Image.LANCZOS); m=Image.new('L',(nw,nh),0); ImageDraw.Draw(m).rectangle((10,10,nw-11,nh-11),fill=255); im.paste(nm,(round(.045*PW),round((1-.955)*PH)),m.filter(ImageFilter.GaussianBlur(4)))
    free=Image.new('L',(PW,PH),255); d=ImageDraw.Draw(free); X=lambda x:(x+7.5)*k; Y=lambda y:(4.1-y)*k
    for x,y,r in wells(name=='pro')+[(0,0,3.52)]: r+=.10; d.ellipse((X(x-r),Y(y+r),X(x+r),Y(y-r)),fill=0)
    d.rectangle((0,0,PW,Y(2.86)),fill=0); d.rectangle((X(4.7),Y(-3.15),PW,PH),fill=0); [d.rectangle((X(x)-.9*k,Y(y),X(x)+.9*k,Y(y-1.9 if name=='easy' else y-1.45)),fill=0) for x,y,r in wells(name=='pro')]
    wear=Image.new('L',(PW,PH),0); d=ImageDraw.Draw(wear)
    for i in range(300): x,y=random.uniform(.03,.97)*PW,random.uniform(.17,.96)*PH; r=random.choice((.5,.5,.6,.8,1.2)); d.ellipse((x-r,y-r,x+r,y+r),fill=random.randint(40,130))
    for i in range(26): x,y=random.uniform(.05,.93)*PW,random.uniform(.20,.95)*PH; l,q=random.uniform(18,90),random.uniform(-.5,.5); d.line((x,y,x+l,y+q*l*.5),fill=random.randint(26,62),width=1)
    pr=Image.new('L',(PW,PH),0); d=ImageDraw.Draw(pr)        # two finger prints, hardly there
    for cx,cy,an in((X(-3.95),Y(-2.95),.5),(X(4.0),Y(-2.75),-.4)):
        for j in range(11):
            r=6+j*4.2; pts=[(cx+(r*.72*math.cos(t_))*math.cos(an)-(r*math.sin(t_))*math.sin(an)+1.6*math.sin(5*t_+j),cy+(r*.72*math.cos(t_))*math.sin(an)+(r*math.sin(t_))*math.cos(an)) for t_ in np.linspace(.2+.1*j,5.9,40)]; d.line(pts,fill=random.randint(18,34),width=2)
    w_=np.asarray(wear.filter(ImageFilter.GaussianBlur(.6))).astype(float)+np.asarray(pr.filter(ImageFilter.GaussianBlur(1.1))).astype(float)*.28; w_*=np.asarray(free.filter(ImageFilter.GaussianBlur(4))).astype(float)/255; a=np.asarray(im).astype(float); a+=(np.array((178,190,190))-a)*(w_/255*.62)[...,None].clip(0,1); jpg(a/255,f'panel_{name}',93)
    L=exr(f'{name}_glow',(PW,PH)); jpg(root(L*np.array((1.15,1,1.2))*1.0+blur(L.clip(0,3),5)*.22+blur(L.clip(0,3),22)*.20,.45),f'light_{name}',93)
# ---- the knob, 96 positions
q=Image.open(f'{src}/knob00.png').size[0]; sh=Image.new('RGBA',(q*12,q*8),(0,0,0,0))
for i in range(96): p=f'{src}/knob{i:02d}.png'; sh.paste(Image.open(p if os.path.exists(p) else f'{src}/knob00.png').convert('RGBA').resize((q,q)),(i%12*q,i//12*q))
a=np.asarray(sh).copy(); al=a[...,3].astype(float); a[...,3]=np.where(al<5,0,al); Image.fromarray(a[...,3]).save(f'{out}/knobs_alpha.png',optimize=True); c=a[...,:3].copy(); c[al<5]=0; Image.fromarray(c).save(f'{out}/knobs.jpg',quality=92,subsampling=0)
