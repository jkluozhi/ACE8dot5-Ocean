"""Check saved bindings and sample cuts in a separate editor. Never save preview poses."""
import unreal as u
assert 'verify_ocean_intro.py' in u.SystemLibrary.get_command_line().lower()
w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert w.get_path_name()=='/Game/chapter/Ocean.Ocean'
ls=u.load_asset('/Game/Ocean/LS_OceanIntro')
assert ls.get_playback_end()==210
players=u.GameplayStatics.get_all_actors_of_class(w,u.LevelSequenceActor)
assert len(players)==1 and players[0].get_sequence()==ls
actors=[ls.locate_bound_objects(b,w)[0] for b in ls.get_possessables()]
assert len(actors)==4
lead=next(a for a in actors if isinstance(a,u.EnemyShadow22))
start=[a.get_actor_transform() for a in actors]
cuts=ls.find_tracks_by_type(u.MovieSceneCameraCutTrack)[0].get_sections()
assert len(cuts)==3
lib=u.LevelSequenceEditorBlueprintLibrary
assert lib.open_level_sequence(ls)
try:
 minimum=1e12
 for f in range(210):
  lib.set_current_time(f)
  cut=next(c for c in cuts if c.get_start_frame()<=f<c.get_end_frame())
  camera=lib.get_bound_objects(cut.get_camera_binding_id())[0]
  target=lead.get_actor_location()
  loc=camera.get_actor_location()
  delta=target-loc
  depth=delta.dot(camera.get_actor_forward_vector())
  if f in [0,42,83,84,115,152,153,180,209]: print('SHOT',f,camera.get_name(),round(target.x),round(depth),camera.camera_component.field_of_view)
  minimum=min(minimum,*(a.get_distance_to(camera) for a in actors))
  assert depth>1000
  if f==0:assert target.x>200000
  if f==209:assert abs(target.x-85000)<800
  for a in actors:assert a.get_actor_forward_vector().x<-.65
 print('SHOT minimum separation cm',minimum)
 assert minimum>1600
finally:
 lib.close_level_sequence()
for a,origin in zip(actors,start):
 assert (a.get_actor_location()-origin.translation).length()<1.
print('SHOT VERIFIED')
