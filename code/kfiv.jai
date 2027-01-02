// @NOTE(payl): 32-bit pointers!!
KFIV_Offset :: u32;

// @@ MAP

map_files: [..][2] string;

Map_Header :: struct {
    
    file_size: s32;
    record_models_offset: s32;
    record_collision_offset: s32;
    object_model_offset: s32;
    skinned_object_model_offset: s32;
    object_collision_offset: s32;
    object_motion_offset: s32;
    _: [4] u8;
    item_models_offset: s32;
    packet_table_offset: s32;
    sound_bank_offset: s32;
    record_model_count: u16;
    _: [2] u8;
    plain_object_model_count: u16;
    skinned_object_model_count: u16;
    object_collision_count: u16;
    object_motion_count: u16;
    _: [2] u8;
    extra_model_count: u16;
    record_count: u16;
    flag_block_count: u16;
    object_count: u16;
    spawn_count: u16;
    item_count: u16;
    _: [6] u8;
    script_offset: s32;
    fog_colors: [4][4] u8;
    player_start_x: float;
    player_start_y: float;
    player_start_z: float;
    player_start_heading: float;
    sound_bank_file_index: s8;
    light_block: u8;
    _: [6] u8;
    screen_tint_red: u8;
    screen_tint_green: u8;
    screen_tint_blue: u8;
    screen_tint_alpha: u8;
    draw_distance: float;
}

// @@ MOD

Key_Model_File :: struct {
    _: [4] u8;
    part_offset: s32;
    _: [4] u8;
    texture_offset: s32;
}

Pool_Part_File :: struct {
    records_end: KFIV_Offset; // PoolPartRecord
    _: [4] u8;
    part_count: u32;
    _: [4] u8;
    parts_head: Pool_Part;
}

Pool_Part :: struct {
    
    position: Vector4;
    rotation: Vector4;
    scale: Vector4;
    strip_count: u16;
    _: [2] u8;
    material_offset: KFIV_Offset; // PoolPartMaterial
    point_count: u16;
    _: [2] u8;
    points_offset: KFIV_Offset; // Vector4
    normal_count: u16;
    _: [2] u8;
    normals_offset: KFIV_Offset; // Vector4
    _: [8] u8;
}