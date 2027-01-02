// ___________________________________
// idol of sorrow: utilities
//

#include "sorrow.h"
#include "common.h"
#include <sifrpc.h>
#include <string.h>
#include <stdio.h>
#include "input/pad.h"
#include "debug/debug.h"
#include "ui/message.h"
#include "ui/trade.h"
#include "ui/menu_draw.h"
#include "player/player.h"
#include "player/held_weapon.h"
#include "entity/entity_math.h"
#include "map/map.h"
#include "save/mc.h"
#include "math/angle.h"
#include "model/linked_point.h"

const u16  SORROW_TITLE0[] = {0x00F1, 0x039B, 0x0089, 0x0063, 0x016A, 0x00F2, 0xFFFF};
const char SORROW_TITLE1[] = "IDOL OF SORROW";
const char SORROW_VERSIONINFO[5] = "v " STR(SORROW_VERSION);

// 
// @@ ui/menu
// 

// { 3.0f, -20.0f, 195.0f, 0.0f };
f32 grab_preview_item_pos[4] __attribute__((aligned(16))) = {1.0f, -12.0f, 160.0f, 0.0f};

// { 0.0f, 2.0f, 195.0f, 0.0f };
f32 grab_preview_equip_pos[4] __attribute__((aligned(16))) = { 2.0f, 8.0f, 160.0f, 0.0f};

// @NOTE(payl): projection center moved instead, to avoid distortion! :EquipPreview
f32 detail_preview_equip_pos[4] __attribute__((aligned(16))) = { 0.0f, 0.0f, 235.0f, 0.0f };

f32 grab_preview_alpha = 0;

// XXX
bool fix_herbal_liquid = false;
bool fix_equip_spell = false;

GsPackedWord screen_pos_gpw (s32 x, s32 y) {
    GsPackedWord word;
    word.raw = 0;
    word.f.lo16 = 0x6C00 + (x << 4);
    word.f.mid16 = 0x7900 + (y << 4);
    word.f.mid24 = 0xFFFFFF;
    return word;
}

ScreenSpriteVertex screen_pos_ssv (f32 x, f32 y) {
    ScreenSpriteVertex vertex = {0};
    vertex.x = 0x6C00 + (int)(x * 16.0f);
    vertex.y = 0x7200 + (int)(y * 16.0f);
    return vertex;
}

void lerp_rgb (u8* dest, u8* src_a, u8* src_b, f32 t) {
    int index;
    for (index = 0; index < 3; index++) {
        dest[index] = (u8)(src_a[index] + (src_b[index] - src_a[index]) * t + 0.5);
    }
}

void lerp_rgba (u8* dest, u8* src_a, u8* src_b, f32 t) {
    int index;
    for (index = 0; index < 4; index++) {
        dest[index] = (u8)(src_a[index] + (src_b[index] - src_a[index]) * t + 0.5);
    }
}

// use ./font.tmr in place of menu/font.tmr
TextureHeader* root_font_header (u8* font_buffer) {
    TextureHeader* header = (TextureHeader*)(font_buffer + 0x90);
    u64 *trailer;
    
    memset(header, 0, sizeof(TextureHeader));
    header->data_offset = 0x200B0;
    header->image_size = 0x20000;
    header->pad08[0] = 1;
    header->second_clut_offset = 0x20070;
    header->tex0 = 0x8007FC0665423B40ULL;
    header->unk18 = 0x260;
    memcpy(header->image + 0x20000, font_buffer + 0x20120, 0x40);
    trailer = (u64 *)(header->image + 0x20040);
    trailer[0] = 0x8007FC2665423B40ULL;
    trailer[1] = 0;
    memcpy(header->image + 0x20050, font_buffer + 0x201D0, 0x40);
    
    return header;
}

static void draw_analog_stick (int x, int y, int radius, u8 raw_x, u8 raw_y) {
    ScreenSprite bg;
    u8 add_rgba[3][4];
    ScreenSprite dot;
    f32 dx = ((int)raw_x - ANALOG_MIDPOINT) / (f32)ANALOG_MIDPOINT;
    f32 dy = ((int)raw_y - ANALOG_MIDPOINT) / (f32)ANALOG_MIDPOINT;
    f32 deadzone = (f32)ANALOG_DEADZONE / ANALOG_MIDPOINT;
    f32 report_x = x + dx * radius;
    f32 report_y = y + dy * radius * SCREEN_ASPECT_CORRECTION;
    f32 stick_x, stick_y;
    
    // XXX @TODO(payl): maybe message/text_colors should just be u8...
    TextColor* limit_color = (TextColor*)Message_GetColor(HELADIN);
    TextColor* deadzone_color = (TextColor*)Message_GetColor(BLOODSTONE);
    TextColor* raw_color = (TextColor*)Message_GetColor(EARTH);
    TextColor* stick_color = (TextColor*)Message_GetColor(MOONLIGHT);
    
    read_analog_stick(raw_x, raw_y, &stick_x, &stick_y);
    stick_x = x + stick_x * radius;
    stick_y = y + stick_y * radius * SCREEN_ASPECT_CORRECTION;
    
    bg.vertex[0] = screen_pos_ssv(x - radius, y - radius * SCREEN_ASPECT_CORRECTION);
    bg.vertex[1] = screen_pos_ssv(x + radius, y + radius * SCREEN_ASPECT_CORRECTION);
    
    bg.rgba[0] = 0x02;
    bg.rgba[1] = 0x02;
    bg.rgba[2] = 0x02;
    bg.rgba[3] = 0x72;
    add_rgba[0][3] = 0x74;
    add_rgba[1][3] = 0x70;
    add_rgba[2][3] = 0x66;
    memcpy(add_rgba[0], &bg.rgba, 3);
    memcpy(add_rgba[1], &bg.rgba, 3);
    memcpy(add_rgba[2], &bg.rgba, 3);
    
    GsDraw_QueueBlendSprite(&bg, add_rgba);
    
    gs_queue_square(
        x, y, radius,
        (ColorBytes){
            limit_color->red,
            limit_color->green,
            limit_color->blue,
            limit_color->alpha,
        }
    );
    
    gs_queue_circle(
        x, y, radius,
        (ColorBytes){
            limit_color->red,
            limit_color->green,
            limit_color->blue,
            limit_color->alpha,
        }
    );
    
    gs_queue_circle(
        x, y, radius * deadzone,
        (ColorBytes){
            deadzone_color->red,
            deadzone_color->green,
            deadzone_color->blue,
            deadzone_color->alpha,
        }
    );
    
    dot.prim = 0x06;
    
    dot.rgba[0] = (u8)raw_color->red - 0x20;
    dot.rgba[1] = (u8)raw_color->green - 0x20;
    dot.rgba[2] = (u8)raw_color->blue - 0x20;
    dot.rgba[3] = 0x40;
    dot.vertex[0] = screen_pos_ssv(report_x - 2.5f, report_y - 2.5f);
    dot.vertex[1] = screen_pos_ssv(report_x + 2.5f, report_y + 2.5f);
    GsDraw_QueueFlatSprite(&dot);
    
    dot.rgba[0] = stick_color->red;
    dot.rgba[1] = stick_color->green;
    dot.rgba[2] = stick_color->blue;
    dot.rgba[3] = 0x70;
    dot.vertex[0] = screen_pos_ssv(stick_x - 2.5f, stick_y - 2.5f);
    dot.vertex[1] = screen_pos_ssv(stick_x + 2.5f, stick_y + 2.5f);
    GsDraw_QueueFlatSprite(&dot);
}

