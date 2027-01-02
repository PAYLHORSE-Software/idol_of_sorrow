// ___________________________________
// idol of sorrow: iso patcher
//

#load "ps2_iso.jai";
#load "kfiv.jai";
#load "fs.jai";

DEFAULT_OUTPUT :: "kfiv_sorrow.iso";

Commandline_Args :: struct {
    output_path := DEFAULT_OUTPUT;
    list: bool;
    dump_target: string;
    unpack: bool;
} cl: Commandline_Args;

main :: () {
    
    stdin = GetStdHandle(STD_INPUT_HANDLE);
    
    adj_files := file_list(".");
    
    iso_file: string;
    basename: string;
    for adj_files {
        if path_extension(it) == "iso" {
            
            basename = path_basename(it);
            if contains(DEFAULT_OUTPUT, basename) continue;
            
            if iso_file {
                logn();
                msg(.ERROR, "multiple .iso files in directory!");
                console_exit();
                exit(1);
            }
            
            iso_file = read_entire_file(it);
        }
    }
    
    if !iso_file {
        logn();
        msg(.ERROR, "King's Field IV (US) .iso not found!");
        console_exit();
        exit(1);
    }
    
    logn();
    msg(.OK, "found: %", basename);
    msg(.NOTE1, "patching iso...", basename);
    logn();
    
    args := get_command_line_arguments();
    for args {
        if it == "-output" {
            cl.output_path = args[it_index+1];
        }
        if it == "-list" {
            cl.list = true;
        }
        if it == "-dump" {
            cl.dump_target = args[it_index+1];
        }
        if it == "-unpack" {
            cl.unpack = true;
        }
    }
    
    image := parse_ps2_iso(iso_file);
    
    if (cl.list || cl.dump_target || cl.unpack) {
        console_exit();
        logn();
        return;
    }
    
    lassert(sorrow_elf.count);
    max_elf_size := align_up(image.elf.count, SECTOR_SIZE);
    assert(sorrow_elf.count <= max_elf_size, tprint("oversized elf! % vs %", sorrow_elf.count, max_elf_size));
    footer: [] u8;
    footer.data = image.elf.data + sorrow_elf.count;
    footer.count = max_elf_size - sorrow_elf.count;
    memcpy(image.elf.data, sorrow_elf.data, sorrow_elf.count);
    msg(.NOTE1, "+ %", "SLUS_203.18");
    memset(footer.data, 0, footer.count);
    
    if file_exists("kf4op.pss") {
        undub_op := read_entire_file("kf4op.pss");
        memcpy(image.op_pss.data, undub_op.data, undub_op.count);
        msg(.NOTE1, "+ kf4op.pss");
    }
    
    logn();
    
    new_iso := NewArray(iso_file.count + image.append_size, u8);
    memcpy(new_iso.data, iso_file.data, iso_file.count);
    start := new_iso.data + iso_file.count;
    for irx_list {
        dest := start + it.offset;
        memcpy(dest, it.src.data, it.src.count);
    }
    
    success := write_entire_file(cl.output_path, new_iso.data, new_iso.count);
    assert(success);
    msg(.DEFAULT, "OK! wrote \"%\"", cl.output_path);
    console_exit();
    logn();
}

LUTILS_LOG_MSGR :: "sorrow_patcher";

sorrow_elf :: #run add_global_data(read_entire_file("build/SLUS_203.18").([] u8), .READ_ONLY);

ps2kbd_irx :: #run add_global_data(read_entire_file("pack/iop/ps2kbd.irx").([] u8), .READ_ONLY);
ps2mouse_irx :: #run add_global_data(read_entire_file("pack/iop/ps2mouse.irx").([] u8), .READ_ONLY);
usbd_irx :: #run add_global_data(read_entire_file("pack/iop/usbd.irx").([] u8), .READ_ONLY);


#import "Basic";
#import "Math";
#import "Compiler";
#import "File";
#import "File_Utilities";
#import "Process";
#import "String";
#import "System";
#import "Thread";
#import "Windows";
#import "Windows_Resources";

#import "jai-wavefront";
#import "ld3d/lutils";
#import "Bitfields";