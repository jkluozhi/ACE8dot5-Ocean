import unreal as u
import builtins
if hasattr(builtins,'fast_handle'):u.unregister_slate_post_tick_callback(builtins.fast_handle)
def install():
 seen=set()
 def tick(dt):
  w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
  if not w:return
  pl=u.GameplayStatics.get_player_pawn(w,0)
  if not pl:return
  if 'spawn' not in seen:
   seen.add('spawn')
   pl.set_actor_location(u.Vector(-145000,-15330,19100),False,True)
   print('FAST facing',pl.get_actor_forward_vector())
  t=u.GameplayStatics.get_time_seconds(w)
  if int(t) not in seen:
   seen.add(int(t))
   print('FAST time',round(t,2),round(pl.get_velocity().length()*.036),[int(x.get_distance_to(pl)/100) for x in u.GameplayStatics.get_all_actors_of_class(w,u.EnemyAircraftBase)],[(r.get_name(),round(r.get_distance_to(pl)/100,1)) for r in u.GameplayStatics.get_all_actors_of_class(w,u.MissileProjectile)])
  for k in (u.GunProjectile,u.MissileProjectile):
   for x in u.GameplayStatics.get_all_actors_of_class(w,k):
    o=x.get_owner()
    if not o:continue
    key=(k,o.get_name())
    if key not in seen:
     seen.add(key)
     print('FAST weapon',x.get_name(),o.get_name(),x.actor_has_tag('EscortFX'),x.get_component_by_class(u.SphereComponent).get_collision_enabled())
 builtins.fast_handle=u.register_slate_post_tick_callback(tick)
install()
