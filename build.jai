// #load "ps2_iso.jai";

Commandline_Args :: struct {
    build_kfiv: bool; 
    build_patcher: bool;
    no_gcc_warnings: bool;
} cl: Commandline_Args;

game_files: [] string;
sce_files:  [] string;

#run {
    
    options := get_build_options();
    args := options.compile_time_command_line;
    
    for args if it == {
        
        case "kfiv"; cl.build_kfiv = true;
        case "patcher"; cl.build_patcher = true;
        
        case "no_warnings"; cl.no_gcc_warnings = true;
    }
    
    if !(cl.build_kfiv || cl.build_patcher) {
        set_build_options_dc(.{do_output=false});
        
        logn();
        logc(.NOTE1, "USAGE:");
        logn();
        logc(.NOTE1, "- kfiv    : build King's Field ELF");
        logc(.NOTE1, "- patcher : build sorrow_patcher.exe");
        logn();
        
        return;
    }
    
    if cl.build_kfiv {
        
        set_build_options_dc(.{do_output=false});
        game_files = file_list("src/game", recursive=true);
        sce_files = file_list("src/sce", recursive=true);
        
        make_directory_if_it_does_not_exist("build");
        make_directory_if_it_does_not_exist("build/game");
        make_directory_if_it_does_not_exist("build/sce");
        make_directory_if_it_does_not_exist("build/asm");
        make_directory_if_it_does_not_exist("bin");
        
        num_lanes := get_number_of_processors();
        
        wavefront: Wavefront;
        threads := wavefront_init(*wavefront, compilation_lane, num_lanes, "ee-gcc compile");
        
        logn();
        msg(.NOTE1, "compiling kfiv...");
        logn();
        
        for * threads thread_start(it);
        wavefront_stop(*wavefront, threads);
        
        logn();
        msg(.NOTE1, "final link...");
        logn();
        
        result := run_command(.. EE_LD_ARGS0, print_captured_output=true);
        if result.exit_code exit(result.exit_code);
        result = run_command(.. EE_LD_ARGS1, print_captured_output=true);
        if result.exit_code exit(result.exit_code);
        result = run_command(.. EE_STRIP_ARGS, print_captured_output=true);
        if result.exit_code exit(result.exit_code);
    }
    
    if cl.build_patcher {
        
        msg(.NOTE1, " ");
        msg(.NOTE1, "compiling sorrow_patcher...");
        logn();
        
        set_build_options_dc(.{do_output=false});
        w := compiler_create_workspace();
        using options;
        
        output_path = "bin";
        output_executable_name = "sorrow_patcher";
        
        set_optimization(*options, .VERY_OPTIMIZED, false);
        set_build_options(options, w);
        
        compiler_begin_intercept(w);
        
        add_build_file("code/patcher.jai", w);
        
        compiler_wait_for_complete();
        compiler_end_intercept(w);
        
        icon := read_entire_file("res/idol.ico");
        set_icon_by_data("bin/sorrow_patcher.exe", icon);
    }
}

