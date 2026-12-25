// @NOTE: standalone
// _____________________
// limbowalker utilities
//

LUTILS_VERSION :: 16;

// ______________
// @@ general
//

KIBIBYTE :: 1 << 10;
MEBIBYTE :: 1 << 20;
GIBIBYTE :: 1 << 30;

is_power_of_two :: (n: $T) -> bool { return (n & (n - 1)) == 0; };

align_up :: (val: $T, alignment: T) -> T {
    assert(is_power_of_two(alignment));
    return (val + alignment - 1) & ~(alignment - 1);
}

align_down :: (val: $T, alignment: T) -> T {
    assert(is_power_of_two(alignment));
    return val & ~(alignment - 1);
}

byteswap :: (val: u32) -> u32 {
    
    return ((val >> 24) & 0x000000FF) |
           ((val >> 8)  & 0x0000FF00) |
           ((val << 8)  & 0x00FF0000) |
           ((val << 24) & 0xFF000000);
}

transmute :: (p: *void, $T: Type) -> T { return p.(*T).*; }

type_from_type_info :: (ti: *Type_Info) -> Type { return transmute(*ti, Type); }

compare :: (x: $T, y: T) -> bool { return !memcmp(*x, *y, size_of(T)); }

key_down :: (key_code: u8) -> bool { return xx GetAsyncKeyState(key_code) & 0x8000; };
key_down :: (key_code: Input.Key_Code) -> bool { return xx (Input.input_button_states[key_code] & .DOWN); };

is_any :: (target: $T, check: .. T) -> bool {
    for check if it == target return true;
    return false;
}

within :: (target: $T, min: T, max: T) -> bool {
    return target >= min && target <= max;
}

/*
============
lassert
Convenience: built-in cast.
============
*/
lassert :: (check: $T, msg: string = "", args: .. Any, loc := #caller_location) {
    LUTILS_LOG_MSGR :: "lassert";
    if !check.(bool) {
        log(" ");
        if msg msgb(.NOTE1, msg, ..args);
        log(" ");
        terminate(loc);
    }
}

terminate :: (loc := #caller_location) {
    logcb(.DOC1, "!! Termination !!\n");
    logcb(.NOTE1, "%:%", loc.fully_pathed_filename, loc.line_number);
    // exit(status);
    assert(false);
}


lstring :: struct {
    count:  s64;
    offset: s64;
}


/*
===============================================================================
larray

Statically-allocated, ordered, heavy-duty replacement for Resizable_Array.
Removal shifts 'virtual indices' to the left.
===============================================================================
*/

larray :: struct (max_capacity: s64, element_type: Type) {
    array:     [max_capacity] element_type;
    free_list: [max_capacity] s64;
    free_count:  s64;
    count:       s64;
}

operator *[] :: (using larr: larray($N, $T), virtual_index: int) -> *T {
    assert(virtual_index < count);
    if !free_count return *array[virtual_index];
    else {
        raw_index := get_raw_index(larr, virtual_index);
        return *array[raw_index];
    }
}

// @Incomplete
for_expansion :: (using larr: *$T/larray, body: Code, flags: For_Flags, iterators: Scope, body_scope: Scope) #expand {
    virtual_index: s64;
    for * element, index: array {
        if free_count for < 0..free_count-1 { if index == free_list[it] continue element; }
        if virtual_index == count break;
        it := element;
        it_index := virtual_index;
        raw_index := index;
        defer virtual_index += 1;
        #scope_bind(iterators)(it, it_index, raw_index);
        #insert,scope(body_scope) body;
    }
}

larray_is_full :: (larr: larray($N, $T)) -> bool { return larr.count >= N; }

larray_add :: (using larr: *larray($N, $T), item_to_append: T) -> raw_index: s64 {
    if larray_is_full(larr) {
        log_err("larray overflow! max capacity: [%]", N);
        terminate();
    }
    
    raw_index: s64;
    if free_count {
        free_count -= 1;
        array[free_list[free_count]] = item_to_append;
        raw_index = free_list[free_count];
    } else {
        array[count] = item_to_append;
        raw_index = count;
    }
    count += 1;
    
    return raw_index;
}