void ref_analog_test () {
    PadReport* report = Pad_GetReport(0, 0);
    
    Packet_BeginGsRegisters();
    Packet_AddGsRegister(GS_REG_PRMODECONT, 1);
    Packet_AddGsRegister(GS_REG_ALPHA_1, ((GSR){.alpha = {.b=1, .c=0, .d=1}}).value); // 0x44
    Packet_AddGsRegister(GS_REG_TEST_1, 0x3000D);
    Packet_EndGsRegisters();
    
    draw_analog_stick(
        128, 340, 48,
        report->left_stick_x,
        report->left_stick_y
    );
    
    draw_analog_stick(
        248, 340, 48,
        report->right_stick_x,
        report->right_stick_y
    );
    
    // if (pad_state.pressed & PAD_CANCEL()) {
    //     debug_options.ds_test = false;
    //     sorrow_menu_selected = 1;
    // }
    
    // consume_input();
}

// 
// @@ string encoding
// 

void encode_string (u16* dest, const char* src) {
    
    while (*src) {
        u8 c = (u8)*src;
        src += 1;
        if (c == '\n') {
            *dest = 0x8000;
            dest += 1;
        } else if (c >= 0x20 && c <= 0x7E) {
            *dest = 0x0800 | (c - 0x20);
            dest += 1;
        } else {
            *dest = 0x081F; // '?'
            dest += 1;
        }
    }
    
    *dest = 0xFFFF;
}

void decode_string () {
    
    //
}

// 
// @@ timestep
// 

// sorrow_math.s
void hs_align (Quaternion* quat, Quaternion* prev);
void euler_to_quat (Model_Transform* batch);
void lerp_model_matrix (f32* dest, Model_Transform* prev, Model_Transform* curr, f32 t);

Simulation_State simul_state;

f32 lerp_float(f32 a, f32 b, f32 t) {
    return a + (b - a) * t;
}

inline void lerp_vector4 (void* dest, void* src_a, void* src_b, float ratio) {
    __asm__ volatile(
        "mfc1 $2, %3\n"
        "qmtc2.ni $2, $vf3\n"
        "vsubx.w $vf4, $vf0, $vf3x\n"
        "lqc2 $vf1, 0x0(%1)\n"
        "lqc2 $vf2, 0x0(%2)\n"
        "vmulax.xyzw ACC, $vf2, $vf3x\n"
        "vmaddw.xyzw $vf1, $vf1, $vf4w\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "sqc2 $vf1, 0x0(%0)\n"
        : : "r"(dest), "r"(src_a), "r"(src_b), "f"(ratio) : "$2");
}

f32 lerp_angle (f32 a, f32 b, f32 t) {
    return Angle_Wrap(a + Angle_Wrap(b - a) * t);
}

void lerp_camera_transform () {
    Camera_Transform* target = &camera_state.position;
    
    EntityMath_LerpVector(
        target->position,
        simul_state.prev_camera.position,
        simul_state.current_camera.position,
        simul_state.frame_alpha
    );
    
    target->yaw = lerp_angle(
        simul_state.prev_camera.yaw, 
        simul_state.current_camera.yaw, 
        simul_state.frame_alpha
    );
    
    target->pitch = lerp_angle(
        simul_state.prev_camera.pitch, 
        simul_state.current_camera.pitch, 
        simul_state.frame_alpha
    );
    
    target->roll = lerp_angle(
        simul_state.prev_camera.roll, 
        simul_state.current_camera.roll, 
        simul_state.frame_alpha
    );
}

void lerp_point_lights () {
    LinkedPoint* node;
    int index;
    int handle;
    
    for (index = 0; index < 2; index++) {
        for (node = linked_point_heads[index]; node; node = node->next) {
            handle = node->handle;
            EntityMath_LerpVector(
                &simul_state.render_light_colours[handle],
                &simul_state.prev_light_colours[handle],
                &node->target,
                simul_state.frame_alpha
            );
            simul_state.render_light_colours[handle].w = 1.0f;
        }
    }
}

