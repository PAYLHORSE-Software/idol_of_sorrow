PS2_ISO :: struct {
    
    elf: [] u8;
    op_pss: [] u8;
    game_dat: PS2_DAT;
    append_size: s64;
}

PS2_DAT :: struct {
    
    file_entries: [] DAT_File_Entry;
}

ISO_Volume_Descriptor :: struct {
    type: u8;
    standard_id: [5] u8;
    version: u8;
    _: u8;
    system_id: [32] u8;
    volume_id: [32] u8;
    _: [2] u32;
    sector_count: u32;
    _: u32;
    _: [8] u32;
    _: [9] u32;
    root_directory: ISO_Directory_Record;
}

ISO_Directory_Record :: struct {
    BASE_RECORD_LENGTH :: 48;
    record_length: u8;
    ea_length: u8;
    data_lba: u32 #align 1;
    data_lba_be: u32 #align 1;
    data_size: u32 #align 1;
    data_size_be: u32 #align 1;
    _: [7] u8;
    flags: u8;
    _: [2] u8;
    vsn: u16;
    vsn_be: u16;
    filename_length: u8;
    filename_head: u8;
}

Path_Table :: struct {
    _: u16;
    dat_lba: u32;
    _: u32;
    dat_size: u32;
    _: u32;
}

DAT_Header :: struct {
    _: u32;
    file_count: u32;
    file_entries_head: DAT_File_Entry;
}

DAT_File_Entry :: struct {
    name: [52] u8;
    file_size: u32;
    padded_size: u32;
    dat_offset: u32;
}

TMX_Header :: struct {
    total_size: u32;
    texture_count: u32;
    _: u64;
}

TMX_File_Entry :: struct {
    tmx_offset: u32;
    _: [3] u32;
}

TIM2_Header :: struct {
    _: u32;
    image_size: u32;
    _: [2] u32;
    tex0: TEX0_Register;
    // _: [4] u32;
}

Pixel_Format :: enum u8 {
    CT32;
    CT24;
    CT16;
    CT16S :: 0x0A;
    T8 :: 0x13;
    T4 :: 0x14;
    T8H :: 0x1B;
    T4HL :: 0x24;
    T4HH :: 0x2C;
    Z32 :: 0x30;
    Z24 :: 0x31;
    Z16 :: 0x32;
    Z16S :: 0x3A;
}

#insert #run bitfields_struct(
    "TEX0_Register",
    bf("base_pointer", u64, 14),
    bf("buffer_width", u64, 6),
    bf("pixel_format", u64, 6),
    bf("width_log2", u64, 4),
    bf("height_log2", u64, 4),
    bf("has_alpha", u64, 1),
    bf("function", u64, 2),
    bf("clut_pointer", u64, 14),
    bf("clut_format", u64, 14),
    bf("clut_mode", u64, 1),
    bf("clut_offset", u64, 5),
    bf("clut_load", u64, 3)
);

SECTOR_SIZE :: 0x800;
PVD_OFFSET :: 0x8000;

resolve_lba :: (lba: u32, cs := #scope_caller) -> *void #expand {
    return cs.iso_file.data + lba * SECTOR_SIZE;
}

Append_IRX :: struct {
    src: [] u8;
    offset: s64;
    filename: string;
    lba: u32;
}

irx_list: [3] Append_IRX;