compilation_lane :: (thread: *Thread) -> s64 {
    
    start, end := lane_range(game_files.count);
    for index: start..end {
        path := game_files[index];
        
        if path_extension(path) != "c" continue;
        output_path := tprint("build/game/%.o", path_basename(path));
        logc(.DOC1, output_path);
        
        command_args := EE_GCC_ARGS;
        command_args[command_args.count-4] = path;
        command_args[command_args.count-3] = "-o";
        command_args[command_args.count-2] = output_path;
        if cl.no_gcc_warnings command_args[command_args.count-1] = "-w";
        
        result, output_str, error_str := run_command(.. command_args, capture_and_return_output=true);
        
        if contains(error_str, "warning:") {
            logc(.WARN, error_str);
        } else if error_str {
            logc(.NOTE1, error_str);
        }
        
        if result.exit_code {
            msg(.ERROR, "! ee-gcc errors !");
            logc(.ERROR, error_str);
            exit(result.exit_code);
        }
    }
    
    start, end = lane_range(sce_files.count);
    for index: start..end {
        path := sce_files[index];
        
        if path_extension(path) != "c" continue;
        
        output_path := tprint("build/sce/%.o", path_basename(path));
        logc(.DOC1, output_path);
        
        command_args := EE_GCC_ARGS;
        command_args[command_args.count-4] = path;
        command_args[command_args.count-3] = "-o";
        command_args[command_args.count-2] = output_path;
        if cl.no_gcc_warnings command_args[command_args.count-1] = "-w";
        
        result, output_str, error_str := run_command(.. command_args, capture_and_return_output=true);
        
        if contains(error_str, "warning:") {
            logc(.WARN, error_str);
        } else if error_str {
            logc(.NOTE1, error_str);
        }
        
        if result.exit_code {
            msg(.ERROR, "! ee-gcc errors !");
            logc(.ERROR, error_str);
            exit(result.exit_code);
        }
    }
    
    lane_sync();
    
    start, end = lane_range(sce_files.count);
    for index: start..end+1 {
        path: string;
        if index == end+1 {
            if lane_leader() path = "src/game/sorrow_math.s";
            else return 0;
        } else {
            path = sce_files[index];
        }
        
        if path_extension(path) != "s" continue;
        output_path := tprint("build/asm/%.o", path_basename(path));
        logc(.DOC1, output_path);
        
        command_args := EE_GCC_ARGS;
        command_args[command_args.count-4] = "-o";
        command_args[command_args.count-3] = output_path;
        command_args[command_args.count-2] = path;
        if cl.no_gcc_warnings command_args[command_args.count-1] = "-w";
        
        result, output_str, error_str := run_command(.. command_args, capture_and_return_output=true);
        
        if contains(error_str, "warning:") {
            logc(.WARN, error_str);
        } else if error_str {
            logc(.NOTE1, error_str);
        }
        
        if result.exit_code {
            msg(.ERROR, "! ee-gcc errors !");
            logc(.ERROR, error_str);
            exit(result.exit_code);
        }
    }
    
    return 0;
}

// _____________________
// @@ ee-gcc args
//

EE_GCC_ARGS :: string.[
    "wsl",
    "ee-gcc",
    "-O2",
    "-Iinclude",
    "-Isrc/game",
    "-Isrc/sce",
    "-Isrc/sce/libkernl",
    "-Isrc/sce/libmpeg",
    "-Isrc/sce/libcdvd",
    "-Isrc/sce/libvu0",
    "-Isrc/sce/libgraph",
    "-Isrc/sce/libdev",
    "-Isrc/sce/libmc",
    "-Isrc/sce/libsdr",
    "-Isrc/sce/libgcc",
    "-Isrc/sce/libdma",
    "-Isrc/sce/libpad",
    "-Isrc/sce/libm",
    "-Isrc/sce/libipu",
    "-Isrc/sce/libc",
    "-c",
    "",
    "",
    "",
    ""
];

EE_LD_ARGS0 :: string.[
    "wsl",
    "-e",
    "bash",
    "-c",
    "ee-ld -r -o build/kfiv.o $(find build -name '*.o' ! -path 'build/kfiv.o')",
];

EE_LD_ARGS1 :: string.[
    "wsl",
    "ee-ld",
    "-T",
    "src/kfiv.relaxed.ld",
    "-Map",
    "build/kfiv.map",
    "-o",
    "build/kfiv.elf",
    "build/kfiv.o"
];

EE_STRIP_ARGS :: string.[
    "wsl",
    "ee-strip",
    "--strip-all",
    "-o",
    "build/SLUS_203.18",
    "build/kfiv.elf"
];

LUTILS_LOG_MSGR :: "build";

#import "Basic";
#import "Compiler";
#import "File";
#import "File_Utilities";
#import "Process";
#import "String";
#import "System";
#import "Thread";
#import "Windows_Resources";

#import "jai-wavefront";
#import "ld3d/lutils";
#import "Bitfields";