f32 lerp_scroll_offset (f32 offset_a, f32 offset_b, f32 alpha, f32 period) {
    f32 delta = offset_b - offset_a;
    f32 result;

    if (delta > period * 0.5) {
        delta -= period;
    } else if (delta < -period * 0.5) {
        delta += period;
    }
    
    result = offset_a + delta * alpha;
    
    if (result < 0) {
        result += period;
    } else if (result >= period) {
        result -= period;
    }
    
    return result;
}


#define MODEL_HASH_BITS 10
#define MODEL_HASH_COUNT (1 << MODEL_HASH_BITS)
#define MAX_MODEL_INTERP_ENTRIES MODEL_HASH_COUNT

#define ROOT_HASH_BITS 9
#define ROOT_HASH_COUNT (1 << ROOT_HASH_BITS)
#define MAX_ROOT_INTERP_ENTRIES EFFECT_BASE_ROOT_INTERP + EFFECT_COUNT

static int interp_table_index;
static bool model_interp_enabled;

static Model_Interp_Entry model_interp_table [2][MAX_MODEL_INTERP_ENTRIES] __attribute__((aligned(64)));
static Model_Transform model_transforms [2][MAX_MODEL_INTERP_ENTRIES] __attribute__((aligned(64)));
static int model_transform_cursor;

// @NOTE(payl): effect & script are directly indexed, hence MAX_ROOT_INTERP_ENTRIES vs. ROOT_HASH_COUNT
static Model_Transform root_transforms[2][MAX_ROOT_INTERP_ENTRIES] __attribute__((aligned(64)));
static ModelInstance* root_models[2][MAX_ROOT_INTERP_ENTRIES];
static u16 root_hash[ROOT_HASH_COUNT];

static int script_interp_index;

#define KNUTH_GOLDEN_RATIO_32 2654435769U
static inline u32 knuth_hash (void* target, u32 hash_bits) {
    u32 address = (u32)target;
    return ((address >> 4) * KNUTH_GOLDEN_RATIO_32) >> (32 - hash_bits);
}

void model_interp_begin () {
    LinkedPoint *node;
    int lp_index;
    
    interp_table_index ^= 1;
    memset(model_interp_table[interp_table_index], 0, sizeof(model_interp_table[0]));
    model_transform_cursor = 0;
    memset(root_models[interp_table_index], 0, sizeof(root_models[0]));
    memset(root_hash, 0, sizeof(root_hash));
    model_interp_enabled = true;
    
    script_interp_index = PICKUP_ROOT_INTERP + 1;
    
    // point lights @Cleanup
    for (lp_index = 0; lp_index < 2; lp_index++) {
        for (node = linked_point_heads[lp_index]; node; node = node->next) {
            simul_state.prev_light_colours[node->handle] = node->target;
        }
    }
}

static void root_interp_end (void);

void model_interp_end () {
    int index;
    Model_Transform* transforms;
    Model_Transform* prev_transforms;
    Model_Interp_Entry* entry;
    Model_Interp_Entry* prev_entry;
    
    model_interp_enabled = false;
    transforms = model_transforms[interp_table_index];
    prev_transforms = model_transforms[interp_table_index ^ 1];
    
    // batch convert euler to quat, in place
    for (index = 0; index < model_transform_cursor; index += 4) {
        euler_to_quat(&transforms[index]);
    }
    
    // hemisphere align
    for (index = 0; index < MAX_MODEL_INTERP_ENTRIES; index++) {
        entry = &model_interp_table[interp_table_index][index];
        if (!entry->part) continue;

        prev_entry = find_model_interp_entry(
            model_interp_table[interp_table_index ^ 1],
            entry->part
        );
        
        if (!prev_entry || prev_entry->part != entry->part) continue;
        if (prev_entry->instance != entry->instance) continue;
        
        hs_align(
            &transforms[entry->transform_index].rotation.quaternion,
            &prev_transforms[prev_entry->transform_index].rotation.quaternion
        );
    }
    
    root_interp_end();
}

static void root_interp_end (void) {
    int table_index = interp_table_index;
    int prev_table_index = table_index ^ 1;
    int i;
    int j;
    Quaternion* quat;
    f32 temp;

    for (i = 0; i < MAX_ROOT_INTERP_ENTRIES; i += 4) {
        
        if (!root_models[table_index][i] &&
            !root_models[table_index][i + 1] &&
            !root_models[table_index][i + 2] &&
            !root_models[table_index][i + 3]) {
            continue;
        }
        
        euler_to_quat(&root_transforms[table_index][i]);
        
        for (j = i; j < i + 4; j++) {
            
            if (!root_models[table_index][j]) continue;
            
            quat = &root_transforms[table_index][j].rotation.quaternion;
            temp = quat->x;
            quat->x = quat->z;
            quat->y = -quat->y;
            quat->z = temp;
            
            if (root_models[prev_table_index][j] == root_models[table_index][j]) {
                hs_align(quat, &root_transforms[prev_table_index][j].rotation.quaternion);
            }
        }
    }
}

Model_Transform* get_model_transform (int target_index, ModelInstance* instance, ModelPart* part) {
    Model_Interp_Entry* entry;
    entry = find_model_interp_entry(model_interp_table[target_index], part);
    if (!entry || entry->part != part ||
        entry->instance != instance) {
        return NULL;
    }
    return &model_transforms[target_index][entry->transform_index];
}

static Model_Interp_Entry* find_model_interp_entry (Model_Interp_Entry* table, ModelPart* part) {
    u32 slot = knuth_hash(part, MODEL_HASH_BITS);
    u32 start = slot;
    do {
        if (!table[slot].part || (table[slot].part == part)) return &table[slot];
        slot = (slot + 1) & (MAX_MODEL_INTERP_ENTRIES-1);
    } while (slot != start);
    return NULL;
}

