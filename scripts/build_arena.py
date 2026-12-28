"""Creates and saves /Game/Maps/Lvl_NeonArena for Neon Coin Dash inside UE 5.9."""
import unreal

MAP_PATH = "/Game/Maps/Lvl_NeonArena"

def get_subsystems():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    return level_sub, actor_sub

def spawn_box(actor_sub, label, loc, scale, mesh_path="/Engine/BasicShapes/Cube.Cube", folder="Arena"):
    actor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(0, 0, 0))
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    mesh = unreal.load_asset(mesh_path)
    smc = actor.static_mesh_component
    smc.set_static_mesh(mesh)
    smc.set_mobility(unreal.ComponentMobility.STATIC)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor

def add_point_light(actor_sub, label, loc, color_rgb, intensity=8000.0, radius=1400.0):
    light = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*loc), unreal.Rotator(0, 0, 0))
    light.set_actor_label(label)
    light.set_folder_path("Lighting")
    plc = light.point_light_component
    plc.set_editor_property("intensity", intensity)
    plc.set_editor_property("attenuation_radius", radius)
    plc.set_light_color(unreal.LinearColor(color_rgb[0], color_rgb[1], color_rgb[2], 1.0))
    return light

def build():
    level_sub, actor_sub = get_subsystems()
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        level_sub.load_level(MAP_PATH)
        for existing in list(actor_sub.get_all_level_actors()):
            actor_sub.destroy_actor(existing)
    else:
        level_sub.new_level(MAP_PATH)

    # Set World GameMode override to ANeonCoinDashGameMode
    world = unreal.EditorLevelLibrary.get_editor_world()
    gm_class = unreal.load_class(None, "/Script/NeonCoinDash.NeonCoinDashGameMode")
    world.get_world_settings().set_editor_property("default_game_mode", gm_class)

    # Main runway floor + start pad + raised jump pads + finish deck
    spawn_box(actor_sub, "Runway_Floor", (0, 0, -25), (46.0, 12.0, 0.5))
    spawn_box(actor_sub, "Start_Pad", (-2050, 0, 0), (5.0, 8.0, 0.25))
    spawn_box(actor_sub, "JumpPad_Mid1", (-400, -260, 75), (3.4, 3.0, 0.35))
    spawn_box(actor_sub, "JumpPad_Mid2", (650, 260, 105), (3.4, 3.0, 0.35))
    spawn_box(actor_sub, "Finish_Deck", (2000, 0, 55), (5.5, 9.0, 0.4))

    # Side guide rails
    spawn_box(actor_sub, "Rail_Left", (0, -610, 45), (46.0, 0.25, 0.9))
    spawn_box(actor_sub, "Rail_Right", (0, 610, 45), (46.0, 0.25, 0.9))
    spawn_box(actor_sub, "Back_Wall", (-2310, 0, 85), (0.3, 12.4, 1.8))
    spawn_box(actor_sub, "Finish_Arch_L", (2220, -340, 220), (0.4, 0.4, 4.0))
    spawn_box(actor_sub, "Finish_Arch_R", (2220, 340, 220), (0.4, 0.4, 4.0))
    spawn_box(actor_sub, "Finish_Arch_Top", (2220, 0, 420), (0.4, 7.2, 0.4))

    # PlayerStart facing +X toward the coins
    ps = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-2050, 0, 120), unreal.Rotator(0, 0, 0))
    ps.set_actor_label("PlayerStart")
    ps.set_folder_path("Gameplay")

    # 10 Neon Coin Pickups arranged down the track
    coin_class = unreal.load_class(None, "/Script/NeonCoinDash.NeonCoinPickup")
    coin_positions = [
        (-1550, 0, 95),
        (-1180, -240, 95),
        (-820, 240, 95),
        (-400, -260, 195),   # on JumpPad_Mid1
        (-50, 0, 115),
        (300, -220, 95),
        (650, 260, 225),     # on JumpPad_Mid2
        (1100, 0, 115),
        (1520, -210, 95),
        (1980, 0, 180),      # finish coin
    ]
    for i, pos in enumerate(coin_positions, start=1):
        coin = actor_sub.spawn_actor_from_class(coin_class, unreal.Vector(*pos), unreal.Rotator(0, 0, 0))
        coin.set_actor_label(f"Coin_{i:02d}")
        coin.set_folder_path("Coins")

    # 4 oscillating magenta hazard barriers
    hazard_class = unreal.load_class(None, "/Script/NeonCoinDash.NeonHazardBarrier")
    hazard_specs = [
        ("Hazard_01", (-1000, 0, 80), 360.0, 1.5, 0.0),
        ("Hazard_02", (-200, 0, 80), 380.0, 1.9, 1.4),
        ("Hazard_03", (880, 0, 80), 400.0, 2.1, 2.6),
        ("Hazard_04", (1560, 0, 80), 390.0, 2.3, 0.7),
    ]
    for label, loc, amp, speed, phase in hazard_specs:
        h = actor_sub.spawn_actor_from_class(hazard_class, unreal.Vector(*loc), unreal.Rotator(0, 0, 0))
        h.set_actor_label(label)
        h.set_folder_path("Hazards")
        h.set_editor_property("move_offset", unreal.Vector(0.0, amp, 0.0))
        h.set_editor_property("move_speed", speed)
        h.set_editor_property("phase_offset", phase)

    # Lighting: moody dusk/neon look
    dir_light = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 600), unreal.Rotator(-38, -35, 0))
    dir_light.set_actor_label("KeyLight")
    dir_light.set_folder_path("Lighting")
    dir_light.light_component.set_editor_property("intensity", 2.2)
    dir_light.light_component.set_light_color(unreal.LinearColor(0.65, 0.8, 1.0, 1.0))

    sky_light = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 800), unreal.Rotator(0, 0, 0))
    sky_light.set_actor_label("AmbientSkyLight")
    sky_light.set_folder_path("Lighting")
    sky_light.light_component.set_editor_property("intensity", 0.9)

    add_point_light(actor_sub, "NeonLight_Start", (-1950, 0, 320), (0.05, 0.9, 1.0), 18000.0, 1600.0)
    add_point_light(actor_sub, "NeonLight_MidA", (-400, -260, 360), (1.0, 0.15, 0.6), 20000.0, 1700.0)
    add_point_light(actor_sub, "NeonLight_MidB", (650, 260, 360), (0.15, 0.95, 1.0), 20000.0, 1700.0)
    add_point_light(actor_sub, "NeonLight_Finish", (2050, 0, 360), (1.0, 0.8, 0.1), 24000.0, 1800.0)

    # Save the level
    saved = level_sub.save_current_level()
    unreal.EditorAssetLibrary.save_asset(MAP_PATH, only_if_is_dirty=False)
    unreal.log(f"NEON_ARENA_BUILT saved={saved} path={MAP_PATH} coins={len(coin_positions)} hazards={len(hazard_specs)}")

if __name__ == "__main__":
    build()
