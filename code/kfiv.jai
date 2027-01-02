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

// @@ script

Script_Word :: enum u32 {
    LABEL :: 0x190;
    END :: 0x191;
    IF :: 0x192;
    BEGIN_NOWAIT :: 0x194;
    END_NOWAIT :: 0x195;
    SET :: 0x196;
    JUMP :: 0x197;
    HALT :: 0x19D;
    END_OF_SCRIPT :: 0x7FFE;
}

opcode :: (word: Script_Word) -> Script_Word {
    return word >> 16;
}

operand :: (word: Script_Word) -> u32 {
    return word.(u32) & 0xFFFF;
}

eat_word :: (start: *Script_Word) -> next_word: *Script_Word {

    cursor := start;
    word := cursor.*;
    cursor += 1;
    if opcode(word) == {
        case .IF;
          cursor += (operand(word) >> 8) * 5 + 1;
        case .SET;
          cursor += operand(word);
        case .HALT;
          cursor += operand(word) + 1;
        case;
          cursor += operand(word) * 2;
        case .LABEL; #through;
        case .END; #through;
        case .BEGIN_NOWAIT; #through;
        case .END_NOWAIT; #through;
        case .JUMP;
    }
    
    return cursor;
}

unpack_scripts :: () {
    
    make_directory_if_it_does_not_exist("KF4_DAT");
    
    for map_file: map_files {
        
        _, map_id, _ := split_from_left(map_file[0], ".");
        map_root := tprint("KF4_DAT/map_%", map_id);
        make_directory_if_it_does_not_exist(map_root);
        
        map_data := map_file[1];
        map_header := map_data.data.(*Map_Header);
        
        word_stream: String_Builder;
        cursor := (map_data.data + map_header.script_offset).(*Script_Word);
        
        word_names := enum_names(Script_Word);
        word_values := enum_values_as_s64(Script_Word);
        
        while true {
            if opcode(cursor.*) == .LABEL && operand(cursor.*).(Script_Word) == .END_OF_SCRIPT break;
            index := -1;
            for word_values if opcode(cursor.*).(s64) == it then index = it_index;
            if index != -1 {
                name := word_names[index];
                // msg(.NOTE, name);
                print_to_builder(*word_stream, "%\n", name);
            }
            cursor = eat_word(cursor);
        }
        
        write_entire_file(tprint("%/all.fs", map_root), builder_to_string(*word_stream));
    }
}