static u16* find_root_interp_entry (ModelInstance* model) {
    u32 slot = knuth_hash(model, ROOT_HASH_BITS);
    u32 start = slot;
    do {
        if (!root_hash[slot] || (root_models[interp_table_index][root_hash[slot]-1] == model)) {
            return &root_hash[slot];
        }
        slot = (slot + 1) & (ROOT_HASH_COUNT-1);
    } while (slot != start);
    return NULL;
}

bool player_weapon_ready () {
    if (player_state.item_action_step == PLAYER_ITEM_ACTION_SWING) {
        return MODEL_CHANNEL(&held_item_model)->frame_fixed != 0;
    } else return 1;
}

void add_model_interp_entry (ModelInstance* instance, ModelPart* part) {
    Model_Interp_Entry* entry;
    Model_Transform* transform;
    int rot_base;
    int rot_lane;
    
    if (!model_interp_enabled) return;
    
    // * held weapon fix
    if (instance == &held_item_model && !player_weapon_ready()) return;
    
    entry = find_model_interp_entry(model_interp_table[interp_table_index], part);
    if (entry == NULL) return;
    if (!entry->part) {
        if (model_transform_cursor >= MAX_MODEL_INTERP_ENTRIES) return;
        entry->part = part;
        entry->transform_index = model_transform_cursor;
        model_transform_cursor += 1;
    }
    entry->instance = instance;
    
    transform = &model_transforms[interp_table_index][entry->transform_index];
    memcpy(transform->position, part->position, 16);
    
    // x0 x1 x2 x3
    // y0 y1 y2 y3
    // z0 z1 z2 z3
    
    rot_base = entry->transform_index & ~3;
    rot_lane = entry->transform_index & 3;
    
    model_transforms[interp_table_index][rot_base].rotation.packed_euler[rot_lane] = part->rotation_x;
    model_transforms[interp_table_index][rot_base + 1].rotation.packed_euler[rot_lane] = part->rotation_y;
    model_transforms[interp_table_index][rot_base + 2].rotation.packed_euler[rot_lane] = part->rotation_z;
    
    memcpy(transform->scale, part->scale, 12);
}

void add_root_interp_entry (int index, ModelInstance *model) {
    Model_Transform* transform;
    Model_Transform* batch;
    int lane;
    u16* entry;
    
    if (!model_interp_enabled) return;
    if ((u32)index >= MAX_ROOT_INTERP_ENTRIES) return;
    
    root_models[interp_table_index][index] = model;
    
    if (index < EFFECT_BASE_ROOT_INTERP) {
        entry = find_root_interp_entry(model);
        if (entry && !*entry) *entry = index + 1;
    }
    
    transform = &root_transforms[interp_table_index][index];
    
    memcpy(transform->position, &model->position, 16);
    memcpy(transform->scale, &model->scale_x, 12);
    
    batch = &root_transforms[interp_table_index][index & ~3];
    lane = index & 3;
    
    // @NOTE(payl):
    // zyx here, vs xyz for model interp...
    // Ideally this shouldn't have to be a whole other thing.
    
    batch[0].rotation.packed_euler[lane] = model->rotation.z;
    batch[1].rotation.packed_euler[lane] = -model->rotation.y;
    batch[2].rotation.packed_euler[lane] = model->rotation.x;
}

// @NOTE(payl): 253, 254, 255 - should be enough?
void add_script_interp_entry (ModelInstance* model) {
    if (script_interp_index == EFFECT_BASE_ROOT_INTERP) return;
    add_root_interp_entry(script_interp_index, model);
    script_interp_index += 1;
}

bool build_model_interp_matrix (ModelInstance* model, f32 alpha) {
    Model_Transform* transform;
    Model_Transform* prev_transform;
    ModelPart* part;
    ModelPart* child;
    int i;
    int j;
    
    if (model->part_count > 128) return false;
    
    for (i = 0; i < model->part_count; i++) {
        
        part = &model->parts[i];
        
        transform = get_model_transform(interp_table_index, model, part);
        prev_transform = get_model_transform(interp_table_index ^ 1, model, part);
        
        if (!transform) return false;
        if (!prev_transform) prev_transform = transform;
        
        lerp_model_matrix(simul_state.model_matrices[i], prev_transform, transform, alpha);
    }
    
    for (i = 0; i < model->part_count; i++) {
        
        child = model->parts[i].child;

        while (child) {
            j = child - model->parts;
            if (j < 0 || j >= model->part_count) return false;
            Matrix_Multiply(
                simul_state.model_matrices[j],
                simul_state.model_matrices[i],
                simul_state.model_matrices[j]
            );
            child = child->sibling;
        }
    }
    
    return true;
}

void build_root_interp_matrix (f32* dest, ModelInstance* model) {
    int table_index = interp_table_index;
    int prev_table_index = table_index ^ 1;
    u16* entry = find_root_interp_entry(model);
    int index = entry ? (*entry - 1) : -1;
    
    if ((index != -1) && (root_models[prev_table_index][index] == model)) {
        lerp_model_matrix(
            dest,
            &root_transforms[prev_table_index][index],
            &root_transforms[table_index][index],
            simul_state.frame_alpha
        );
    } else {
        sceVu0CopyMatrix(dest, model->model_matrix);
    }
}

bool build_effect_interp_matrix(f32* dest, ModelInstance* model, int effect_index) {
    int table_index = interp_table_index;
    int prev_table_index = table_index ^ 1;
    
    if (root_models[table_index][effect_index] != model) return false;
    if (root_models[prev_table_index][effect_index] != model) return false;
    
    lerp_model_matrix(
        dest,
        &root_transforms[prev_table_index][effect_index],
        &root_transforms[table_index][effect_index],
        simul_state.frame_alpha
    );
    
    return true;
}

void offset_root_interp (f32* offset) {
    int prev_index = interp_table_index ^ 1;
    int index;
    
    for (index = 0; index < EFFECT_BASE_ROOT_INTERP; index++) {
        if (root_models[prev_index][index]) {
            Vector_Add(
                root_transforms[prev_index][index].position,
                root_transforms[prev_index][index].position,
                offset
            );
        }
    }
}