larray_add :: (using larr: *larray($N, $T)) -> *T, raw_index: s64 {
    if larray_is_full(larr) {
        log_err("larray overflow! max capacity: [%]", N);
        terminate();
    }
    
    ptr: *T;
    raw_index: s64;
    if free_count {
        free_count -= 1;
        ptr = *array[free_list[free_count]];
        raw_index = free_list[free_count];
    } else {
        ptr = *array[count];
        raw_index = count;
    }
    count += 1;
    
    return ptr, raw_index;
}

larray_remove_raw :: (using larr: *larray($N, $T), raw_index_to_remove: s64) {    
    array[raw_index_to_remove] = {};
    free_list[free_count] = raw_index_to_remove;
    free_count += 1;
    count -= 1;
}

larray_remove_virtual :: (using larr: *larray($N, $T), virtual_index_to_remove: s64) {
    if !count return;
    if virtual_index_to_remove == count-1 {
        pop(larr); 
        return;
    }

    raw_index_to_remove := get_raw_index(larr, virtual_index_to_remove);
    array[raw_index_to_remove] = {};
    free_list[free_count] = raw_index_to_remove;
    free_count += 1;
    count -= 1;
}

larray_reset :: (using larr: *larray($N, $T)) {
    
    empty: [N] T; // * initialized
    memcpy(array.data, empty.data, array.count * size_of(T));
    count = 0;
    
    memset(free_list.data, 0, N);
    free_count = 0;
};

copy_into_larray :: (using larr: *larray($N, $T), src: [] T) {
    
    memcpy(larr.array.data, src.data, src.count * size_of(T));
    count = 0;
    
    memset(free_list.data, 0, N);
    free_count = 0;
};

// @Incomplete
larray_flat_view :: inline (larr: larray($N, $T)) -> [] T {
    return array_view(larr.array, 0, larr.count);
}

peek :: inline (using larr: larray($N, $T)) -> T { return array[count-1]; }

peek_pointer :: inline (using larr: larray($N, $T)) -> *T { return *array[count-1]; }

pop :: (using larr: *larray($N, $T)) -> T {
    result := array[count-1];
    count -= 1;
    return result;
}


flat_pool_allocator :: (pool: *Flat_Pool) -> Allocator {
    allocator: Allocator;
    allocator.proc = flat_pool_allocator_proc;
    allocator.data = pool;
    return allocator;
}

append_whitespace :: inline (builder: *String_Builder, count: s64) {
    for 0..count-1 append(builder, " ");
}

