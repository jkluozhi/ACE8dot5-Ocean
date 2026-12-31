"""Read-only disk check for the Ocean level. Use -ExecutePythonScript in an isolated editor with Ocean loaded."""
import unreal as u
assert 'verify_ocean.py' in u.SystemLibrary.get_command_line().lower()
w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert w.get_path_name()=='/Game/chapter/Ocean.Ocean'
a=u.GameplayStatics.get_all_actors_of_class(w,u.Actor)
gm=w.get_world_settings().get_editor_property('default_game_mode')
assert gm.get_name()=='BP_FlightGameMode_Yukikaze_C'
for key in ['default_pawn_class','hud_class']:
    print('OCEAN',key,u.get_default_object(gm).get_editor_property(key))
for cls,count in [(u.PlayerStart,1),(u.EnemyShadow,3),(u.EnemyShadow22,1),(u.DirectionalLight,2),(u.SkyAtmosphere,1),(u.ExponentialHeightFog,0),(u.SkyLight,1),(u.VolumetricCloud,1)]:
    found=[x for x in a if isinstance(x,cls)]
    print('OCEAN',cls.__name__,len(found))
    assert len(found)==count
start=next(x for x in a if isinstance(x,u.PlayerStart))
for x in a:
    if isinstance(x,u.EnemyAircraftBase):
        d=x.get_distance_to(start)
        print('OCEAN',x.get_actor_label(),d/100,x.get_editor_property('combat_enabled'))
        assert x.get_editor_property('combat_enabled') and x.get_editor_property('missile_range')<d<x.get_editor_property('detection_range')
sea=next(x for x in a if x.get_actor_label()=='Ocean | Open water')
c=sea.static_mesh_component
m=c.get_material(0)
print('OCEAN',m.get_path_name(),sea.get_actor_bounds(False),c.get_collision_profile_name())
assert m.get_path_name()=='/Game/Ocean/MI_OceanDusk.MI_OceanDusk'
assert sea.get_actor_bounds(False)[1].x>=5999999
m=m.get_editor_property('parent')
assert m.get_name()=='M_SunsetWater'
for p in [u.MaterialProperty.MP_EMISSIVE_COLOR,u.MaterialProperty.MP_BASE_COLOR,u.MaterialProperty.MP_NORMAL,u.MaterialProperty.MP_ROUGHNESS]:
    assert u.MaterialEditingLibrary.get_material_property_input_node(m,p)
hit=u.SystemLibrary.line_trace_single(w,u.Vector(-85000,0,12000),u.Vector(-85000,0,-1000),u.TraceTypeQuery.ECC_VISIBILITY,False,[],u.DrawDebugTrace.NONE,True)
print('OCEAN HIT',hit.to_tuple()[4] if hit else None);assert hit and abs(hit.to_tuple()[4].z)<1
dome=next(x for x in a if x.get_actor_label()=='Ocean_DuskSky').static_mesh_component
print('OCEAN dome',dome.get_collision_enabled(),dome.get_collision_profile_name(),dome.get_material(0))
assert dome.get_material(0).get_name()=='M_LevelDusk'
assert dome.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
print('OCEAN VERIFIED')