// 
// @@ input
// 

void consume_input () {
    pad_state.pressed = 0;
    pad_state.move_buttons = 0;
    pad_state.look_buttons = 0;
    simul_state.frame_pressed = 0;
    simul_state.pending_pressed = 0;
}

int pad_chord (u16 mask) {
    return (pad_state.held & mask) == mask && (pad_state.pressed & mask);
}

// 
// @@ analog input
// 

Analog_Report analog_report;

bool read_analog_stick(u8 raw_x, u8 raw_y, f32 *output_x, f32 *output_y) {
    f32 dx = (int)raw_x - ANALOG_MIDPOINT;
    f32 dy = (int)raw_y - ANALOG_MIDPOINT;
    f32 magnitude = dx * dx + dy * dy;
    f32 scale;
    
    if (magnitude <= ANALOG_DEADZONE * ANALOG_DEADZONE) {
        *output_x = 0.0f;
        *output_y = 0.0f;
        return false;
    }
    
    magnitude = sqrtf(magnitude);
    scale = (magnitude - ANALOG_DEADZONE) / (ANALOG_MIDPOINT - ANALOG_DEADZONE);
    scale = MIN(scale, 1);
    scale /= magnitude;
    
    *output_x = dx * scale;
    *output_y = dy * scale;
    
    return true;
}

f32 analog_speed (f32 speed, f32 axis, f32 limit, f32 gain, f32 loss) {
    f32 target = axis * limit;
    f32 next;
    
    if (speed < target) {
        next = speed + ((target > 0) ? gain : loss);
        return (next > target) ? target : next;
    }
    if (speed > target) {
        next = speed - ((target < 0) ? gain : loss);
        return (next < target) ? target : next;
    }
    
    return target;
}

//
// @@ mouse input
//
// https://github.com/ps2dev/ps2sdk/blob/master/iop/usb/mouse/include/ps2mouse.h
//

static sceSifRpcClientData mouse_client __attribute__((aligned(64)));
static u32 mouse_rpc_buffer[32] __attribute__((aligned(64)));

static int mouse_initialized = false;
static int mouse_request_pending = false;

mouse_data mouse_state;

static int set_mouse_param (u32 command, u32 value) {
    
    mouse_rpc_buffer[0] = value;
    
    return sceSifCallRpc(
        &mouse_client,
        command,
        0,
        mouse_rpc_buffer,
        sizeof(mouse_rpc_buffer),
        mouse_rpc_buffer,
        sizeof(mouse_rpc_buffer),
        NULL,
        NULL
    );
}


int mouse_init () {
    int index;
    
    memset(&mouse_client, 0, sizeof(mouse_client));
    memset(mouse_rpc_buffer, 0, sizeof(mouse_rpc_buffer));
    
    for (index = 0; index < 256; index++) {
        if (sceSifBindRpc(&mouse_client, PS2MOUSE_BIND_RPC_ID, 0) < 0) return -1;
        if (mouse_client.serve) break;
        sceGsSyncV(0);
    }
    
    if (!mouse_client.serve) {
        // kprintf("mouse RPC not found!\n");
        return -1;
    }
    
    if (set_mouse_param(PS2MOUSE_SETREADMODE, PS2MOUSE_READMODE_DIFF) < 0) return -1;
    if (set_mouse_param(PS2MOUSE_SETACCEL, 0x10000) < 0) return -1;
    
    mouse_initialized = 1;
    // kprintf("mouse OK.\n");
    
    return 1;
}


void mouse_update () {
    volatile mouse_data* report;
    int rpc_code;

    if (!mouse_initialized) return;

    if (mouse_request_pending) {
        
        if (sceSifCheckStatRpc(&mouse_client)) return;
        
        report = (volatile mouse_data*)((u32)mouse_rpc_buffer | 0x20000000);
        
        mouse_state.x += report->x;
        mouse_state.y += report->y;
        mouse_state.wheel += report->wheel;
        mouse_state.buttons = report->buttons;
        
        mouse_request_pending = false;
    }
    
    rpc_code = sceSifCallRpc(
        &mouse_client,
        PS2MOUSE_READ,
        1,
        mouse_rpc_buffer,
        sizeof(mouse_rpc_buffer),
        mouse_rpc_buffer,
        sizeof(mouse_rpc_buffer),
        NULL,
        NULL
    );
    
    if (!rpc_code) mouse_request_pending = true;
}

// 
// @TODO(payl): keyboard input
// 
// https://github.com/ps2dev/ps2sdk/blob/master/iop/usb/keyboard/include/ps2kbd.h
// 

// 
// @@ freecam
// 

