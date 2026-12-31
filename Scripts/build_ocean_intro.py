"""Build an editable 7 s opening shot from Ocean's four placed aircraft. No map saves."""
import unreal as u
import math
from pathlib import Path
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert world.get_path_name()=='/Game/chapter/Ocean.Ocean'
name='LS_OceanIntro'
assert not (Path(u.Paths.project_content_dir())/'Ocean'/(name+'.uasset')).exists()
actors=sorted(u.GameplayStatics.get_all_actors_of_class(world,u.EnemyAircraftBase),key=lambda a:(not isinstance(a,u.EnemyShadow22),a.get_actor_location().x,a.get_actor_location().y))
assert len(actors)==4 and isinstance(actors[0],u.EnemyShadow22)
seq=u.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game/Ocean',u.LevelSequence,u.LevelSequenceFactoryNew())
fps=30
end=210
seq.set_display_rate(u.FrameRate(fps,1))
seq.set_playback_start(0)
seq.set_playback_end(end)
def smooth(t):
 t=max(0,min(1,t))
 return t*t*(3-2*t)
def vec(v):return (v.x,v.y,v.z)
def add(a,b):return tuple(i+j for i,j in zip(a,b))
def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def mix(a,b,t):return tuple(i+(j-i)*t for i,j in zip(a,b))
def xyz(t):return tuple(i*100 for i in t)
def angles(d):
 x,y,z=d
 return (math.degrees(math.atan2(z,math.hypot(x,y))),math.degrees(math.atan2(y,x)))
def animate(binding,start,stop,fn):
 track=binding.add_track(u.MovieScene3DTransformTrack)
 section=track.add_section()
 section.set_range(start,stop)
 section.set_completion_mode(u.MovieSceneCompletionMode.RESTORE_STATE)
 channels=section.get_channels_by_type(u.MovieSceneScriptingDoubleChannel)
 assert len(channels)>=9
 for c in channels[6:9]: c.set_default(1.)
 for frame in range(start,stop+1):
  key=fn(frame/fps)
  for c,v in zip(channels[:6],key):
   c.add_key(u.FrameNumber(frame),float(v),interpolation=u.MovieSceneKeyInterpolation.LINEAR)
finals=[vec(a.get_actor_location()) for a in actors]
tight=[(0,0,0),(27,-24,-4),(27,24,-4),(56,0,7)]
def pos(i,t):
 leader=add(finals[0],xyz(((7-t)*205,0,0)))
 return add(leader,mix(xyz(tight[i]),sub(finals[i],finals[0]),smooth((t-2.8)/4.2)))
for i,actor in enumerate(actors):
 b=seq.add_possessable(actor)
 b.set_name(actor.get_actor_label())
 def plane(t):
  if t>=7:return finals[i]+(0,0,180)
  pitch,yaw=angles(sub(pos(i,t+.005),pos(i,t-.005)))
  bank=(0,22,-22,-29)[i]*math.sin(2*math.pi*max(0,t-2.8)/4.2)
  return pos(i,t)+(bank,pitch,yaw%360)
 animate(b,0,end,plane)
 print('SHOT aircraft',b.get_name(),seq.locate_bound_objects(b,world))
cuts=seq.add_track(u.MovieSceneCameraCutTrack)
def camera(label,start,stop,fov,offset0,offset1,aim0,aim1,roll):
 b=seq.add_spawnable_from_class(u.CameraActor)
 b.set_name(label)
 template=b.get_object_template()
 assert template
 print('SHOT template',template,[x for x in dir(template) if 'camera' in x]);lens=template.get_editor_property('camera_component')
 lens.set_editor_property('field_of_view',fov)
 lens.set_editor_property('constrain_aspect_ratio',False)
 def shot(t):
  k=(t*fps-start)/(stop-start)
  eye=mix(offset0,offset1,k)
  target=mix(aim0,aim1,k)
  pitch,yaw=angles(sub(target,eye))
  return add(pos(0,t),xyz(eye))+(roll*(1-2*k),pitch,yaw)
 animate(b,start,stop,shot)
 cut=cuts.add_section()
 cut.set_range(start,stop)
 cut.set_camera_binding_id(seq.get_binding_id(b))
 print('SHOT camera',label,start,stop,fov)
camera('01 | Shadow flight',0,84,50,(-112,-52,23),(-68,-32,10),(18,0,1),(16,0,1),1.5)
camera('02 | Lead pass',84,153,56,(-23,-27,8),(10,-25,4),(-2,0,2.8),(0,0,3.1),-3)
camera('03 | Break',153,210,62,(-165,-50,27),(-24,-13,3),(5,0,2),(0,0,3),2)
assert u.EditorAssetLibrary.save_loaded_asset(seq,False)
print('SHOT SAVED',seq.get_path_name())