/*
============
memcpy_eat
Convenience: memcpy() and advance 'cursor' to end of copy region.
============
*/
memcpy_eat :: (pdst: *void, psrc: *void, size: s64) #expand {
    memcpy(pdst, psrc, size);
    `cursor += size;
}

parse_into_struct :: (target_struct: *$struct_type, struct_field: string, value_str: string) -> success: bool {
    
    target_type: Type;
    target_offset: s64;
    ti := struct_type.(*Type_Info_Struct);
    for member: ti.members {
        if member.name == struct_field {
            target_type = (*member.type).(*Type).*;
            target_offset = member.offset_in_bytes;
        }
    }
    
    if !target_type return false;
    
    p := target_struct.(*u8) + target_offset;
    
    // @Incomplete
    if target_type == {
        case string;
          str_val := p.(*string);
          str_val.* = copy_string(value_str); // XXX @HeapAllocation
          return true;
        case float;
          float_val := p.(*float);
          success := scan2(value_str, "%;", float_val);
          // assert(success);
          return true;
        case; return false;
    };
}



/*
===============================================================================
Option

// @NOTE: limitation that inner type size should be u32 or larger
===============================================================================
*/

OPTION_POISON :: 0xDEADBEEF;
Option :: struct (T: Type) {
    #as using value: T;
    #overlay(value) test: u32;
    test = OPTION_POISON;
}

some :: (value: $T) -> Option(T) {
    option: Option(T);
    option.test = 0;
    option.value = value;
    return option;
}

some_pointer :: (value: *$T) -> *Option(T) { return value.(*Option(T)); }

is_none :: (option: Option) -> bool {
    if option.test == OPTION_POISON return true;
    else return false;
}

is_some :: (option: Option) -> bool { return !is_none(option); }

set_to_none :: (option: *Option) {
    ptr := option.(*u64);
    ptr.* = 0xDEADBEEF;
}

// ______________
// @@ math
//

operator ! :: inline (a: Vector2) -> bool { return !a.x && !a.y; };
operator ! :: inline (a: Vector3) -> bool { return !a.x && !a.y && !a.z; };

midpoint :: (a: $T, b: T) -> T { return (a + b)/2; }

twist_extraction :: (rot: Quaternion, axis: Vector3) -> Quaternion {
    assert(is_any(axis, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}));
    
    //
}

// ______________
// @@ windows
//

user32 :: #system_library "user32";
Dwmapi :: #system_library "dwmapi";

WIN32_ERROR_CODE :: enum u32 {
    S_OK           :: 0x00000000;
    E_NOTIMPL      :: 0x80004001;
    E_NOINTERFACE  :: 0x80004002;
    E_POINTER      :: 0x80004003;
    E_ABORT        :: 0x80004004;
    E_FAIL         :: 0x80004005;
    E_ACCESSDENIED :: 0x80070005;
    E_HANDLE       :: 0x80070006;
    E_OUTOFMEMORY  :: 0x8007000E;
    E_INVALIDARG   :: 0x80070057;
    E_UNEXPECTED   :: 0x8000FFFF;
}

COLORREF :: DWORD;

DWMWA_USE_IMMERSIVE_DARK_MODE : u32 : 20;
DWMWA_CAPTION_COLOR : u32 : 35;

CreateIconFromResourceEx :: (presbits: *u8, dwResSize: DWORD, fIcon: BOOL, dwVer: DWORD, cxDesired: s32, cyDesired: s32, Flags: u32) -> HICON #foreign user32;
DwmSetWindowAttribute :: (hwnd: HWND, dwAttribute: DWORD, pvAttribute: *BOOL, cbAttribute: DWORD) -> HRESULT #foreign Dwmapi;

RGB :: (r: u8, g: u8, b: u8) -> COLORREF {
    return ((r | (g.(u32) << 8)) | (b.(u32) << 16)).(COLORREF);
}

window_use_darkmode :: (hwnd: HWND) {
    t := BOOL.TRUE;
    hrcheck(DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, *t, size_of(BOOL)));
}

window_caption_color :: (hwnd: HWND, color: Vector3) {
    colorref := RGB(color.x.(u8), color.y.(u8), color.z.(u8));
    hrcheck(DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, xx *colorref, size_of(DWORD)));
}

/*
==========
hrcheck
Report HRESULT failure.
==========
*/
hrcheck :: (hr: HRESULT, callback: #type (HRESULT, Source_Code_Location) = null, $call := #caller_code, loc := #caller_location) {
    
    if FAILED(hr) {
        
        PROC_NAME :: #run -> string {
            root := compiler_get_nodes(call);
            proc_name := "---";
            if root.kind == {
                case .PROCEDURE_CALL;
                  proc_call  := root.(*Code_Procedure_Call);
                  expression := proc_call.arguments_sorted[0];
                  if expression.kind == .PROCEDURE_CALL {
                      call := expression.(*Code_Procedure_Call);
                      if call.procedure_expression.kind == .IDENT {
                          proc_name = (call.procedure_expression.(*Code_Ident)).name;
                      }
                  }
                case .IDENT;
                  proc_name = (root.(*Code_Ident)).name;
            }
            return proc_name;
        };        
        
        LUTILS_LOG_MSGR :: "hrcheck";
        msg(.NOTE1, "%:%:", loc.fully_pathed_filename, loc.line_number);
        msg_err("% failed!", PROC_NAME);
        hrstr := enum_value_to_name(hr.(WIN32_ERROR_CODE,no_check));
        code := ifx hrstr then hrstr else tprint("0x%", formatInt(hr, base=16));
        msg(.NOTE1, "HRESULT: %\n", code);
        
        callback(hr, loc);
        
        terminate(loc);
    }
}

wide_strlen :: (str: *u16) -> s64 #no_context {
    p := str;
    while p.*  { p += 1; }
    return p - str;
}

//
// stdin/stdout
//

kernel32 :: #system_library "kernel32";

ENABLE_LINE_INPUT : u32 : 0x0002;
ENABLE_ECHO_INPUT : u32 : 0x0004;

stdin, stdout: HANDLE;

ReadConsoleA  :: (
    hConsoleHandle: HANDLE,
    buff : *u8,
    chars_to_read : s32,
    chars_read : *s32,
    lpInputControl := *void
) -> bool #foreign kernel32;

console_input :: () -> string {
    result: string;
    
    MAX_BYTES_TO_READ :: 1024;
    temp: [MAX_BYTES_TO_READ] u8;
    bytes_read: s32;
    
    if !ReadConsoleA(stdin, temp.data, xx temp.count, *bytes_read) return "";
    
    result.data  = alloc(bytes_read);
    result.count = bytes_read;
    memcpy(result.data, temp.data, bytes_read);
    return result;
}

console_getchar :: () {
    result: u8;
    
    mode: DWORD;
    bytes_read: s32;
    GetConsoleMode(stdin, *mode);
    SetConsoleMode(stdin, mode & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT));
    ReadConsoleA(stdin, *result, 1, *bytes_read);
}

console_exit :: () {
    logn();
    logc(.NOTE1, "Press any key to exit ...");
    console_getchar();
}

// ______________
// @@ metaprogram
//

/*
============
note_decomp
@label(foo,bar) -> label, [foo, bar, ...]
============
*/
note_decomp :: (note_text: string) -> label: string, inner: [] string {
    found, label, inner := split_from_left(note_text, "(");
    list: [..] string;
    if !found return label, {};
    inner = trim(inner, "()");
    arg_list := split(inner, ",");
    for arg_list array_add(*list, it);
    return label, list;
}

compiler_wait_for_complete :: () {    
    while true {
        message := compiler_wait_for_message();
        if message.kind == .COMPLETE break;
    }
}

// ______________
// @@ logging
//

LCON_PRINT :: #type (msg: string);

LUTILS_LOG_EATER := (shader: Log_Shade, msg: string) -> consume: bool {
    return false;
};

msg_builders: [32] String_Builder;
next_msg_builder: s64 = 1;

Log_Shade :: enum u8 {
    DEFAULT :: 255;
    ERROR   :: 9;
    OK      :: 143;
    WARN    :: 3;
    NOTE    :: 223;
    NOTE1   :: 145;
    DOC     :: 246;
    DOC1    :: 240;
    BINFO   :: 14;
    BINFO1  :: 12;
    BINFO2  :: 138;
}

submit_log :: (output: string, print_instead := false, use_builder := false) {
    if use_builder {
        if !context.lutils_msg_builder context.lutils_msg_builder = atomic_add(*next_msg_builder, 1);
        print_to_builder(*msg_builders[context.lutils_msg_builder], output);
    } else {
        if print_instead print(output);
        else log(output);
    }
}

msg_flush :: () {
    log(builder_to_string(*msg_builders[context.lutils_msg_builder]));
}

logc :: (shade: Log_Shade, msg: string, args: .. Any, use_builder := false) #expand {
    output := tprint(msg, ..args);
    consumed := LUTILS_LOG_EATER(shade, output);
    output = tprint("\x1b[38;5;%m%\x1b[0m", shade.(u8), output);
    submit_log(output, false, use_builder);
}

logcb :: (shade: Log_Shade, msg: string, args: .. Any, use_builder := false) #expand {
    output := tprint(msg, ..args);
    consumed := LUTILS_LOG_EATER(shade, output);
    output = tprint("\x1b[1;38;5;%m%\x1b[0m", shade.(u8), output);
    submit_log(output, false, use_builder);
}

printc :: (shade: Log_Shade, msg: string, args: .. Any, use_builder := false) -> string #expand {
    output := tprint(msg, ..args);
    consumed := LUTILS_LOG_EATER(shade, output);
    output = tprint("\x1b[38;5;%m%\x1b[0m", shade.(u8), output);
    submit_log(output, true, use_builder);
}

printcb :: (shade: Log_Shade, msg: string, args: .. Any, use_builder := false) -> string #expand {
    output := tprint(msg, ..args);
    consumed := LUTILS_LOG_EATER(shade, output);
    output = tprint("\x1b[1;38;5;%m%\x1b[0m", shade.(u8), output);
    submit_log(output, true, use_builder);
}

log_err :: (msg: string, args: .. Any, use_builder := false) #expand {
    output := tprint(msg, ..args);
    consumed := LUTILS_LOG_EATER(.ERROR, output);
    output = tprint("\x1b[1;38;5;%m[ERROR]\n%\n\x1b[0m", Log_Shade.ERROR.(u8), output);
    submit_log(output, true, use_builder);
}

logn :: () { log(" "); }

/*
==========
msg
Log tagged with outer scope's LUTILS_LOG_MSGR
==========
*/

msg :: (shade: Log_Shade, msg: string, args: .. Any, loc := #caller_location) #expand {
    msgr := #ifx #exists(`LUTILS_LOG_MSGR) then `LUTILS_LOG_MSGR else path_filename(loc.fully_pathed_filename);
    msgrs := split(msgr, " -- ");
    for msgrs {
        printc(.DOC, "[%] ", it, use_builder=true);
    }
    output := tprint(msg, ..args);
    logc(shade, msg, ..args, use_builder=true);
    msg_flush();
}

msgb :: (shade: Log_Shade, msg: string, args: .. Any, loc := #caller_location) #expand {
    msgr := #ifx #exists(`LUTILS_LOG_MSGR) then `LUTILS_LOG_MSGR else path_filename(loc.fully_pathed_filename);
    msgrs := split(msgr, " -- ");
    for msgrs {
        printc(.DOC, "[%] ", it, use_builder=true);
    }
    output := tprint(msg, ..args);
    logcb(shade, msg, ..args, use_builder=true);
    msg_flush();
}

pmsg :: (shade: Log_Shade, msg: string, args: .. Any, loc := #caller_location) #expand {
    msgr := #ifx #exists(`LUTILS_LOG_MSGR) then `LUTILS_LOG_MSGR else path_filename(loc.fully_pathed_filename);
    tag := tprint("[%] ", msgr);
    printc(.DOC, tag);
    output := tprint(msg, ..args);
    printc(shade, output);
}

msg_err :: (msg: string, args: .. Any, loc := #caller_location) #expand {
    msgr := #ifx #exists(`LUTILS_LOG_MSGR) then `LUTILS_LOG_MSGR else path_filename(loc.fully_pathed_filename);
    printc(.DOC, "\n[%] ", msgr);
    output := tprint(msg, ..args);
    LUTILS_LOG_EATER(.ERROR, output);
    output = tprint("\x1b[1;38;5;%m[ERROR]\n\n%\n\n\x1b[0m", Log_Shade.ERROR.(u8), output);
    log(output);
}

// ------------------------------------------------------------
#scope_file

#add_context lutils_msg_builder: s64;

// @TODO: retain direct access, somehow...
get_raw_index :: (larr: larray, virtual_index: s64) -> s64 {
    for larr if it_index == virtual_index return raw_index;
    return -1;
}

#import "Basic";
#import "Compiler";
#import "String";
#import "Reflection";
#import "Windows";
#import "Math";
#import "Flat_Pool";
#import "Thread";
#import "Atomics";
Input :: #import "Input";