const char* map_name (u8 map_tag) {
    switch (map_tag) {
        case MAP_TAG_VILLAGE_RUINS:
        return "Village Ruins";
        case MAP_TAG_MINERS_CEMETERY:
        return "Miner's Cemetery'";
        case MAP_TAG_EAST_VALLEY:
        return "East Valley";
        case MAP_TAG_UPPER_MINES:
        return "Upper Mines";
        case MAP_TAG_LOWER_MINES:
        return "Lower Mines";
        case MAP_TAG_ARMORY:
        return "Armory";
        case MAP_TAG_ANCIENT_CITY_EXTERIOR:
        return "The Ancient City - Exterior";
        case MAP_TAG_HOLY_FOREST:
        return "Holy Forest";
        case MAP_TAG_ANCIENT_CITY_L3_WEST:
        return "The Ancient City - L3 West";
        case MAP_TAG_SOUTH_CLIFFS:
        return "South Cliffs";
        case MAP_TAG_FORGE_017:
        return "Forge (17)";
        case MAP_TAG_FORGE_018:
        return "Forge (18)";
        case MAP_TAG_FORGE_019:
        return "Forge (19)";
        case MAP_TAG_EARTH_FOLKS_VILLAGE:
        return "Earth Folk's Village";
        case MAP_TAG_OCEAN_FORTRESS:
        return "Ocean Fortress";
        case MAP_TAG_CAVERN_OF_LAVA:
        return "Cavern of Lava";
        case MAP_TAG_FIRE_LORDS_DOMAIN:
        return "Fire Lord's Domain";
        case MAP_TAG_CLIFF_PASSAGE:
        return "Cliff Passage";
        case MAP_TAG_OCEAN_SHORE:
        return "Ocean Shore";
        case MAP_TAG_UNDERGROUND_CANAL:
        return "Underground Canal";
        case MAP_TAG_PASSAGE_OF_LIGHT:
        return "Passage of Light";
        case MAP_TAG_NORTH_CLIFFS:
        return "North Cliffs";
        case MAP_TAG_GUARDIANS_ROOM:
        return "Guardian's Room";
        case MAP_TAG_DARK_SANCTUARY:
        return "Dark Sanctuary";
        case MAP_TAG_KINGS_THRONE_ALCOVES:
        return "King's Throne - Alcoves'";
        case MAP_TAG_SANCTUARY_OF_LIGHT:
        return "Sanctuary  of Light";
        case MAP_TAG_UNDERGROUND_GRAVEYARD:
        return "Underground Graveyard";
        case MAP_TAG_SHOP:
        return "Shop";
        case MAP_TAG_ICON_OF_HEALING:
        return "Icon of Healing";
        case MAP_TAG_PALACE_OF_OATH_INTERIOR:
        return "Palace of Oath - Interior";
        case MAP_TAG_PALACE_OF_OATH_EXTERIOR:
        return "Palace of Oath - Exterior";
        case MAP_TAG_ANCIENT_CITY_L3_CENTRAL_TOWER:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L3_NORTH:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L3_EAST:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L3_EAST_CATACOMBS:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L3_CRAFTSMANS_ROOM:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L3_SOUTH:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L3_SOUTH_WIDDA_AREAS:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L2_CENTRAL_TOWER:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L2_SOUTH:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L2_WEST:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L2_SORCERERS_AREA:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L2_NORTH:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L1_CENTRAL_TOWER:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L1_WEST:
        return "The Ancient City - L3 West";
        case MAP_TAG_ANCIENT_CITY_L1_AND_2_EAST:
        return "The Ancient City - L3 West";
        case MAP_TAG_TREASURY:
        return "Treasury";
        default:
        return "unknown map";
    }
}

// 
// @@ options
// 

Sorrow_Options sorrow_options = {
    .version = SORROW_VERSION,
    .gauge_values = false,
    .show_hud = 1,
    .flicker_filter = false,
    .motion_blur = false,
    .menu_envmap = true,
    .game_speed = 1,
    .rs_invert_y = false,
    .turn_gain = 1,
    .turn_loss = 2,
    .analog_deadzone = 8,
    .sticky_ladders = true,
    .classic_analog = false,
    .debug_mode = false,
    .circle_cross_swap = true,
};

Debug_Options debug_options = {
    .show_camera_state = false,
    .show_timestep = false,
    .show_analog_test = false,
    .mouse_camera = false,
    .mouse_sensitivity = {0.2, 0.2}, // rad * 100
    .depth_test = false,
};

static const Sorrow_Menu_Entry SORROW_MENU_ENTRIES[] = {
    {"Gauge Values", &sorrow_options.gauge_values, BOOL, 0, 0, 0},
    {"Show HUD", &sorrow_options.show_hud, BOOL, 0, 0, 0},
    {"Flicker Filter", &sorrow_options.flicker_filter, BOOL, 0, 0, 0},
    {"Motion Blur", &sorrow_options.motion_blur, BOOL, 0, 0, 0},
    {"Menu Envmap", &sorrow_options.menu_envmap, BOOL, 0, 0, 0},
    {"Game Speed", &sorrow_options.game_speed, F32, 0.05, 2, 0.05},
    {"RS Invert Y", &sorrow_options.rs_invert_y, BOOL, 0, 0, 0},
    {"Turn Gain", &sorrow_options.turn_gain, F32, 1, 4, 0.05},
    {"Turn Loss", &sorrow_options.turn_loss, F32, 1, 4, 0.05},
    {"Analog Deadzone", &sorrow_options.analog_deadzone, INT, 0, 20, 1},
    {"Classic Analog", &sorrow_options.classic_analog, BOOL, 0, 0, 0},
    {"Sticky Ladders", &sorrow_options.sticky_ladders, BOOL, 0, 0, 0},
    {"Debug Mode", &sorrow_options.debug_mode, BOOL, 0, 0, 0},
    // {"O/X Swap", &sorrow_options.circle_cross_swap, U8, 0, 1, 1} // @TODO(payl)
};
#define SORROW_MENU_ENTRIES_COUNT (sizeof(SORROW_MENU_ENTRIES) / sizeof(Sorrow_Menu_Entry))
#define DEADZONE_ENTRY_INDEX 9

static const Sorrow_Menu_Entry DEBUG_MENU_ENTRIES[] = {
    {"FreeCamera =>", 0, PRESS, 0, 0, 0},
    // {"ds test =>", 0, PRESS, 0, 0, 1},
    {"v. cam state", &debug_options.show_camera_state, BOOL, 0, 0, 0},
    {"v. timestep", &debug_options.show_timestep, BOOL, 0, 0, 0},
    {"v. analog test", &debug_options.show_analog_test, BOOL, 0, 0, 0},
    {"mouse camera", &debug_options.mouse_camera, BOOL, 0, 0, 0},
    {"mouse x sens.", &debug_options.mouse_sensitivity[0], F32, 0.01, 0.4, 0.01},
    {"mouse y sens.", &debug_options.mouse_sensitivity[1], F32, 0.01, 0.4, 0.01},
    {"depth test (?)", &debug_options.depth_test, BOOL, 0, 0, 0},
};
#define DEBUG_MENU_ENTRIES_COUNT (sizeof(DEBUG_MENU_ENTRIES) / sizeof(Sorrow_Menu_Entry))

