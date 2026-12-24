"""What one sees through the porthole: a corn field at night with a crop circle, a farm, the visitors, a cow. Everything a
real model; every light its own picture, so the plugin can mix them (tools/design/assets.py).
   python3 scene.py OUTDIR PERCENT SAMPLES night|beam|glow|farm|ship|shipglow|cow [n ...]"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
import numpy as np
from mathutils import Matrix, noise
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; C.reset(21); GREEN=(.235,1.0,.085)
R=5.6; CY=13.2; CAM=(0,-1.8,5.2); LAMPS=14; SHIP=(0,CY,9.5)
# the pattern (the same numbers as in plugin/Display.cpp: node 0 the middle, then 6 arms of 4 circles)
NODES=[(0,0,.17)]+[(q*math.cos(t),q*math.sin(t),r) for a in range(6) for s,(q,r) in enumerate(zip((.47,.69,.86,.985),(.125,.088,.060,.038))) for t in (2*math.pi*a/6+.27*s,)]
def pressed(x,y):
    """how flat the corn lies here: 0 stands, 1 flat; and which way"""
    u,v=x/R,(y-CY)/R; q=math.hypot(u,v)
    if q>1.2: return 0,0
    for nx,ny,r in NODES:
        d=math.hypot(u-nx,v-ny)
        if d<r: return 1,math.atan2(v-ny,u-nx)+1.35
    if abs(q-.29)<.032 or abs(q-1.10)<.042: return 1,math.atan2(v,u)+math.pi/2
    if .30<q<1.09:
        t=math.atan2(v,u)
        for a in range(6):
            w=2*math.pi*a/6+.27*max(0,(q-.47)*5.2); d=(t-w+math.pi)%(2*math.pi)-math.pi
            if abs(d*q)<.027: return 1,t
    return 0,0
def field():
    straw=mat('straw',(.42,.30,.115),.62,0,rvar=.05); ear=mat('ear',(.56,.40,.15),.6,0,.4,120,rvar=.05,cvar=.18); leaf=mat('leaf',(.20,.22,.07),.6,0,rvar=.05,cvar=.2); lying=mat('lying',(.50,.38,.16),.55,0,rvar=.05,cvar=.22); soil=mat('soil',(.050,.036,.020),.95,0,.8,6)
    def tuft(seed,flat):
        rnd=random.Random(seed); bm=bmesh.new(); mi=[]
        def tube(ps,rs,n,m):
            rings=[]
            for k,(p,r) in enumerate(zip(ps,rs)):
                d=(ps[min(k+1,len(ps)-1)]-ps[max(k-1,0)]).normalized(); a=d.orthogonal().normalized(); b=d.cross(a); rings.append([bm.verts.new(p+(a*math.cos(2*math.pi*i/n)+b*math.sin(2*math.pi*i/n))*r) for i in range(n)])
            for p,q in zip(rings,rings[1:]):
                for i in range(n): bm.faces.new((p[i],p[(i+1)%n],q[(i+1)%n],q[i])); mi.append(m)
        for _ in range(16 if not flat else 22):
            x,y=rnd.uniform(-.16,.16),rnd.uniform(-.16,.16); h=rnd.uniform(.42,.60); a=rnd.uniform(0,6.28); l=rnd.uniform(.02,.12)
            if flat:
                dz=rnd.uniform(.012,.075); a=rnd.gauss(0,.13); top=Vector((x+h*math.cos(a),y+h*math.sin(a),dz)); ps=[Vector((x,y,0)),Vector((x+.05*math.cos(a),y+.05*math.sin(a),dz*1.2)),(Vector((x,y,dz))+top)/2,top]; tube(ps,(.0062,)*4,3,0); d=Vector((math.cos(a),math.sin(a),-.05)); tube([top+d*q for q in(0,.02,.06,.10,.12)],(.004,.014,.016,.011,.002),4,1); continue
            top=Vector((x+l*math.cos(a),y+l*math.sin(a),h)); tube([Vector((x,y,0)),Vector((x+.25*l*math.cos(a),y+.25*l*math.sin(a),h*.5)),top],(.0058,.0052,.0042),3,0)
            d=(Vector((math.cos(a)*(.4+3*l),math.sin(a)*(.4+3*l),.9))).normalized(); e=[top+d*q-Vector((0,0,2.2*q*q*l*4)) for q in(0,.02,.05,.09,.125,.14)]; tube(e,(.004,.013,.0165,.0150,.010,.002),5,1)
            for k in range(4): b=d+Vector((rnd.gauss(0,.22),rnd.gauss(0,.22),0)); tube([e[2+k%3],e[2+k%3]+b*.09],(.0013,.0004),3,1)
            if rnd.random()<.5: z=h*rnd.uniform(.25,.6); b=rnd.uniform(0,6.28); p=Vector((x,y,z)); tube([p,p+Vector((.07*math.cos(b),.07*math.sin(b),.05)),p+Vector((.15*math.cos(b),.15*math.sin(b),-.01))],(.004,.007,.001),3,2)
        me=bpy.data.meshes.new('tuft'); bm.to_mesh(me); bm.free()
        for m in ((lying,lying,leaf) if flat else (straw,ear,leaf)): me.materials.append(m)
        for p,k in zip(me.polygons,mi): p.material_index=k; p.use_smooth=True
        return me
    rnd=random.Random(3); sets={}
    def put(x,y,flat,a,k):       # one small triangle per tuft: its place, turn and size
        key=(flat,rnd.randrange(5)); sets.setdefault(key,[]).append((x,y,a,k))
    y=1.6
    while y<75:
        d=y-CAM[1]; st=.098 if d<22 else .098*(d/22)**1.25; half=min(40,d*.54+.6); x=-half
        while x<half:
            px,py=x+rnd.uniform(-.5,.5)*st,y+rnd.uniform(-.5,.5)*st; fl,a=pressed(px,py); k=.44*max(1,st/.098)**.62
            if fl: put(px,py,1,a+rnd.gauss(0,.10),.62)
            else: put(px,py,0,rnd.uniform(0,6.28),k*rnd.uniform(.85,1.12)*(1+.10*noise.noise((px*.35,py*.35,0))))
            x+=st
        y+=st*.92
    n=0
    for (flat,v),ps in sets.items():
        vs=[]; fs=[]
        for x,y,a,k in ps:
            q=len(vs); c,s_=math.cos(a),math.sin(a); L=k*1.5196714   # (an equilateral face of area k^2 gives scale k)
            for u,w in ((L/math.sqrt(3),0),(-L/math.sqrt(3)/2,L/2),(-L/math.sqrt(3)/2,-L/2)): vs.append((x+u*c-w*s_,y+u*s_+w*c,0))
            fs.append((q,q+1,q+2))
        me=bpy.data.meshes.new('seed'); me.from_pydata(vs,[],fs); par=link(me,'seed',soil); par.instance_type='FACES'; par.use_instance_faces_scale=True; par.show_instancer_for_render=False; ch=link(tuft(100*flat+v,flat),'t',None); ch.parent=par; n+=len(ps)
    print('tufts',n); box(0,35,-.05,200,90,.1,soil,0)
def farm(lit):
    w=wood('w',(.045,.026,.018),(.085,.045,.030),.75,0,2,.5); roof=mat('roof',(.050,.055,.060),.45,.6,.2,8); white=mat('white',(.30,.30,.28),.7); tin=mat('tin',(.20,.22,.23),.35,.9,.1,12)
    bx,by=-13.0,38; W_,D_,Hh=6.4,8,3.3; box(bx,by,Hh/2,W_,D_,Hh,w,0)
    pr=[(-W_/2-.25,Hh-.1),(-W_/2+1.0,Hh+1.7),(0,Hh+2.75),(W_/2-1.0,Hh+1.7),(W_/2+.25,Hh-.1)]; me=bpy.data.meshes.new('g'); me.from_pydata([(bx+x,by-D_/2+.02,z) for x,z in pr],[],[(0,1,2,3,4)]); link(me,'g',w)
    for (x0,z0),(x1,z1) in zip(pr,pr[1:]): L=math.hypot(x1-x0,z1-z0); box(bx+(x0+x1)/2,by,(z0+z1)/2+.05,L+.12,D_+.7,.10,roof,0,(0,-math.atan2(z1-z0,x1-x0),0))
    for k in range(17): box(bx-W_/2+.2+k*.375,by-D_/2-.02,Hh/2,.035,.03,Hh,white if False else roof,0)
    box(bx,by-D_/2-.05,1.15,2.3,.08,2.3,w,0); [box(bx,by-D_/2-.10,1.15,2.95,.05,.13,white,0,(0,q,0)) for q in(.78,-.78)]; [box(bx+q,by-D_/2-.10,1.15,.14,.05,2.4,white,0) for q in(-1.15,1.15)]
    win=mat('win',(.01,.01,.01),.2,0,rvar=0,emit=(1,.50,.16) if lit else None,es=26); box(bx,by-D_/2-.06,4.05,.85,.06,.85,win,0); [box(bx,by-D_/2-.11,4.05,a,.04,b,white,0) for a,b in((.95,.07),(.07,.95))]
    link(lathe([(1.25,0),(1.25,7.2),(1.22,7.25)]+[(1.25*math.cos(a),7.25+1.0*math.sin(a)) for a in np.linspace(.05,1.55,10)],tin,48),'silo',None,(bx+5.4,by+1,0))
    for k in range(9): link(lathe([(1.27,0),(1.27,.06)],roof,48),'hoop',None,(bx+5.4,by+1,.7+.75*k))
    # an old oak on the right, a fence, telegraph poles
    bark=mat('bark',(.020,.016,.012),.9); fol=mat('fol',(.020,.030,.012),.9); rnd=random.Random(9); tx,ty=16.5,42
    link(lathe([(.42,0),(.30,1.2),(.24,3.2)],bark,10),'tr',None,(tx,ty,0))
    for k in range(420): a=rnd.uniform(0,6.28); q=rnd.random()**.5; z=rnd.uniform(-1,1); r_=math.sqrt(max(0,1-z*z)); box(tx+3.3*q*r_*math.cos(a),ty+3.0*q*r_*math.sin(a),4.7+2.3*z*q**.3,.62,.62,.16,fol,0,(rnd.uniform(0,3),rnd.uniform(0,3),rnd.uniform(0,3)))
    for k in range(8): px=6+k*7.5; py=52+k*1.2; box(px,py,3.0,.13,.13,6.0,bark,0); box(px,py,5.5,1.5,.10,.10,bark,0)
    # hills
    hm=mat('hill',(.018,.030,.022),.95)
    for y,h,sd in ((95,8.0,1),(130,15,2)):
        vs=[];n=80
        for i in range(n+1): x=-130+260*i/n; z=h*(.52+.55*noise.noise((x*.018,sd*7.1,0))+.10*noise.noise((x*.11,sd*3.3,0))); vs+=[(x,y,-1),(x,y+18,max(.4,z))]
        me=bpy.data.meshes.new('h'); me.from_pydata(vs,[],[(2*i,2*i+2,2*i+3,2*i+1) for i in range(n)]); link(me,'hill',hm,smooth=True)
def ship(on):
    hull=turned('hull',(.62,.68,.67),.24,.7,46); hull2=turned('hull2',(.46,.52,.51),.27,.7,60); dk=mat('dk',(.010,.013,.012),.4,.6); trim=mat('trim',(.62,.68,.67),.14,1,.02,40,rvar=.04); skin=mat('skin',(.33,.42,.33),.42,0,.10,14,rvar=.06,coat=.35); skin.node_tree.nodes['Principled BSDF'].inputs['Subsurface Weight'].default_value=.25; eye=mat('eye',(.002,.002,.003),.04,0,rvar=0,coat=1)
    engine=mat('engine',(.03,.08,.02),.2,0,rvar=0,emit=GREEN if on else None,es=16); seat=mat('seat',(.03,.035,.04),.5); inner=mat('inner',(.02,.03,.02),.5,0,rvar=0,emit=GREEN,es=.35)
    link(lathe([(1.10,-.62),(1.20,-.64),(1.45,-.58),(2.35,-.34),(3.05,-.10),(3.28,.0),(3.30,.035)],hull2,200),'s',None); link(lathe([(3.30,.035),(3.27,.075),(3.02,.125)],trim,200),'s',None); link(lathe([(3.02,.125),(2.96,.10),(2.90,.10),(2.84,.145)],dk,200),'s',None)
    link(lathe([(2.84,.145),(2.30,.27),(1.75,.42),(1.42,.545),(1.36,.60)],hull,200),'s',None); link(lathe([(1.36,.60),(1.33,.66),(1.26,.67),(1.22,.62),(1.20,.50),(.02,.48)],trim,160),'s',None); link(lathe([(1.10,-.62),(1.02,-.56),(.95,-.60)],trim,120),'s',None); link(lathe([(.97,-.585),(.004,-.62)],engine,100),'s',None)
    for k in range(24):         # plates, their seams and rivets
        a=2*math.pi*(k+.5)/24; e=bpy.data.objects.new('e',None); C.sc.collection.objects.link(e); e.rotation_euler=(0,0,a)
        for (r0,z0),(r1,z1) in (((2.84,.145),(2.30,.27)),((2.30,.27),(1.75,.42)),((1.75,.42),(1.42,.545))): box((r0+r1)/2,0,(z0+z1)/2+.003,math.hypot(r1-r0,z1-z0),.016,.010,dk,0,(0,math.atan2(z1-z0,r0-r1),0),par=e)
        if k%2: box(2.02,.0,.352,.26,.10,.02,dk,.01,(0,.265,0),par=e)
    for k in range(LAMPS):      # the lamps under its edge (their light: the plugin)
        a=2*math.pi*(k+.5)/LAMPS; p=(2.66*math.cos(a),2.66*math.sin(a),-.235); q=(0,math.pi-.33,a); link(lathe([(.155,-.03),(.155,.02),(.125,.035)],trim,32),'l',None,p,q); link(lathe([(.125*math.cos(q_),.085*math.sin(q_)) for q_ in np.linspace(0,1.5,8)],mat('lb',(.05,.12,.04),.12,0,rvar=0,coat=1,emit=GREEN,es=.35),28),'l',None,p,q)
    # the pilot
    def ell(x,y,z,a,b,c,m,rot=(0,0,0)): bpy.ops.mesh.primitive_uv_sphere_add(segments=48,ring_count=32,location=(x,y,z),rotation=rot); o=bpy.context.object; o.scale=(a,b,c); o.data.materials.append(m); [setattr(p,'use_smooth',True) for p in o.data.polygons]; return o
    bpy.ops.mesh.primitive_uv_sphere_add(segments=64,ring_count=48,location=(0,-.05,1.18)); h=bpy.context.object; h.data.materials.append(skin)
    for v in h.data.vertices:
        z=v.co.z; w=.43*(1.0+.16*z) if z>0 else .43*(1-.62*(-z)**1.55); v.co.x*=w; v.co.y*=w*1.02; v.co.z=z*(.43 if z>0 else .46)
    for p in h.data.polygons: p.use_smooth=True
    for q in(-1,1): ell(q*.190,-.370,1.13,.172,.060,.104,eye,(0,q*.55,q*.42)); ell(q*.030,-.405,.945,.010,.008,.014,eye)
    ell(0,-.375,.845,.050,.010,.007,eye); link(lathe([(.075,0),(.065,.10),(.075,.22)],skin,24),'neck',None,(0,0,.62)); ell(0,.02,.56,.33,.20,.18,skin); [ell(q*.40,-.30,.62,.045,.20,.045,skin,(.35,0,q*.35)) for q in(-1,1)]
    g=bpy.data.materials.new('dome'); g.use_nodes=True; nt=g.node_tree; nt.nodes.clear(); tr=nt.nodes.new('ShaderNodeBsdfTransparent'); tr.inputs[0].default_value=(.80,.95,.84,1); gl=nt.nodes.new('ShaderNodeBsdfGlossy'); gl.inputs['Roughness'].default_value=.20; fr=nt.nodes.new('ShaderNodeFresnel'); fr.inputs[0].default_value=1.42; mx=nt.nodes.new('ShaderNodeMixShader'); o_=nt.nodes.new('ShaderNodeOutputMaterial'); L=nt.links.new; L(fr.outputs[0],mx.inputs[0]); L(tr.outputs[0],mx.inputs[1]); L(gl.outputs[0],mx.inputs[2]); L(mx.outputs[0],o_.inputs[0])
    link(lathe([(1.25*math.cos(a)**.92,.60+1.22*math.sin(a)) for a in np.linspace(0,1.53,40)],g,96),'dome',None)
    for a in(.0,): pass
def cow(stage,yaw,roll):
    """one cow from soft volumes, melted together; stage 0 stands, 1 floats"""
    hide=mat('hide',(.78,.76,.70),.72,0,.35,60,sheen=.5); nt=hide.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; tc=nt.nodes.new('ShaderNodeTexCoord'); n=nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=1.55; n.inputs['Detail'].default_value=2; n.inputs['Distortion'].default_value=.6; mp=nt.nodes.new('ShaderNodeMapping'); mp.inputs['Location'].default_value=(3.7,1.2,.4); L(tc.outputs['Object'],mp.inputs[0]); L(mp.outputs[0],n.inputs['Vector']); c=nt.nodes.new('ShaderNodeValToRGB'); c.color_ramp.elements[0].position=.505; c.color_ramp.elements[0].color=(.78,.76,.70,1); c.color_ramp.elements[1].position=.525; c.color_ramp.elements[1].color=(.012,.010,.010,1); L(n.outputs['Fac'],c.inputs[0]); L(c.outputs[0],b.inputs['Base Color'])
    pink=mat('pink',(.36,.19,.165),.55,0,.1,30,coat=.2); blk=mat('blk',(.010,.009,.009),.35,coat=.3); horn=mat('horn',(.45,.40,.28),.4); eye=mat('eye',(.004,.003,.003),.06,coat=1)
    root=bpy.data.objects.new('cow',None); C.sc.collection.objects.link(root); parts=[]
    def ell(p,s,rot=(0,0,0),m=None):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=28,ring_count=18,location=p,rotation=rot); o=bpy.context.object; o.scale=s
        if m: o.data.materials.append(m); [setattr(q,'use_smooth',True) for q in o.data.polygons]; o.parent=root
        else: parts.append(o)
        return o
    def limb(ps,rs,m=None):
        for (p,r),(q,t) in zip(zip(ps,rs),zip(ps[1:],rs[1:])):
            p,q=Vector(p),Vector(q); n_=max(2,int((q-p).length/.055))
            for k in range(n_+1): f=k/n_; e=r+(t-r)*f; ell(p+(q-p)*f,(e,e,e),(0,0,0),m)
    # looks to -x; shoulders at x -.7, hips at .8, back at z 1.42
    ell((.05,0,1.05),(1.02,.42,.42)); ell((-.62,0,1.10),(.46,.36,.44)); ell((.72,0,1.12),(.46,.39,.41)); ell((.12,0,.88),(.72,.40,.34)); ell((.98,.0,1.30),(.20,.22,.15)); ell((-.45,0,1.42),(.34,.13,.12))
    s=stage; nod=.10*s
    limb([(-.88,0,1.24),(-1.18,0,1.42+nod)],[.30,.235]); hx,hz=-1.36,1.50+nod; ell((hx,0,hz),(.25,.195,.21),(0,-.6,0)); limb([(hx-.05,0,hz-.04),(hx-.33,0,hz-.32)],[.172,.138])
    for q in(-1,1):
        f=[(-.70,.20*q,.86),(-.70-.10*s+.10*q*s,.21*q,.48+.10*s),(-.70+.16*s+.10*q*s,.21*q,.10+.13*s)]; limb(f,[.165,.088,.062]); h=[(.84,.23*q,.92),(.94+.10*s-.12*q*s,.24*q,.52+.08*s),(.88+.34*s-.12*q*s,.24*q,.10+.15*s)]; limb(h,[.215,.090,.066])
        for e in(f[2],h[2]): ell((e[0]-.02,e[1],e[2]-.05),(.088,.072,.055),m=blk)
        ell((hx+.08,.275*q,hz+.040),(.060,.150,.075),(.2*q,-.4,.25*q)); ell((hx-.105,.158*q,hz+.045),(.042,.032,.042),m=eye)
        for k in range(7): a=k/6; ell((hx+.03-.05*a,q*(.10+.10*math.sin(a*1.5)),hz+.18+.15*a),(.026*(1-.75*a),)*3,m=horn)
    limb([(1.12,0,1.32),(1.26,0,1.05+.12*s),(1.24+.22*s,.04,.62+.30*s)],[.045,.030,.022])
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active=parts[0]; bpy.ops.object.join(); o=bpy.context.object; bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    rm=o.modifiers.new('r','REMESH'); rm.mode='VOXEL'; rm.voxel_size=.024; sm=o.modifiers.new('s','SMOOTH'); sm.factor=.6; sm.iterations=7; bpy.ops.object.modifier_apply(modifier='r'); bpy.ops.object.modifier_apply(modifier='s'); o.data.materials.clear(); o.data.materials.append(hide); [setattr(p,'use_smooth',True) for p in o.data.polygons]; o.parent=root
    ell((hx-.375,0,hz-.365),(.112,.138,.100),(0,-.7,0),pink); [ell((hx-.468,.060*q,hz-.345),(.020,.022,.026),m=blk) for q in(-1,1)]; ell((.52,0,.68),(.24,.20,.13),m=pink); [ell((.52+.09*a,.09*q,.55),(.026,.026,.055),m=pink) for q in(-1,1) for a in(-1,1)]
    ell((1.24+.24*s,.04,.56+.30*s),(.060,.055,.12),m=blk); bell=mat('bell',(.80,.52,.16),.25,1); ell((-1.10,0,1.10+nod),(.075,.075,.085),m=bell)
    root.matrix_world=Matrix.Rotation(roll,4,'Y')@Matrix.Rotation(yaw,4,'Z')@Matrix.Translation((0,0,-1.02)); return root
def camera(res):
    c=bpy.data.cameras.new('c'); c.sensor_width=36; c.angle=2*math.atan(.5); c.clip_end=500; o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=CAM; o.rotation_euler=(math.radians(90),0,0); c.shift_y=-.10; r=C.sc.render; r.resolution_x=r.resolution_y=res; r.resolution_percentage=pct
def ortho(x,z,w,h,ppu,el=0):
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=max(w,h); o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=Vector((x,0,z))+Vector((0,-math.cos(el),-math.sin(el)))*20; o.rotation_euler=(math.radians(90)+el,0,0); r=C.sc.render; r.resolution_x=round(w*ppu); r.resolution_y=round(h*ppu); r.resolution_percentage=pct
def exr(): C.sc.render.image_settings.file_format='OPEN_EXR'; C.sc.render.image_settings.color_depth='16'
def clear(): C.sc.render.film_transparent=True; C.sc.render.image_settings.color_mode='RGBA'
if what in('night','beam','glow','farm'):
    field(); farm(what=='farm'); camera(960)
    if what=='night':
        world((.018,.046,.056),.9); clear(); l=bpy.data.lights.new('moon','SUN'); l.energy=1.15; l.color=(.50,.82,1); l.angle=.03; o=bpy.data.objects.new('moon',l); C.sc.collection.objects.link(o); o.rotation_euler=(math.radians(-58),math.radians(-32),0); C.sc.view_settings.exposure=.9
    else:
        world((0,0,0),0); exr()
        if what=='beam':
            l=bpy.data.lights.new('b','SPOT'); l.energy=11000; l.color=(.16,1,.20); l.spot_size=2*math.atan(1.42*R/SHIP[2]); l.spot_blend=.95; l.shadow_soft_size=.5; o=bpy.data.objects.new('b',l); C.sc.collection.objects.link(o); o.location=SHIP
        if what=='glow':
            g=mat('g',(0,0,0),1,rvar=0,emit=GREEN,es=6)
            g2=mat('g2',(0,0,0),1,rvar=0,emit=GREEN,es=2.2)
            for x,y,r in NODES: link(lathe([(r*R*.93,.0),(.004,.004)],g,48),'g',None,(x*R,CY+y*R,.050))
            for a in range(6):
                for k in range(40): q=.32+.76*k/39; w=2*math.pi*a/6+.27*max(0,(q-.47)*5.2); box(q*R*math.cos(w),CY+q*R*math.sin(w),.048,.115,.115,.004,g2,0)
            for r in(.29,1.10): link(lathe([((r+.022)*R,.0),((r-.022)*R,.002)],g,160),'g',None,(0,CY,.048))
    go(f"{out}/{what}{'.png' if what=='night' else '.exr'}",spp)
elif what in('ship','shipglow'):
    ship(what=='shipglow'); ortho(0,.50,7.2,3.0,76,math.radians(7)); clear(); C.sc.view_settings.exposure=.3
    if what=='ship': world((.06,.11,.12),.8); area((-6,-5,7),(0,0,0),5,3,900,(.80,.95,1)); area((7,4,5),(0,0,0),3,2,300,(.55,.85,1)); area((0,-9,3),(0,0,0),9,.8,150,(.80,1,.92)); area((0,0,-6),(0,0,0),6,6,190,(.35,1,.18)); area((-1.6,-4.5,2.6),(0,0,1.1),.8,.8,80,(.85,1,.90),False); area((0,-10,-1.5),(0,0,0),10,2.5,260,(.75,.95,.95))
    else: world((0,0,0),0); exr(); C.sc.render.film_transparent=False; box(0,0,-3.5,14,14,.05,mat('bounce',(.4,.4,.3),.9),0).visible_camera=False
    go(f"{out}/{what}{'.png' if what=='ship' else '.exr'}",spp)
elif what=='cow':
    ids=[int(a) for a in sys.argv[5:]] or list(range(56))
    for i in ids:
        C.reset(21); C._mesh.clear(); st=min(1,i/7); yaw=.38+(2*math.pi*(i-7)/49 if i>7 else 0); cow(st,yaw,.20*st*math.cos((i-7)/49*2*math.pi) if i>7 else .20*st); ortho(0,.05,3.7,3.1,70,math.radians(-7)); clear(); C.sc.view_settings.exposure=.15
        world((.05,.09,.10),.7); area((0,-1.5,7),(0,0,0),2.6,2.6,520,(.52,1,.36)); area((-5,-5,3),(0,0,0),3,3,210,(.80,.95,1)); area((5,3,3),(0,0,0),2,3,240,(.45,1,.32)); area((0,-2,-5),(0,0,0),5,4,60,(.35,1,.22)); go(f'{out}/cow{i:02d}.png',spp)
