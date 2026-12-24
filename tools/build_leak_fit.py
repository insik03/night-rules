"""Background Blender. Dimensions in cm, world conversion at part creation."""
from pathlib import Path
import bpy, json
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
out=root/'Art/EnvironmentConcepts/leak-fit-v1'
out.mkdir(parents=True,exist_ok=True)
scene=bpy.context.scene
assert not bpy.data.filepath
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
def mat(name,color,metal=0):
    m=bpy.data.materials.new('M_HF_'+name)
    m.diffuse_color=(*color,1)
    m.use_nodes=True
    shader=m.node_tree.nodes['Principled BSDF']
    shader.inputs['Base Color'].default_value=m.diffuse_color
    shader.inputs['Metallic'].default_value=metal
    shader.inputs['Roughness'].default_value=.5
    return m
porcelain=mat('Enamel',(.56,.53,.43))
face=mat('Sage',(.19,.26,.22))
trim=mat('Chrome',(.38,.4,.39),.48)
dark=mat('Seal',(.038,.046,.043))
parts=[]
def box(name,c,s,m,r=.2):
    bpy.ops.mesh.primitive_cube_add(size=1,location=Vector(c)/100)
    ob=bpy.context.object
    ob.name=name
    ob.dimensions=Vector(s)/100
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    ob.data.materials.append(m)
    b=ob.modifiers.new('Edge','BEVEL')
    b.width=r/100
    b.segments=3
    bpy.ops.object.modifier_apply(modifier=b.name)
    parts.append(ob)
    return ob
def bounds(obs):
    bpy.context.view_layer.update()
    points=[o.matrix_world@Vector(v)*100 for o in obs for v in o.bound_box]
    return [Vector(fn(p[i] for p in points) for i in range(3)) for fn in [min,max]]
report={}
def measure(label,obs,target):
    a,b=bounds(obs)
    size=b-a
    assert (size-Vector(target)).length<.02 and abs(a.z)<.02,(label,size,a)
    report[label]=[round(n,3) for n in size]
box('Worktop',(0,0,85),(240,65,6),porcelain,.42)
box('Front lip',(0,-32.2,84.9),(239.6,.6,1),trim,.12)
box('Housing',(0,1,45),(236,59,74),porcelain)
box('Kick',(0,2,4),(230,54,8),dark)
for x in [-88.5,-29.5,29.5,88.5]:
    box('Panel',(x,-29.25,45),(58.5,1.5,73),face)
    for dx in [-5,5]:
        box('Handle post',(x+dx,-30.8,68),(1.1,1.6,1.3),trim)
    box('Handle',(x,-32,68),(13,1,1.45),trim,.32)
measure('counter',parts,(240,65,88))
bpy.ops.object.select_all(action='DESELECT')
for ob in parts:ob.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(out/'SM_HF_Counter.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=False,mesh_smooth_type='FACE')
for ob in parts:ob.location.x-=.85
parts.clear()
base=root/'Art/GeneratedProps/recent-assets-v1/Unreal'
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.import_scene.fbx(filepath=str(base/'SM_RA_Washer.fbx'))
washer=[o for o in bpy.context.selected_objects if o.type=='MESH']
measure('washer',washer,(65,65.589,83.59))
for ob in washer:
    for m in ob.data.materials:
        if m and m.use_nodes:
            n=m.node_tree.nodes.new('ShaderNodeTexImage')
            n.image=bpy.data.images.load(str(base/'T_CP_washer_base.png'),check_existing=True)
            m.node_tree.links.new(n.outputs['Color'],m.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
    other=ob.copy()
    scene.collection.objects.link(other)
    other.location.x+=.9
    ob.location.z+=.1141
box('Stand tray',(0,0,10.41),(65,70,2),trim,.3)
box('Lower frame',(0,0,5.71),(64,69,7.4),face)
for x in [-28,28]:
    for y in [-30,30]:box('Rubber',(x,y,1.01),(6,6,2.02),dark)
measure('stand_option',parts+washer,(65,70,95))
for ob in parts+washer:ob.location.x+=1.85
(out/'dimensions-cm.json').write_text(json.dumps(report,indent=2))
box('Floor',(0,0,-2.5),(2200,2200,5),mat('Floor',(.12,.125,.115)))
def aim(ob,pt):
    ob.rotation_euler=(Vector(pt)-ob.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(2.4,-7,3.15))
scene.camera=bpy.context.object
aim(scene.camera,(.08,0,.51))
scene.camera.data.type='ORTHO'
scene.camera.data.ortho_scale=4.85
for pos,power in [((-2,-3,4),350),((3,1,4),250),((1,-4,2),90)]:
    bpy.ops.object.light_add(type='AREA',location=pos)
    light=bpy.context.object
    light.data.energy=power
    light.data.size=3
    aim(light,(0,0,0))
scene.render.engine='CYCLES'
scene.cycles.samples=6
scene.render.threads_mode='FIXED'
scene.render.threads=2
scene.render.resolution_x,scene.render.resolution_y=1200,480
scene.render.resolution_percentage=100
scene.render.filepath=str(out/'review.png')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'review.blend'),relative_remap=True)
bpy.ops.render.render(write_still=True)