bool sorrow_menu_open = false;
static bool debug_menu_open = false;
s32 sorrow_menu_selected;

static const u16 DEBUG_TITLE[] = {0x00D7, 0x00D9, 0x00EB, 0x00CC, 0x00BD, 0x00F4, 0x00D8, 0xFFFF};

static int wait_for_mc(void) {
    int result;
    do {
        result = Mc_Update();
        if (result > 0) sceGsSyncV(0);
    } while (result > 0);
    return result;
}

void load_sorrow_options (s8 selected_card) {
    Sorrow_Options loaded;
    
    int result = Mc_StartReadChecked(selected_card, 0, SORROW_MEMCARD_PATH, &loaded, sizeof(Sorrow_Options));
    if (!result) {
        wait_for_mc();
        if ((Mc_GetStatus() == MC_STATUS_READ_DONE) && (loaded.version == SORROW_VERSION)) {
            sorrow_options = loaded;
            // kprintf("** sorrow options loaded.\n");
        } else {
            // kprintf("** sorrow options not found.\n");
        }
    }
}

#define SORROW_BG_TEX0 0x2007DB81DD30B700ULL

void ref_sorrow_menu () {
    PadReport* report = Pad_GetReport(0, 0);
    int running = true;
    int index;
    char* cursor_mark;
    TextColor* text_color;
    TextColor* selected_color;
    static f32 pulse;
    Sorrow_Menu_Entry entry;
    ScreenSprite sprite;
    u8 add_rgba[3][4];
    Sorrow_Menu_Entry* entries;
    static int entries_count = SORROW_MENU_ENTRIES_COUNT;
    static s32 menu_height = SCREEN_HEIGHT - 10 - (21 * SORROW_MENU_ENTRIES_COUNT);
    
    static bool sorrow_menu_initted = false;
    static TextureTableHeader bg_header;
    static TextureTableEntry bg_entry;
    static bool bg_packet[0x44E0];
    
    if (!sorrow_menu_initted) {
        TextureHeader* texture = menu_file_blocks[37].data;
        char* source;
        char* packet;
        u64 tex0;
        
        texture = menu_file_blocks[37].data;
        tex0 = texture->tex0;
        texture->tex0 = SORROW_BG_TEX0;
        source = (char*)texture;
        packet = (char*)bg_packet;
        Texture_BuildPacket(&source, &packet);
        texture->tex0 = tex0;
        bg_header.entry_count = 1;
        bg_header.packet_size = packet - (char*)&bg_header;
        bg_entry.offset = (char*)bg_packet - (char*)&bg_header;
        FlushCache(0);
        
        sorrow_menu_initted = true;
    }
    
    if (report->pressed & PAD_UP) {
        sorrow_menu_selected = (sorrow_menu_selected + entries_count - 1) % entries_count;
    } else if (report->pressed & PAD_DOWN) {
        sorrow_menu_selected = (sorrow_menu_selected + 1) % entries_count;
    } else if (report->pressed & PAD_L1) {
        sorrow_menu_selected = (sorrow_menu_selected + entries_count - 2) % entries_count;
    } else if (report->pressed & PAD_R1) {
        sorrow_menu_selected = (sorrow_menu_selected + 2) % entries_count;
    } else if ((report->pressed & PAD_SQUARE) && sorrow_options.debug_mode) {
        debug_menu_open ^= 1;
        sorrow_menu_selected = 0;
    } else if (report->pressed & PAD_CANCEL() || pad_chord(PAD_L3 | PAD_R3)) {
        sorrow_menu_open = false;
        game_status.movement_input_enabled = true;
        consume_input();
        return;
    }
    
    sprite.prim = 0x156;
    sprite.tex0 = SORROW_BG_TEX0;
    sprite.tex1 = 0x60;
    sprite.rgba[0] = 0x40;
    sprite.rgba[1] = 0x40;
    sprite.rgba[2] = 0x40;
    sprite.rgba[3] = 0x80;
    
    sprite.vertex[0] = screen_pos_ssv(368, menu_height);
    sprite.vertex[1] = screen_pos_ssv(620, SCREEN_HEIGHT - 10);
    
    add_rgba[0][0] = 0x30;
    add_rgba[0][1] = 0x30;
    add_rgba[0][2] = 0x30;
    add_rgba[0][3] = 0x80;
    add_rgba[1][0] = 0x20;
    add_rgba[1][1] = 0x20;
    add_rgba[1][2] = 0x20;
    add_rgba[1][3] = 0x80;
    add_rgba[2][0] = 0x10;
    add_rgba[2][1] = 0x10;
    add_rgba[2][2] = 0x10;
    add_rgba[2][3] = 0x80;
    
    sprite.vertex[0].tex_s = 0;
    sprite.vertex[0].tex_t = 0;
    sprite.vertex[1].tex_s = 128 << 4;
    sprite.vertex[1].tex_t = 128 << 4;
    
    TextureTable_QueueOne(&bg_header, 0);
    GsDraw_QueueTexFlush();
    
    Packet_BeginGsRegisters();
    Packet_AddGsRegister(GS_REG_ALPHA_1, ((GSR){.alpha = {.b=1, .c=0, .d=1}}).value); // 0x44
    Packet_AddGsRegister(GS_REG_TEST_1, ((GSR){.test = {
        .ate=1,
        .atst=ATST_NEVER,
        .aref=0,
        .afail=AFAIL_FB_ONLY,
        .zte=1,
        .ztst=ZTST_ALWAYS,
    }}).value); // 0x31001
    Packet_AddGsRegister(GS_REG_CLAMP_1, 5);
    Packet_EndGsRegisters();
    
    GsDraw_QueueTexturedBlendSprite(&sprite, add_rgba);
    GsDraw_QueueFlush();
    
    Message_DebugPrintf(DEBUGPRINTF_RESET);
    
    Message_DebugPrintf(" \n\n\n\n");
    Message_DebugPrintf(" \n\n\n\n");
    Message_DebugPrintf(" \n\n\n");
    
    if (debug_menu_open) {
        
        text_color = (TextColor*)Message_GetColor(GRAY);
        selected_color = (TextColor*)Message_GetColor(GRAY1);
        pulse = Trade_PulseValue(0, 0x1A, pulse);
        selected_color->red   = text_color->red + (s32)pulse;
        selected_color->green = text_color->green + (s32)pulse;
        selected_color->blue  = text_color->blue + (s32)pulse;
        
        Message_DebugSetColor(SHADOW);
        Message_DebugPrintf("%*s\x02\x14", 41, "");
        Message_DebugPrint16(DEBUG_TITLE);
        Message_DebugPrintf(DEBUGPRINTF_RESET);
        Message_DebugPrintf(" \n\n\n\n");
        Message_DebugPrintf(" \n\n\n\n");
        Message_DebugPrintf(" \n\n\n");
        Message_DebugSetColor(MOONLIGHT);
        Message_DebugPrintf("%*s\x12", 41, "");
        Message_DebugPrint16(DEBUG_TITLE);
        Message_DebugPrintf(" \n\n");
        entries = DEBUG_MENU_ENTRIES;
        entries_count = DEBUG_MENU_ENTRIES_COUNT;
        
    } else {
        
        text_color = (TextColor*)Message_GetColor(EARTH);
        selected_color = (TextColor*)Message_GetColor(EARTH1);
        pulse = Trade_PulseValue(0, 0x1A, pulse);
        selected_color->red   = text_color->red + (s32)pulse;
        selected_color->green = text_color->green + (s32)pulse;
        selected_color->blue  = text_color->blue + (s32)pulse;
        
        Message_DebugSetColor(SHADOW);
        Message_DebugPrintf("%*s" "\x02\x12" "   SORROW OPTIONS", 38);
        Message_DebugPrintf(DEBUGPRINTF_RESET);
        Message_DebugPrintf(" \n\n\n\n");
        Message_DebugPrintf(" \n\n\n\n");
        Message_DebugPrintf(" \n\n\n");
        Message_DebugSetColor(HELADIN);
        Message_DebugPrintf("%*s" "   SORROW OPTIONS\n\n", 38);
        entries = SORROW_MENU_ENTRIES;
        entries_count = SORROW_MENU_ENTRIES_COUNT;
    }
    
    debug_pad = report;
    for (index = 0; index < entries_count; index++) {
        
        entry = entries[index];
        cursor_mark = (sorrow_menu_selected == index) ? "<> " : "   ";
        
        if (debug_menu_open) {
            Message_DebugSetColor((sorrow_menu_selected == index) ? GRAY1 : GRAY);
        } else {
            Message_DebugSetColor((sorrow_menu_selected == index) ? EARTH1 : EARTH);
        }
        
        Message_DebugPrintf("%*s%s%s", 38, "", cursor_mark, entry.label);
        switch (entry.value_type) {
            case BOOL:
              Message_DebugPrintf((*(u8*)entry.value) ? ": ON\n" : ": OFF\n");
              if (sorrow_menu_selected == index) Debug_EditBool((u8*)entry.value, entry.min, entry.max, entry.step);
              break;
            case F32:
              Message_DebugPrintf(": %.2f\n", *(f32*)entry.value);
              if (sorrow_menu_selected == index) Debug_EditFloat((f32*)entry.value, entry.min, entry.max, entry.step);
              break;
            case INT:
              Message_DebugPrintf(": %d\n", *(int*)entry.value);
              if (sorrow_menu_selected == index) Debug_EditInt((s32*)entry.value, entry.min, entry.max, entry.step);
              break;
            case PRESS:
              Message_DebugPrintf(" \n");
              if ((sorrow_menu_selected == index) && 
                  (report->pressed & PAD_CONFIRM())) {
                  // @TODO(payl): callbacks?
                  switch ((int)entry.step) {
                      case 0:
                        game_status.freecam = TRUE;
                        break;
                      case 1:
                        // debug_options.ds_test = true;
                        // sorrow_menu_selected = -1;
                        // break;
                  }
              }
              break;
        }
    }
    
    if ((sorrow_menu_selected == DEADZONE_ENTRY_INDEX) && !debug_menu_open) {
        ref_analog_test();
    }
}

void ref_gauge_values () {
    
    Message_DebugPrintf(DEBUGPRINTF_RESET);
    Message_DebugPrintf(" \n\n");
    Message_DebugSetColor(SHADOW);
    Message_DebugPrintf("   " "\x06\x12" "%-3d", player_state.hp_now);
    Message_DebugPrintf(DEBUGPRINTF_RESET);
    Message_DebugPrintf(" \n\n");
    Message_DebugSetColor(KF2);
    Message_DebugPrintf("   " "\x04" "%-3d", player_state.hp_now);
    
    Message_DebugPrintf(DEBUGPRINTF_RESET);
    Message_DebugPrintf(" \n\n\n\n");
    Message_DebugSetColor(SHADOW);
    Message_DebugPrintf("      " "\x02\x17" "%3d", player_state.mp_now);
    Message_DebugPrintf(DEBUGPRINTF_RESET);
    Message_DebugPrintf(" \n\n\n\n");
    Message_DebugSetColor(KF2);
    Message_DebugPrintf("      " "\x16" "%3d", player_state.mp_now);
}