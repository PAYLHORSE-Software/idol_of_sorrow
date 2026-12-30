// ___________________________________
// idol of sorrow: utilities (H)
//

#include "gfx/packet.h"
#include "gfx/texture.h"
#include "map/map.h"
#include "ps2mouse.h"
#include <stdbool.h>

#ifndef KF_SORROW_H
#define KF_SORROW_H

#define SORROW_VERSION 1.0f

#define _STR(X) #X
#define STR(X) _STR(X)

#define TIMER_FREQUENCY 9216000.0f
#define GAME_TICK_SECONDS (1001.0f / 30000.0f)

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define PREVIEW_ROT_DELTA 0.004f

#define DEBUGPRINTF_RESET " \x09"

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 448

#define ANALOG_MIDPOINT 0x80
#define ANALOG_DEADZONE sorrow_options.analog_deadzone

void kprintf(char *fmt, ...);

static inline f32 rsqrt(f32 a, f32 b) {
    f32 result;
    __asm__(
        "rsqrt.s %0, %1, %2"
        : "=f"(result) : "f"(a), "f"(b)
    );
    return result;
}

typedef enum {
    WHITE,
    BLACK,
    BLUE,
    GREEN,
    CYAN,
    RED,
    PURPLE,
    YELLOW,
    WHITE1,
    GRAY,
    GRAY1,
    HELADIN,
    MOONLIGHT,
    EARTH,
    EARTH1,
    SHADOW,
    KF2,
    BLOODSTONE
} Message_Color;

typedef struct {
    f32 walk;
    f32 strafe;
    f32 yaw;
    f32 pitch;
    bool move;
    bool look;
} Analog_Report;
extern Analog_Report analog_report;

//
// @@ timestep
// 

#define PICKUP_ROOT_INTERP 252
#define EFFECT_BASE_ROOT_INTERP 256

// math/camera.h/CameraState
typedef struct __attribute__((aligned(16))) {
    f32 position[4];
    f32 pitch;
    f32 yaw;
    f32 roll;
} Camera_Transform;

typedef struct {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Quaternion;

// model/model.h/ModelPart
typedef struct {
    f32 position[4];
    union {
        Quaternion quaternion;
        f32 packed_euler[4];
    } rotation;
    f32 scale[4];
} Model_Transform;

typedef struct {
    int transform_index;
    ModelInstance* instance;
    ModelPart* part;
} Model_Interp_Entry;

typedef struct {
    
    f32 accumulated_frame_time;
    f32 frame_time;
    f32 frame_alpha;
    
    f32 menu_delta_time;
    f32 menu_frame_scale;
    
    u16 frame_pressed;
    u16 pending_pressed;
    
    Camera_Transform prev_camera;
    Camera_Transform current_camera;
    
    ScrollOffset prev_scroll_offsets[4];
    MapSlotPair prev_map_scroll_copy_pairs[2][16];
    MapSlotPair prev_map_scroll_draw_pairs[2][16];
    
    Vector4 prev_light_colours[LINKED_POINT_COUNT] __attribute__((aligned(16)));
    Vector4 render_light_colours[LINKED_POINT_COUNT] __attribute__((aligned(16)));
    
    f32 model_matrices[128][16] __attribute__((aligned(16)));
    
    u8 debug_game_ticks;
    
} Simulation_State;
extern Simulation_State simul_state;

// 
// @@ options
// 

typedef struct {
    f32 version;
    bool gauge_values;
    bool show_hud;
    bool flicker_filter;
    bool motion_blur;
    bool menu_envmap;
    f32 game_speed;
    bool rs_invert_y;
    f32 turn_gain;
    f32 turn_loss;
    s32 analog_deadzone;
    bool classic_analog;
    bool sticky_ladders;
    bool debug_mode;
    bool circle_cross_swap;
} Sorrow_Options;
extern Sorrow_Options sorrow_options;

typedef struct {
    u8 map_viewer;
    // u8 ds_test;
    bool show_camera_state;
    bool show_timestep;
    bool show_analog_test;
    bool mouse_camera;
    f32 mouse_sensitivity[2];
    bool depth_test;
} Debug_Options;
extern Debug_Options debug_options;

typedef enum {
    BOOL,
    INT,
    F32,
    PRESS
} Sorrow_Option_Type;

typedef struct {
    char* label;
    void* value;
    Sorrow_Option_Type value_type;
    f32 min;
    f32 max;
    f32 step;
} Sorrow_Menu_Entry;
extern const Sorrow_Menu_Entry SORROW_MENU_ENTRIES[];

//
//

extern const u16 SORROW_TITLE0[];
extern const char SORROW_TITLE1[];
extern const char SORROW_VERSIONINFO[];
extern f32 grab_preview_item_pos[4];
extern f32 grab_preview_equip_pos[4];
extern f32 detail_preview_equip_pos[4];
extern f32 grab_preview_alpha;
extern bool fix_herbal_liquid;
extern bool fix_equip_spell;
extern mouse_data mouse_state;
extern bool sorrow_menu_open;
extern int sorrow_menu_selected;

GsPackedWord screen_pos_gpw (s32 x, s32 y);
ScreenSpriteVertex screen_pos_ssv (f32 x, f32 y);
TextureHeader* root_font_header (u8* font_buffer);
void encode_string (u16* dest, const char* src);
void decode_string ();
f32 lerp_float (f32 a, f32 b, f32 t);
f32 lerp_angle (f32 a, f32 b, f32 t);
void lerp_camera_transform ();
void lerp_point_lights ();
f32 lerp_scroll_offset (f32 offset_a, f32 offset_b, f32 alpha, f32 period);
void begin_model_interp ();
void end_model_interp ();
void add_model_interp_entry (ModelInstance *instance, ModelPart *part);
void add_root_interp_entry (int index, ModelInstance *model);
void add_script_interp_entry (ModelInstance *model);
bool build_model_interp_matrix (ModelInstance* model, f32 alpha);
void build_root_interp_matrix (f32 *dest, ModelInstance *model);
void consume_input ();
int pad_chord (u16 mask);
bool read_analog_stick(u8 raw_x, u8 raw_y, f32 *x, f32 *y);
f32 analog_speed (f32 speed, f32 axis, f32 limit, f32 gain, f32 loss);
int mouse_init ();
void mouse_update ();
const char* map_name (u8 map_tag);
void ref_sorrow_menu ();
void ref_gauge_values ();
void ref_analog_test ();
void check_save_sorrow_options ();
void load_sorrow_options (s8 card_slot);

#endif