parse_ps2_iso :: (iso_file: string) -> PS2_ISO {
    output: PS2_ISO;
    
    // de_struct(ISO_Volume_Descriptor);
    // de_struct(ISO_Directory_Record);
    
    lassert(!(iso_file.count % SECTOR_SIZE));    
    
    irx_list[0] = Append_IRX.{src=ps2kbd_irx, filename="PS2KBD.IRX;1"};
    irx_list[1] = Append_IRX.{src=ps2mouse_irx, filename="PS2MOUSE.IRX;1"};
    irx_list[2] = Append_IRX.{src=usbd_irx, filename="USBD.IRX;1"};
    
    base_lba := (iso_file.count / SECTOR_SIZE).(u32);
    irx_list[0].lba = base_lba;
    
    irx_list[1].offset = align_up(irx_list[0].src.count, SECTOR_SIZE);
    irx_list[1].lba = base_lba + (irx_list[1].offset / SECTOR_SIZE).(u32);
    output.append_size += irx_list[1].offset;
    irx_list[2].offset = align_up(irx_list[1].offset + irx_list[1].src.count, SECTOR_SIZE);
    irx_list[2].lba = base_lba + (irx_list[2].offset / SECTOR_SIZE).(u32);
    output.append_size += irx_list[2].offset - irx_list[1].offset;
    end := align_up(irx_list[2].offset + irx_list[2].src.count, SECTOR_SIZE);
    output.append_size += end - irx_list[1].offset;
    
    // @@ PVD
    
    cursor := iso_file.data + PVD_OFFSET;
    pvd_descr := cursor.(*ISO_Volume_Descriptor);
    assert(pvd_descr.type == 1);
    assert(string.{pvd_descr.standard_id.count, pvd_descr.standard_id.data} == "CD001");
    assert(string.{11, pvd_descr.system_id.data} == "PLAYSTATION");
    
    pvd_descr.sector_count += (output.append_size / SECTOR_SIZE).(u32);
    
    data_directory: *ISO_Directory_Record;
    iop_directory:  *ISO_Directory_Record;
    
    // @@ root directory
    
    cursor = resolve_lba(pvd_descr.root_directory.data_lba);
    
    while true {
        
        record := cursor.(*ISO_Directory_Record);
        if !record.record_length break;
        
        filename := string.{record.filename_length, *record.filename_head};
        
        // @@ ELF
        if filename == "SLUS_203.18;1" {
            
            output.elf.data = resolve_lba(record.data_lba);
            magic := string.{4, output.elf.data};
            assert(contains(magic, "ELF"));
            
            output.elf.count = record.data_size;
            record.data_size = sorrow_elf.count;
            record.data_size_be = byteswap(sorrow_elf.count);
        }
        
        if filename == "DATA" {
            
            data_directory = resolve_lba(record.data_lba);
        }
        
        if filename == "IOP" {
            
            iop_directory = resolve_lba(record.data_lba);
        }
        
        cursor += record.record_length;
    }
    
    // @@ data directory
    
    cursor = resolve_lba(data_directory.data_lba);
    kf4dat_lba: u32;
    
    while true {
        
        record := cursor.(*ISO_Directory_Record);
        if !record.record_length break;
        
        filename := string.{record.filename_length, *record.filename_head};
        
        // @@ DAT
        if filename == "KF4.DAT;1" {
            
            kf4dat_lba = record.data_lba;
        }
        
        if filename == "KF4OP.PSS;1" {
            
            output.op_pss.data = resolve_lba(record.data_lba);
            output.op_pss.count = record.data_size;
        }
        
        cursor += record.record_length;
    }
    
    // @@ iop directory
    
    cursor = resolve_lba(iop_directory.data_lba);
    last_record: *ISO_Directory_Record;
    
    while true {
        
        record := cursor.(*ISO_Directory_Record);
        if !record.record_length break;
        
        filename := string.{record.filename_length, *record.filename_head};
        
        cursor += record.record_length;
        last_record = record;
    }
    
    irx_end := cursor;
    
    for irx_list {
        
        new_record := cursor.(*ISO_Directory_Record);
        new_record.* = last_record.*;
        new_record.record_length = (ISO_Directory_Record.BASE_RECORD_LENGTH + it.filename.count).(u8);
        new_record.data_lba = it.lba;
        new_record.data_lba_be = byteswap(new_record.data_lba);
        new_record.data_size = it.src.count.(u32);
        new_record.data_size_be = byteswap(new_record.data_size);
        new_record.filename_length = it.filename.count.(u8);
        memcpy(*new_record.filename_head, it.filename.data, it.filename.count);
        msg(.NOTE, "+ %", it.filename);
        
        if (new_record.filename_length % 2) {
            new_record.record_length += 1;
        }
        
        cursor += new_record.record_length;
    }
        
    new_irx_size := cursor - irx_end;
    iop_directory.data_size += new_irx_size.(u32);
    iop_directory.data_size_be = byteswap(iop_directory.data_size);
    
    //
    
    cursor = resolve_lba(kf4dat_lba);
    dat_header := cursor.(*DAT_Header);
    
    cursor += size_of(DAT_Header);
    cursor += 56; // XXX
    output.game_dat.file_entries.data = xx cursor;
    output.game_dat.file_entries.count = dat_header.file_count;
    
    for entry: output.game_dat.file_entries {
        
        name_str := string.{entry.name.count, entry.name.data};
        
        if cl.list {
            msg(.NOTE1, name_str);
            continue;
        }
        
        // @@ fix/mod
        EXPEDITION_KEY :: "select/i0081.mod";
        ANCIENT_KEY :: "select/i0086.mod";
        if contains(name_str, EXPEDITION_KEY) || contains(name_str, ANCIENT_KEY) {
            model_file := (resolve_lba(kf4dat_lba) + entry.dat_offset).(*Key_Model_File);
            pool_part_file := (model_file.(*u8) + model_file.part_offset).(*Pool_Part_File);
            parts: [] Pool_Part;
            parts.data = *pool_part_file.parts_head;
            parts.count = pool_part_file.part_count;
            for part: parts {
                normals: [] Vector4;
                normals.data = (pool_part_file.(*u8) + part.normals_offset).(*Vector4);
                normals.count = part.normal_count;
                for * normals it.xyz *= -1;
            }
            msg(.BINFO2, "& %", name_str);
        }
        
        // @@ dump
        if cl.dump_target && contains(name_str, cl.dump_target) {
            output: string;
            output.data = resolve_lba(kf4dat_lba) + entry.dat_offset;
            output.count = entry.padded_size;
            found, _, write_path := split_from_right(cl.dump_target, "/");
            if !found write_path = cl.dump_target;
            write_entire_file(write_path, output);
            msg(.WARN, "<< %", name_str);
        }
        
        // @@ unpack
        if cl.unpack && contains(name_str, ".map") {
            map_data: string;
            map_data.data = resolve_lba(kf4dat_lba) + entry.dat_offset;
            map_data.count = entry.padded_size;
            array_add(*map_files, [name_str, map_data]);
        }
        
        for * patch: dat_patches if contains(name_str, patch.label) {
            
            dest: [] u8;
            dest.data = resolve_lba(kf4dat_lba) + entry.dat_offset;
            dest.count = entry.padded_size;
            memcpy(dest.data, patch.src.data, patch.src.count);
            msg(.DOC1, "+ %", name_str);
        }
        
        if tmx_patches.count && contains(name_str, "menu.tmx") {
            
            tmx_start := resolve_lba(kf4dat_lba) + entry.dat_offset;
            tmx_header := tmx_start.(*TMX_Header);
            
            tmx_file_entries: [] TMX_File_Entry;
            tmx_file_entries.data = (tmx_start + size_of(TMX_Header)).(*TMX_File_Entry);
            tmx_file_entries.count = tmx_header.texture_count;
          
            for * patch: tmx_patches  {
                tim2_header := (tmx_start + tmx_file_entries[patch.index].tmx_offset).(*TIM2_Header);
                dest: [] u8;
                dest.data = tim2_header.(*u8) + size_of(TIM2_Header);
                dest.count = tim2_header.image_size + 0x400;
                src := patch.src;
                advance(*src, 64);
                memcpy(dest.data, src.data, src.count);
                msg(.BINFO, "+ %/%", name_str, patch.index);
            }
        }
    }
    
    irx_offset := align_up(iso_file.count, SECTOR_SIZE);
    irx_lba := irx_offset / SECTOR_SIZE;
    
    if cl.unpack {
        
        unpack_scripts();
    }
    
    return output;
}

