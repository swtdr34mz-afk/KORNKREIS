"""The front of the ship (the panel's own units: 15 x 8.2, the origin in the middle, fx/FxLayout.h): a titanium plate, the
saucer's collar round the porthole with its 28 lamps, the wells of the knobs with their light guides, the raised name.
   python3 front.py OUTDIR PERCENT SAMPLES easy|pro [glow]     glow: only what the panel's own lights throw on it
   python3 front.py OUTDIR PERCENT SAMPLES knob [n ...]        96 pictures of the knob, turned"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
import numpy as np
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; glow='glow' in sys.argv; D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../fonts/')
C.reset(4); W,H=15.0,8.2; GREEN=(.235,1.0,.085)
M=6.55; ring=lambda r:r*1.27+(.10 if r<.8 else .17)
def knobs(pro):
    if not pro: return [(s*(M-ring(.74)),y,.74) for s in(-1,1) for y in(1.55,-1.25)]
    e=M-ring(.44); i=e-1.60; return [(x,y,.44) for x in(-e,-i,i,e) for y in(1.55,-1.25)]
# ---- metals
def brushed(name,col,rough,sx=.35,sy=60,b=.16,rv=.10,coat=0):
    m=mat(name,col,rough,1,rvar=0,aniso=.55,coat=coat); nt=m.node_tree; p=nt.nodes['Principled BSDF']; L=nt.links.new
    tc=nt.nodes.new('ShaderNodeTexCoord'); mp=nt.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(sx,sy,1); L(tc.outputs['Object'],mp.inputs['Vector'])
    n=nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=3; n.inputs['Detail'].default_value=8; L(mp.outputs[0],n.inputs['Vector']); bp=nt.nodes.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=b; bp.inputs['Distance'].default_value=.004; L(n.outputs['Fac'],bp.inputs['Height']); L(bp.outputs[0],p.inputs['Normal'])
    c=nt.nodes.new('ShaderNodeTexNoise'); c.inputs['Scale'].default_value=.55; c.inputs['Detail'].default_value=6; c.inputs['Roughness'].default_value=.62; L(tc.outputs['Object'],c.inputs['Vector'])     # handled for years: clouds in the shine
    r=nt.nodes.new('ShaderNodeMapRange'); r.inputs[1].default_value=.30; r.inputs[2].default_value=.72; r.inputs[3].default_value=rough-rv; r.inputs[4].default_value=rough+rv; L(c.outputs['Fac'],r.inputs['Value']); L(r.outputs[0],p.inputs['Roughness']); return m
plate=brushed('plate',(.060,.069,.074),.40); frame=brushed('frame',(.090,.100,.104),.30); edge=mat('edge',(.42,.46,.47),.16,1,.02,60,rvar=.04); dark=mat('dark',(.006,.007,.008),.55,.3,.05,90)
collar=turned('collar',(.135,.150,.155),.27,.80,70); rim=turned('rim',(.46,.50,.51),.17,.75,90); track=turned('track',(.045,.051,.054),.38,.6,60); well=turned('well',(.050,.057,.060),.42,.5,80)
ink=mat('ink',(.60,.68,.64),.5,.2,rvar=0); glyph=mat('glyph',(.004,.005,.005),.7); steel=mat('steel',(.55,.58,.60),.20,1,.03,50,rvar=.05)
pane=mat('pane',(.0006,.0008,.0008),.9,0,rvar=0); pane.node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value=0     # (what the glass mirrors comes in assets.py)
def lamp(name,on,col,s,base=(.030,.075,.022)):
    m=mat(name,base,.12,0,rvar=0,coat=1,emit=col if on else None,es=s); m.node_tree.nodes['Principled BSDF'].inputs['Subsurface Weight'].default_value=.0; return m
bulb=lamp('bulb',glow,GREEN,4); guide=lamp('guide',glow,GREEN,3.2,(.016,.040,.012)); neon=lamp('neon',True,GREEN,4 if glow else 1.5,(.10,.3,.06))
fonts={}
def text(t,x,y,z,size,font,m,al='LEFT',sp=1.0,ext=0,bev=0):
    f=fonts.setdefault(font,bpy.data.fonts.load(os.path.abspath(D+font+'.ttf'))); c=bpy.data.curves.new('t','FONT'); c.body=t; c.font=f; c.size=size; c.align_x=al; c.align_y='BOTTOM_BASELINE'; c.space_character=sp; c.extrude=ext; c.bevel_depth=bev; c.bevel_resolution=3
    o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); o.location=(x,y,z); c.materials.append(m); bpy.context.view_layer.update(); return o
def cutrect(x0,y0,x1,y1,c,tl=0,tr=0,bl=0,br=0):        # a rectangle with cut corners
    return [(x0+(bl or c),y0),(x1-(br or c),y0),(x1,y0+(br or c)),(x1,y1-(tr or c)),(x1-(tr or c),y1),(x0+(tl or c),y1),(x0,y1-(tl or c)),(x0,y0+(bl or c))]
def circ(x,y,r,n=160): return [(x+r*math.cos(2*math.pi*i/n),y+r*math.sin(2*math.pi*i/n)) for i in range(n)]
def caps(x,y,w,h,n=16): r=h/2; return [(x+w/2-r+r*math.cos(a),y+r*math.sin(a)) for a in np.linspace(-math.pi/2,math.pi/2,n)]+[(x-w/2+r+r*math.cos(a),y+r*math.sin(a)) for a in np.linspace(math.pi/2,3*math.pi/2,n)]
def slab(outer,holes,z0,z1,m,r=.03,seg=5):
    cu=bpy.data.curves.new('s','CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'
    for ps in [outer]+holes:
        sp=cu.splines.new('POLY'); sp.points.add(len(ps)-1); sp.use_cyclic_u=True
        for p,q in zip(sp.points,ps): p.co=(q[0],q[1],0,1)
    cu.extrude=(z1-z0)/2-r; cu.bevel_depth=r; cu.bevel_resolution=seg; cu.offset=-r
    o=bpy.data.objects.new('slab',cu); C.sc.collection.objects.link(o); o.location.z=(z0+z1)/2; cu.materials.append(m); return o
def seg(cx,cy,a,r0,r1,w,z,m):    # one light guide of a knob's ring
    r=(r0+r1)/2; box(cx+r*math.sin(a),cy+r*math.cos(a),z,w,r1-r0,.05,m,.012,(0,0,-a))
def screw(x,y,a):
    link(lathe([(.150,-.10),(.150,.0),(.142,.012),(.118,.012),(.112,-.02)],edge,48),'s',None,(x,y,.075)); link(lathe([(.108,-.06),(.108,.015),(.095,.030),(.004,.034)],steel,48),'s',None,(x,y,.05))
    for k in range(3): q=a+k*2*math.pi/3; box(x+.030*math.cos(q),y+.030*math.sin(q),.084,.064,.020,.012,glyph,0,(0,0,q))      # no tool on this planet fits
def signs(r,n,z):                # their writing, all the way round
    rnd=random.Random(51)
    for i in range(n):
        a=2*math.pi*i/n; e=bpy.data.objects.new('g',None); C.sc.collection.objects.link(e); e.location=(r*math.cos(a),r*math.sin(a),z); e.rotation_euler=(0,0,a-math.pi/2); k=rnd.randrange(7); u=.030
        def bar(x,y,w,h,rot=0): box(x*u,y*u,0,w*u,h*u,.004,glyph,0,(0,0,rot),par=e)
        def o_(x,y,q): link(lathe([(q*u*.62,-.001),(q*u*.62,.002),(q*u,.002),(q*u,-.001)],glyph,20),'o',None,(x*u,y*u,0),par=e)
        def dot(x,y): link(lathe([(.34*u,-.001),(.34*u,.002)],glyph,12),'d',None,(x*u,y*u,0),par=e)
        if k==0: o_(0,0,1.0); bar(0,-1.4,.32,1.0)
        elif k==1: bar(-.6,0,.32,2.6); bar(.3,.9,1.5,.32); dot(.6,-.6)
        elif k==2: bar(0,0,.32,2.6,.5); bar(0,0,.32,2.6,-.5)
        elif k==3: o_(0,.7,.62); o_(0,-.7,.62)
        elif k==4: bar(0,-1.1,1.9,.32); bar(-.45,.3,.32,2.2,-.42); bar(.45,.3,.32,2.2,.42)
        elif k==5: dot(0,1.0); dot(0,0); dot(0,-1.0); bar(.8,0,.32,2.4)
        else: bar(0,1.0,1.8,.32); bar(0,0,.32,2.4); dot(-.75,-.9); dot(.75,-.9)
SW=math.radians(135)
def panel(pro):
    ks=knobs(pro); win=2.80; col=3.56; hy=3.30
    slab(cutrect(-7.6,-4.2,7.6,4.2,.02),[],-.60,-.42,dark,.01)
    holes=[circ(x,y,ring(r)+.075) for x,y,r in ks]+[circ(0,0,col-.02,220)]; q=6.55
    bt=[caps(3.20,hy,2.96,.40),caps(q-1.375,hy,.74,.40),circ(q-.625,hy,.185,64),circ(q-.145,hy,.185,64)]
    slab(cutrect(-7.33,-3.93,7.33,3.93,.16,tr=.42,bl=.42),holes+bt,-.30,.05,plate,.028)
    slab(cutrect(-7.47,-4.07,7.47,4.07,.14,tr=.40,bl=.40),[cutrect(-7.27,-3.87,7.27,3.87,.13,tr=.39,bl=.39)],-.35,.13,frame,.045)
    for x,y,w,h in ((3.20,hy,2.96,.40),(q-1.375,hy,.74,.40),(q-.625,hy,.37,.37),(q-.145,hy,.37,.37)): slab(caps(x,y,w+.045,h+.045,24),[caps(x,y,w-.035,h-.035,24)],-.10,.068,edge,.012); slab(caps(x,y,w,h,24),[],-.16,-.045,pane,.01)
    # the seam under the name, up to the collar
    for s in(-1,1): xa,xb=s*7.24,s*math.sqrt((col+.05)**2-2.88**2); box((xa+xb)/2,2.88,.050,abs(xa-xb),.022,.012,glyph,0); box((xa+xb)/2,2.866,.0505,abs(xa-xb),.007,.006,edge,0)
    for i,(x,y) in enumerate(((-6.98,3.56),(6.98,3.32),(-6.98,-3.32),(6.98,-3.58))): screw(x,y,.4+i*1.1)
    # the name; its O is a crop circle of light
    size=.545; x=-6.575; name='KORNKREIS'; base=hy-.185
    for i,ch in enumerate(name):
        if i==1:
            r=.178; cx=x+r+.035; link(lathe([(r+.040,-.02),(r+.040,.03),(r+.022,.045),(r+.010,.02)],edge,64),'n',None,(cx,hy,.05)); bpy.ops.mesh.primitive_torus_add(major_radius=r-.018,minor_radius=.024,major_segments=96,minor_segments=16,location=(cx,hy,.085)); bpy.context.object.data.materials.append(neon); [setattr(p,'use_smooth',True) for p in bpy.context.object.data.polygons]
            link(lathe([(r-.055,-.02),(r-.055,.04),(r-.068,.052),(.004,.052)],track,48),'n',None,(cx,hy,.02)); link(lathe([(.034,.0),(.034,.03),(.004,.04)],neon,24),'n',None,(cx,hy,.066)); x+=2*r+.155; continue
        o=text(ch,x,hy,.080,size,'ChakraPetch-Bold',rim2,ext=.028,bev=.009); bb=[v for v in o.bound_box]; y0=min(v[1] for v in bb); y1=max(v[1] for v in bb); o.location.y=hy-(y0+y1)/2; x+=o.dimensions.x+.080
    text('GRANULAR CLOUD',x+.20,hy-.165,.0545,.235,'ChakraPetch-SemiBold',ink,sp=1.06,ext=.0015)
    # the wells: a turned dish, the guides in a dark groove
    for x,y,r in ks:
        r0,r1=r*1.27,ring(r); link(lathe([(r1+.080,-.12),(r1+.080,.050),(r1+.068,.064),(r1+.048,.064),(r1+.036,.040),(r1+.030,-.055)],edge,160),'w',None,(x,y,0)); link(lathe([(r1+.034,-.055),(r1+.012,-.058),(r0-.016,-.058),(r0-.024,-.018),(r*1.10,-.020),(r*1.06,-.045),(.004,-.050)],None,160,ms=[track,well]) if False else lathe([(r1+.034,-.058),(r0-.016,-.058),(r0-.030,-.022),(r*1.04,-.024),(.004,-.030)],well,160),'w',None,(x,y,0))
        for i in range(25): seg(x,y,-SW+2*SW*i/24,r0+.006,r1-.006,2*SW*(r0+r1)*.5/25*.66,-.030,guide)
    # the collar: the ship's own shape
    link(lathe([(col,-.30),(col,.040),(col-.020,.066),(col-.055,.078),(3.40,.150),(3.352,.158),(3.340,.140),(3.336,.075)],collar,280),'c',None)
    link(lathe([(3.340,.076),(3.100,.076)],track,280),'c',None)
    link(lathe([(3.104,.075),(3.100,.170),(3.088,.186),(3.030,.200),(2.945,.206),(2.930,.200)],collar,280),'c',None)
    link(lathe([(2.934,.10),(2.930,.215),(2.915,.232),(2.880,.232),(2.862,.215),(2.835,.060),(2.79,-.05)],rim,280),'c',None)
    signs(3.022,84,.2035)
    link(lathe([(2.84,-.06)]+[(2.84*math.cos(t),-.06+.34*math.sin(t)) for t in np.linspace(.0,1.5,40)]+[(.004,.28)],pane,200),'pane',None)
    for i in range(28):
        t=2*math.pi*i/28; p=(3.22*math.cos(t),3.22*math.sin(t),.070); link(lathe([(.112,.0),(.112,.030),(.102,.042),(.088,.042),(.084,.02)],rim,40),'r',None,p); link(lathe([(.083*math.cos(a),.018+.072*math.sin(a)) for a in np.linspace(0,1.52,14)],bulb,36),'b',None,p)
    slab([(6.55-1.62-.09,-3.45-.15),(6.55+.09,-3.45-.15),(6.55+.09,-3.45+.15),(6.55-1.62-.09,-3.45+.15)],[],.0,.054,dark,.004) if False else None
rim2=mat('rim2',(.66,.70,.70),.30,1,rvar=0)
def knob(R=.74):
    """a turned disc with a fine grip, a dished black cap, one line of light"""
    e=bpy.data.objects.new('k',None); C.sc.collection.objects.link(e); grip=mat('grip',(.20,.22,.225),.30,1,.05,60,rvar=.05); capm=turned('capm',(.052,.058,.060),.27,.80,60); lineM=mat('line',(.75,1,.62),.3,rvar=0,emit=(.55,1,.36),es=1.6)
    fl=lambda t,h:(.016*(.5+.5*math.cos(2*math.pi*t*72)) if .10<h<.40 else 0)
    link(lathe([(R*1.0,.0),(R*1.0,.05),(R*.985,.07),(R*.965,.075)],edge,160),'k',None,par=e)
    link(lathe([(R*.955,.05),(R*.965,.12),(R*.965,.36),(R*.95,.405),(R*.92,.425)],grip,576,flute=fl),'k',None,par=e)
    link(lathe([(R*.925,.40),(R*.905,.440),(R*.880,.452),(R*.850,.446),(R*.835,.425)],edge,200),'k',None,par=e)
    link(lathe([(R*.840,.40),(R*.825,.418),(R*.55,.392),(R*.25,.380),(.004,.378)],capm,200),'k',None,par=e)
    box(0,R*.560,.4085,.060,R*.44,.030,glyph,.010,(math.radians(5),0,0),par=e); box(0,R*.560,.418,.036,R*.40,.022,lineM,.008,(math.radians(5),0,0),par=e); return e
def lights():
    # metal is what it mirrors: a dark barn at night, a tall cold light on the left, a lantern low on the right (painted, soft)
    world((.030,.040,.045),.20)
    w,h=750,410; yy,xx=np.mgrid[0:h,0:w].astype(float); im=np.zeros((h,w,3))+np.array((.0045,.0056,.0060))
    def soft(cx,cy,rx,ry,rot,c,k,p=2):
        u=((xx-cx)*math.cos(rot)+(yy-cy)*math.sin(rot))/rx; v=(-(xx-cx)*math.sin(rot)+(yy-cy)*math.cos(rot))/ry; im[:]+=np.exp(-(np.abs(u)**p+np.abs(v)**p))[...,None]*np.array(c)*k
    soft(150,60,330,150,-.35,(.80,.95,1),.072); soft(500,120,330,40,-.42,(.78,.94,1),.026); soft(665,365,170,90,.3,(1,.66,.36),.034); soft(330,390,420,50,0,(.62,1,.74),.010); soft(20,300,60,200,0,(.8,.95,1),.036)
    bi=bpy.data.images.new('sky',w,h,float_buffer=True,alpha=False); px=np.ones((h,w,4),np.float32); px[...,:3]=im[::-1]; bi.pixels.foreach_set(px.ravel()); bi.pack()
    m=bpy.data.materials.new('sky'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); ti=nt.nodes.new('ShaderNodeTexImage'); ti.image=bi; ti.extension='EXTEND'; e=nt.nodes.new('ShaderNodeEmission'); e.inputs[1].default_value=15; o_=nt.nodes.new('ShaderNodeOutputMaterial'); tc=nt.nodes.new('ShaderNodeTexCoord'); nt.links.new(tc.outputs['UV'],ti.inputs[0]); nt.links.new(ti.outputs[0],e.inputs[0]); nt.links.new(e.outputs[0],o_.inputs[0])
    X,Y=W*.95,H*1.0; me=bpy.data.meshes.new('sky'); me.from_pydata([(-X,-Y,0),(X,-Y,0),(X,Y,0),(-X,Y,0)],[],[(0,1,2,3)]); uv=me.uv_layers.new(); [setattr(uv.data[i],'uv',c) for i,c in enumerate(((0,0),(1,0),(1,1),(0,1)))]; sk=link(me,'sky',m,(0,0,22)); sk.visible_diffuse=False; sk.visible_shadow=False; sk.visible_camera=False
    area((-7,8,8),(-2,0,0),4,2.2,430,(.86,.96,1)); area((-13,1,4.5),(-3,0,0),2,7,260,(.80,.95,1)); area((9,-6,5),(3,-1,0),2.5,3,130,(1,.74,.46)); area((0,12,6),(0,0,0),13,1.3,260,(.84,.96,1)); area((0,-12,5),(0,0,0),12,1,80,(.9,1,.92)); area((12,5,4),(3,0,0),1.2,6,200,(.7,.9,1))
def camera(x,y,w,h,ppu):
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=max(w,h); o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=(x,y,20); r=C.sc.render; r.resolution_x=round(w*ppu); r.resolution_y=round(h*ppu); r.resolution_percentage=pct
C.sc.view_settings.exposure=.35
if what in('easy','pro'):
    panel(what=='pro'); camera(0,0,W,H,160)
    if 'look' in sys.argv:
        for i,(x,y,r) in enumerate(knobs(what=='pro')): e=knob(r); e.location=(x,y,-.02); e.rotation_euler[2]=math.radians(135-270*(.2+.09*i))
    if glow: world((0,0,0),0); C.sc.view_settings.look='None'; C.sc.view_settings.view_transform='Standard'; C.sc.view_settings.exposure=0; C.sc.render.image_settings.file_format='OPEN_EXR'; C.sc.render.image_settings.color_depth='16'
    else: lights()
    if 'name' in sys.argv:       # the lettering alone, finer: four times the pixels, laid over the picture by assets.py
        r=C.sc.render; r.resolution_percentage=200; r.use_border=r.use_crop_to_border=True; r.border_min_x=.045; r.border_max_x=.355; r.border_min_y=.865; r.border_max_y=.955; go(f'{out}/{what}_name.png',spp); sys.exit()
    go(f"{out}/{what}{'_glow.exr' if glow else '.png'}",spp)
elif what=='knob':
    o=box(0,0,-.05,30,30,.1,mat('floor',(.02,.02,.02),.5,rvar=0),0); o.is_shadow_catcher=True; C.sc.render.film_transparent=True; C.sc.render.image_settings.color_mode='RGBA'
    e=knob(); lights(); camera(.0,.0,2.2,2.2,146); n=96
    for k in (range(n) if len(sys.argv)<6 else map(int,sys.argv[5:])): e.rotation_euler[2]=math.radians(135-270*k/(n-1)); go(f'{out}/knob{k:02d}.png',spp)
