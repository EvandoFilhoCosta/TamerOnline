"""Native low-poly enterable buildings, shared crisp atlases and separately instanced roofs."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
STEP='05_buildings';start(STEP)
WALL=.25;DOOR_WIDTH=1.6;DOOR_HEIGHT=2.4;SIZE=1024
REPORT={}

def atlas(key,roof_color):
    """One 1024 atlas per building family: plaster, trim, glass, roof, foundation, floor."""
    colors=[(.71,.69,.60),(.84,.83,.74),(.15,.34,.43),roof_color,(.38,.40,.37),(.52,.49,.41),(.20,.25,.27),(.56,.59,.57)]
    pixels=np.ones((SIZE,SIZE,4),np.float32)
    y,x=np.mgrid[0:512,0:256];fx=x/256;fy=y/512
    for i,color in enumerate(colors):
        noise=.012*np.sin(fx*math.tau*41)*np.sin(fy*math.tau*37)
        if i==3:
            noise-=(((fy*14)%1<.06)|(((fx*8+np.floor(fy*14)*.5)%1)<.04))*.10
        if i==4:noise-=(((fy*9)%1<.04)|(((fx*4+np.floor(fy*9)*.5)%1)<.04))*.08
        pixels[(i//4)*512:(i//4+1)*512,(i%4)*256:(i%4+1)*256,:3]=np.clip(np.array(color)+noise[:,:,None],0,1)
    im=bpy.data.images.new('V05_atlas_'+key,width=SIZE,height=SIZE);im.pixels.foreach_set(pixels.ravel())
    im.filepath_raw=str(OUT/'textures'/('building_'+key+'.png'));im.file_format='PNG';im.save();im.pack()
    m=simple_mat('V05 building '+key,colors[0]);tex=m.node_tree.nodes.new('ShaderNodeTexImage');tex.image=im
    p=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED');m.node_tree.links.new(tex.outputs['Color'],p.inputs['Base Color']);m.node_tree.nodes.active=tex
    return m

class Builder:
    """Accumulate disconnected solid architectural pieces into one export mesh."""
    def __init__(self):self.v=[];self.f=[];self.tiles=[]
    def add(self,vs,fs,tile):
        n=len(self.v);self.v.extend(vs);self.f.extend([tuple(n+i for i in f) for f in fs]);self.tiles.extend([tile]*len(fs))
    def box(self,c,d,tile):
        x,y,z=c;a,b,h=[q/2 for q in d]
        self.add([(x+u*a,y+v*b,z+w*h) for u,v,w in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]],[(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],tile)
    def finish(self,name,c,material,scale=(1,1,1),offset=(0,0,0)):
        o=mesh(name,[tuple((p[i]+offset[i])/scale[i] for i in range(3)) for p in self.v],self.f,c,material)
        uv=o.data.uv_layers.new(name='V05_UV')
        for p,t in zip(o.data.polygons,self.tiles):
            axes=sorted(range(3),key=lambda i:abs(p.normal[i]))[:2]
            coords=[Vector(self.v[o.data.loops[li].vertex_index]) for li in p.loop_indices]
            lo=[min(v[i] for v in coords) for i in axes];hi=[max(v[i] for v in coords) for i in axes]
            for li,v in zip(p.loop_indices,coords):
                a=[(v[i]-l)/max(h-l,.001) for i,l,h in zip(axes,lo,hi)]
                uv.data[li].uv=((t%4+.02+.96*a[0])/4,(t//4+.02+.96*a[1])/2)
        o['wall_thickness_m']=WALL;o['door_clear_width_m']=DOOR_WIDTH;o['door_clear_height_m']=DOOR_HEIGHT
        return o

def walls(w,d,h,variant=0):
    b=Builder();f=.125
    b.box((0,0,0),(w,d,.25),5) # top is exactly the entrance datum
    b.box((0,d/2-WALL/2,h/2),(w,WALL,h),0)
    for x in (-w/2+WALL/2,w/2-WALL/2):b.box((x,0,h/2),(WALL,d-WALL*2,h),0)
    side=(w-DOOR_WIDTH)/2
    for x in (-(DOOR_WIDTH+side)/2,(DOOR_WIDTH+side)/2):b.box((x,-d/2+WALL/2,h/2),(side,WALL,h),0)
    lintel=h-f-DOOR_HEIGHT
    b.box((0,-d/2+WALL/2,h-lintel/2),(DOOR_WIDTH,WALL,lintel),0)
    # Door jambs are outside the clear opening. No leaf or threshold blocks entry.
    for x in (-.88,.88):b.box((x,-d/2-.045,1.34),(.16,.12,2.68),1)
    b.box((0,-d/2-.045,2.69),(1.92,.12,.16),1)
    # Front windows, with contrasting inset-looking glass and slim mullions.
    for x in (-w*.29,w*.29):
        b.box((x,-d/2-.03,1.65),(1.28,.09,1.34),1)
        b.box((x,-d/2-.085,1.65),(1.08,.035,1.12),2)
        b.box((x,-d/2-.11,1.65),(.055,.035,1.12),1)
        b.box((x,-d/2-.11,1.65),(1.08,.035,.055),1)
    for x in (-w/2+.10,w/2-.10):b.box((x,-d/2-.04,h/2),(.20,.12,h),1)
    # Plinths are split at the doorway too.
    for x in (-(DOOR_WIDTH+side)/2,(DOOR_WIDTH+side)/2):b.box((x,-d/2-.035,.25),(side,.10,.25),4)
    if variant==1:b.box((0,-d/2-.4,h-.12),(w*.72,.9,.18),1)
    if variant==2:
        for x in (-w*.37,w*.37):b.box((x,-d/2-.08,h*.55),(.25,.22,h*.9),4)
    return b

def roof(w,d,rise,variant=0):
    b=Builder();w+=.65;d+=.65
    # Two solid roof slopes and end gables; all belong to the removable roof.
    for side in (-1,1):
        vs=[(side*w/2,-d/2,0),(side*w/2,d/2,0),(0,d/2,rise),(0,-d/2,rise)]
        b.add(vs+[(x,y,z-.16) for x,y,z in vs],[(0,1,2,3),(7,6,5,4),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)],3)
    for y in (-d/2+.18,d/2-.18):b.add([(-w/2,y,-.05),(w/2,y,-.05),(0,y,rise-.12)],[(0,1,2)],0)
    b.box((0,0,rise),(.16,d,.16),1)
    b.box((-w*.28,d*.24,rise*.8),(.55,.65,1.2),4)
    for x in (-w/2,w/2):b.box((x,0,-.03),(.16,d,.20),1)
    return b

def empty_collection(name):
    c=bpy.data.collections.get(name)
    if c is None:c=bpy.data.collections.new(name)
    for o in list(c.objects):bpy.data.objects.remove(o,do_unlink=True)
    return c

def family(key,asset,roof_asset,wall_instance,roof_instance,w,d,variant=0,color=(.48,.22,.17)):
    m=atlas(key,color);ws=tuple(wall_instance.scale);rs=tuple(roof_instance.scale)
    h=roof_instance.location.z-wall_instance.location.z+.08
    c=empty_collection(asset);rc=empty_collection(roof_asset)
    wo=walls(w,d,h,variant).finish('V05_'+key+'_walls',c,m,ws)
    ro=roof(w,d,min(w*.24,3.1),variant).finish('V05_'+key+'_roof',rc,m,rs,
        (wall_instance.location.x-roof_instance.location.x,wall_instance.location.y-roof_instance.location.y,0))
    REPORT[key]={'wall_triangles':sum(len(p.vertices)-2 for p in wo.data.polygons),
                 'roof_triangles':sum(len(p.vertices)-2 for p in ro.data.polygons),'footprint_m':[w,d],
                 'wall_height_m':h,'wall_thickness_m':WALL,'door_m':[DOOR_WIDTH,DOOR_HEIGHT]}
    return c,rc

family('pallet_house','ASSET_house_pallet','ASSET_house_roof',bpy.data.objects['Pallet_House_01_Structure'],bpy.data.objects['Pallet_House_01_Roof'],7.25,6.4)
family('center','ASSET_v_center','ASSET_v_center_roof',bpy.data.objects['V_Center'],bpy.data.objects['V_Center_Roof'],17,16.8,1,(.53,.18,.15))
family('mart','ASSET_v_mart','ASSET_v_mart_roof',bpy.data.objects['V_Mart'],bpy.data.objects['V_Mart_Roof'],14,14,2,(.14,.30,.49))
# Verdélia uses three purpose-built variants, retaining every existing instance placement/scale.
for variant in range(3):
    i=variant+1;wi=bpy.data.objects[f'V_House_{i:02d}_Structure'];ri=bpy.data.objects[f'V_House_{i:02d}_Roof']
    c,rc=family('viridian_house_'+str(i),'ASSET_v05_house_'+str(i),'ASSET_v05_house_'+str(i)+'_roof',wi,ri,12,10.6,variant,[(.45,.24,.18),(.31,.37,.30),(.40,.29,.22)][variant])
    for j in range(i,15,3):
        bpy.data.objects[f'V_House_{j:02d}_Structure'].instance_collection=c
        bpy.data.objects[f'V_House_{j:02d}_Roof'].instance_collection=rc
# Remove obsolete Tripo lab shells and their closure strips, keeping terrace and stairs.
for o in list(bpy.data.collections['Pallet_Reference'].all_objects):
    if 'Laboratory' in o.name or 'lab_eave_closure' in o.name or 'tower_roof_seating' in o.name:
        bpy.data.objects.remove(o,do_unlink=True)
m=atlas('laboratory',(.48,.25,.19));w=walls(25,16,6.4,1)
wo=w.finish('V05_Laboratory_walls',col('Aurora','Structures'),m,offset=(-139.5,-119,10))
r=roof(25,16,2.7)
# Observatory dome: low-poly hemisphere, glass with stone ribs in the same roof mesh.
cx,cy,base=-131,-115.6,18.1
vs=[]
for j in range(9):
    theta=(math.pi/2)*j/8
    for i in range(32):
        a=math.tau*i/32;vs.append((cx+3.6*math.cos(theta)*math.cos(a),cy+3.6*math.cos(theta)*math.sin(a),base+3.6*math.sin(theta)))
fs=[(j*32+i,j*32+(i+1)%32,(j+1)*32+(i+1)%32,(j+1)*32+i) for j in range(8) for i in range(32)]
ro=r.finish('V05_Laboratory_roof',col('Aurora','Roofs'),m,offset=(-139.5,-119,16.4))
dome=Builder();dome.add(vs,fs,2)
do=dome.finish('V05_Laboratory_dome',col('Aurora','Roofs'),m)
REPORT['laboratory']={'wall_triangles':sum(len(p.vertices)-2 for p in wo.data.polygons),
 'roof_triangles':sum(len(p.vertices)-2 for o in (ro,do) for p in o.data.polygons),'footprint_m':[25,16],
 'wall_thickness_m':WALL,'door_m':[DOOR_WIDTH,DOOR_HEIGHT]}
for o in list(bpy.data.objects):
    if o.name.startswith(('V_Center_Eave_seat','V_Mart_Eave_seat')):bpy.data.objects.remove(o,do_unlink=True)
save(STEP,REPORT)
