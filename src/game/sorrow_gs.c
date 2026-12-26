// ___________________________________
// idol of sorrow: GS interface
//

#include "sorrow_gs.h"
#include "sorrow.h"
#include "common.h"
#include "ui/menu_draw.h"

// 
// @@ gs registers
// 

void add_gs_register (GS_Register reg, GSR value) {}

// 
// @@ draw
// 

typedef struct {
    u64 nloop : 15;
    u64 eop: 1;
    u64 pad16 : 30;
    u64 pre : 1;
    u64 prim : 11;
    u64 flg : 2;
    u64 nreg : 4;
    u64 regs;
} GIFtag;

#define CIRCLE_SEGMENTS 32
#define PRIM_LINE_STRIP 0x02

void gs_queue_circle (int x, int y, f32 radius, ColorBytes color) {
    u32 *packet;
    u32 *packet_start;
    int gif_size = (CIRCLE_SEGMENTS + 1) * 2 + 1;
    GIFtag tag = {0};
    GS_PRMODE* prmode = (GS_PRMODE*)tag.prim;
    int index;
    f32 angle;
    ScreenSpriteVertex vertex;
    
    packet = Packet_Alloc(gif_size + 3);
    packet_start = packet;
    
    memset(packet, 0, 32);
    packet[0] = DMA_TAG_CNT | (gif_size + 1);
    packet[7] = VIF_CODE_DIRECTHL | gif_size;
    packet += 8;
    
    tag.nloop = CIRCLE_SEGMENTS + 1;
    tag.eop = 1;
    tag.nreg = 2;
    tag.pre = 1;
    tag.prim = PRIM_LINE_STRIP;
    prmode->aa1 = 1;
    tag.flg = 0;
    tag.nreg = 2;
    tag.regs = GS_REG_RGBAQ | (GS_REG_XYZ2 << 4);
    memcpy(packet, &tag, sizeof(GIFtag));
    packet += 4;
    
    for (index = 0; index < (CIRCLE_SEGMENTS + 1); index++) {
        
        angle = (index % CIRCLE_SEGMENTS) * (TWO_PI / CIRCLE_SEGMENTS);
        
        vertex = screen_pos_ssv(
            x + cosf(angle) * radius,
            y + sinf(angle) * radius * SCREEN_ASPECT_CORRECTION
        );
        
        *packet++ = color.red;
        *packet++ = color.green;
        *packet++ = color.blue;
        *packet++ = color.alpha;
        
        *packet++ = vertex.x;
        *packet++ = vertex.y;
        *packet++ = vertex.z;
        *packet++ = 0;
    }
    
    Packet_AppendToChain(packet_start, packet);
}

// @TODO(payl): unify?
void gs_queue_square(int x, int y, f32 radius, ColorBytes color) {
    static const s8 corners[5][2] = {
        {-1, -1},
        { 1, -1},
        { 1,  1},
        {-1,  1},
        {-1, -1}
    };
    u32 *packet;
    u32 *packet_start;
    int gif_size = 5 * 2 + 1;
    GIFtag tag = {0};
    GS_PRMODE* prmode = (GS_PRMODE*)tag.prim;
    int index;
    f32 angle;
    ScreenSpriteVertex vertex;
    
    packet_start = packet = Packet_Alloc(gif_size + 3);
    
    memset(packet, 0, 32);
    packet[0] = DMA_TAG_CNT | (gif_size + 1);
    packet[7] = VIF_CODE_DIRECTHL | gif_size;
    packet += 8;
    
    tag.nloop = 5;
    tag.eop = 1;
    tag.pre = 1;
    tag.prim = PRIM_LINE_STRIP;
    prmode->aa1 = 1;
    tag.nreg = 2;
    tag.regs = GS_REG_RGBAQ | (GS_REG_XYZ2 << 4);
    
    memcpy(packet, &tag, sizeof(GIFtag));
    packet += 4;
    
    for (index = 0; index < 5; index++) {
        vertex = screen_pos_ssv(
            x + corners[index][0] * radius,
            y + corners[index][1] * radius * SCREEN_ASPECT_CORRECTION
        );
        
        *packet++ = color.red;
        *packet++ = color.green;
        *packet++ = color.blue;
        *packet++ = color.alpha;
        
        *packet++ = vertex.x;
        *packet++ = vertex.y;
        *packet++ = vertex.z;
        *packet++ = 0;
    }
    
    Packet_AppendToChain(packet_start, packet);
}