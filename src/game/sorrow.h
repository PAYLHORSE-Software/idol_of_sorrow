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

#define SORROW_VERSION 0.9f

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
// @@ gs registers
// 
// @NOTE(payl):
// There are static functions in gfx/movie.c that already do this kind of thing,
// strangely used only in that code. Still, I feel like this approach grants more
// clarity at the call site vs. the raw parameters used there and in gsKit headers.
// 

typedef enum {
    IIP_FLAT,
    IIP_GOURAUD,
} GS_PRMODE_IIP;

typedef enum {
    FST_STQ,
    FST_UV,
} GS_PRMODE_FST;

typedef enum {
    CTXT_1,
    CTXT_2,
} GS_PRMODE_CTXT;

typedef struct {
    u32 pad00 : 3;
    u32 iip : 1;  // shading method
    u32 tme : 1;  // texture mapping enabled
    u32 fge : 1;  // fogging enabled
    u32 abe : 1;  // alpha blend enabled
    u32 aa1 : 1;  // anti-aliasing enabled
    u32 fst : 1;  // texcoord spec
    u32 ctxt : 1; // context 1/2
    u32 fix : 1;  // frag control
} GS_PRMODE;

typedef enum {
    ATST_NEVER,
    ATST_ALWAYS,
    ATST_LESS,
    ATST_LEQUAL,
    ATST_EQUAL,
    ATST_GEQUAL,
    ATST_GREATER,
    ATST_NOTEQUAL,
} GS_TEST_ATST;

typedef enum {
    AFAIL_KEEP,
    AFAIL_FB_ONLY,
    AFAIL_ZB_ONLY,
    AFAIL_RGB_ONLY,
} GS_TEST_AFAIL;

typedef enum {
    ZTST_NEVER,
    ZTST_ALWAYS,
    ZTST_GEQUAL,
    ZTST_GREATER,
} GS_TEST_ZTST;

typedef struct  {
    u32 ate : 1;  // alpha test enabled
    u32 atst : 3; // alpha test method
    u32 aref : 8; // alpha reference
    u32 afail: 2; // alpha fail
    u32 date : 1; // dest alpha
    u32 datm : 1; // dest alpha mode
    u32 zte : 1;  // depth test enabled
    u32 ztst : 2; // depth test method
} GS_TEST;

typedef struct  {
    u32 zbp : 9;    // base pointer
    u32 pad09 : 15;
    u32 psm : 4;    // format
    u32 pad28 : 4;
    u32 zmsk : 1;   // mask
    u32 pad33 : 31;
} GS_ZBUF;

// (a - b) * c >> 7 + d
typedef struct  {
    u32 a : 2;
    u32 b : 2;
    u32 c : 2;
    u32 d : 2;
    u32 pad08 : 24;
    u32 fix : 8;
    u32 pad40 : 24;
} GS_ALPHA;


typedef union {
    s64 value;
    GS_PRMODE prmode;
    GS_ZBUF zbuf;
    GS_TEST test;
    GS_ALPHA alpha;
} GSR;

//
// @@ timestep
// 

#define PICKUP_ROOT_INTERP 252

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
    bool motion_blur;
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
f32 lerp_scroll_offset (f32 offset_a, f32 offset_b, f32 alpha, f32 period);
void begin_model_interp ();
void end_model_interp ();
void add_model_interp_entry (ModelInstance *instance, ModelPart *part);
void add_root_interp_entry (int index, ModelInstance *model);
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