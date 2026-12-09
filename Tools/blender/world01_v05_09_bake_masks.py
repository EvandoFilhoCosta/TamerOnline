"""Rasterize original vertex-painted paths into non-repeating 2048 world-space albedo maps."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
STEP='09_bake_masks';start(STEP)
SIZE=2048
CONFIG={'Route1':(-260,-88,240,259,1.0),'Verdélia':(-380,171,360,180,.625)}
report={}
for area,(x0,y0,w,h,step) in CONFIG.items():
    nx=math.ceil(w/step)+2;ny=math.ceil(h/step)+2
    masks=np.zeros((ny,nx,3),np.float32)
    objects=[o for o in col(area,'Terrain').objects if o.type=='MESH']
    for o in objects:
        a=world_vertices(o)
        original_y=(-88+(a[:,1]+88)/RATIO) if area=='Route1' else a[:,1]-SHIFT
        ix=np.clip(np.rint((a[:,0]-x0)/step).astype(int),0,nx-1);iy=np.clip(np.rint((original_y-y0)/step).astype(int),0,ny-1)
        for k,key in enumerate(('RoutePath','UrbanPave','CliffMask')):
            attr=o.data.color_attributes.get(key)
            if attr and attr.domain=='POINT':
                values=np.empty(len(attr.data)*4,np.float32);attr.data.foreach_get('color',values)
                masks[iy,ix,k]=values.reshape(-1,4)[:,0]
    yy,xx=np.mgrid[0:SIZE,0:SIZE].astype(np.float32)
    gx=(xx+.5)/SIZE*w/step;gy=(yy+.5)/SIZE*h/step
    ix=np.floor(gx).astype(int);iy=np.floor(gy).astype(int);fx=(gx-ix)[:,:,None];fy=(gy-iy)[:,:,None]
    blend=masks[iy,ix]*(1-fx)*(1-fy)+masks[iy,ix+1]*fx*(1-fy)+masks[iy+1,ix]*(1-fx)*fy+masks[iy+1,ix+1]*fx*fy
    wx=x0+(xx+.5)/SIZE*w;wy=y0+(yy+.5)/SIZE*h
    macro=.018*np.sin(wx*.047+wy*.019)*np.cos(wy*.067)+.008*np.sin(wx*3.7)*np.cos(wy*4.9)
    pixels=np.ones((SIZE,SIZE,4),np.float32);rgb=np.array((.31,.39,.19))+macro[:,:,None]
    dirt=np.array((.62,.54,.40))+macro[:,:,None]
    paving=np.zeros_like(rgb)+(.55,.55,.49)
    mortar=((wx/.85)%1<.035)|((wy/.6)%1<.035);paving-=mortar[:,:,None]*.10
    for k,target in enumerate((dirt,paving,np.zeros_like(rgb)+(.38,.40,.36))):
        weight=blend[:,:,k:k+1];rgb=rgb*(1-weight)+target*weight
    pixels[:,:,:3]=np.clip(rgb,0,1)
    im=bpy.data.images.new('V05_'+area+'_ground_baked',width=SIZE,height=SIZE);im.pixels.foreach_set(pixels.ravel())
    im.filepath_raw=str(OUT/'textures'/(area+'_ground_baked.png'));im.file_format='PNG';im.save();im.pack()
    m=simple_mat('V05 '+area+' baked ground',(.31,.39,.19));tex=m.node_tree.nodes.new('ShaderNodeTexImage');tex.image=im;tex.extension='EXTEND'
    p=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED');m.node_tree.links.new(tex.outputs[0],p.inputs['Base Color']);m.node_tree.nodes.active=tex
    for o in objects:
        o.data.materials.clear();o.data.materials.append(m)
        for p in o.data.polygons:p.material_index=0
        a=world_vertices(o);sy=(-88+(a[:,1]+88)/RATIO) if area=='Route1' else a[:,1]-SHIFT
        coords=np.column_stack(((a[:,0]-x0)/w,(sy-y0)/h))
        indices=np.empty(len(o.data.loops),np.int32);o.data.loops.foreach_get('vertex_index',indices)
        layer=o.data.uv_layers.get('V05_UV') or o.data.uv_layers.new(name='V05_UV');o.data.uv_layers.active=layer
        layer.data.foreach_set('uv',coords[indices].astype(np.float32).ravel())
    report[area]={'resolution':SIZE,'dirt_mask_max':float(blend[:,:,0].max()),'paving_mask_max':float(blend[:,:,1].max()),'meshes':len(objects)}
save(STEP,report)
