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

Script_Argument :: struct {
    kind: Script_Argument_Kind;
    block: u8;
    data_type: Script_Data_Type;
    value: u32;
};

Script_Argument_Kind :: enum {
    CONSTANT :: 0x00;
    GAME_VARIABLE :: 0x01;
    LOCAL_VARIABLE :: 0x02;
    SHARED_VARIABLE :: 0x03;
    GAME_VARIABLE_OUT :: 0x11;
    LOCAL_VARIABLE_OUT :: 0x12;
    SHARED_VARIABLE_OUT :: 0x13;
}

Script_Data_Type :: enum u16 {
    S8;
    U8;
    S16;
    U16;
    S32;
    U32;
    F32;
}

Script_Command :: struct {
    argument_count: u16;
    command_id: u16;
    arguments_head: Script_Argument;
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
        
        script_id := -1;
        
        while true {
            if opcode(cursor.*) == .LABEL {
                if script_id != -1 {
                    write_entire_file(tprint("%/%.fs", map_root, script_id), builder_to_string(*word_stream));
                }
                script_id = operand(cursor.*);
                if script_id.(Script_Word) == .END_OF_SCRIPT break;
            }
            index := -1;
            for word_values if opcode(cursor.*).(s64) == it then index = it_index;
            if index != -1 {
                name := word_names[index];
                // msg(.NOTE, name);
                print_to_builder(*word_stream, "%\n", name);
            }
            cursor = eat_word(cursor);
        }
    }
}