DAT_Patch :: struct {
    label: string;
    src: string;    
}

dat_patches :: #run -> [] DAT_Patch {
    dat_patches: [..] DAT_Patch;
    
    dat_patch_files := file_list("pack/dat");
    for dat_patch_files {
        patch := array_add(*dat_patches);
        patch.label = path_basename(it);
        patch.src = read_entire_file(it);
    }
    
    // XXX @TODO(payl): generalize
    map_view_files := file_list("pack/dat/map_view");
    for map_view_files {
        patch := array_add(*dat_patches);
        patch.label = tprint("map_view/%", path_basename(it));
        patch.src = read_entire_file(it);
    }
    
    return dat_patches;
};

TMX_Patch :: struct {
    parent_label: string;
    index: s64;
    src: string;
}

tmx_patches :: #run -> [] TMX_Patch {
    tmx_patches: [..] TMX_Patch;
    
    // XXX @TODO(payl): generalize
    tmx_patch_files := file_list("pack/dat/menu.tmx");
    for tmx_patch_files {
        patch := array_add(*tmx_patches);
        patch.parent_label = "menu.tmx";
        success: bool;
        patch.index, success = parse_int(*path_basename(it));
        assert(success);
        patch.src = read_entire_file(it);
    }
    
    return tmx_patches;
};

// #import "DeStruct";