#include <radikant_renderer.h>
#include <cmt/cmt.h>
#include <objc/runtime.h>
#include <objc/message.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "dimensions.h"

#ifndef NSUInteger
#define NSUInteger unsigned long
#endif

// Helper macros for ObjC runtime
#define msg(obj, sel) ((id (*)(id, SEL))objc_msgSend)(obj, sel_registerName(sel))
#define msg_id(obj, sel, arg1) ((id (*)(id, SEL, id))objc_msgSend)(obj, sel_registerName(sel), arg1)
#define msg_void_id(obj, sel, arg1) ((void (*)(id, SEL, id))objc_msgSend)(obj, sel_registerName(sel), arg1)
#define msg_void_bool(obj, sel, arg1) ((void (*)(id, SEL, bool))objc_msgSend)(obj, sel_registerName(sel), arg1)
#define cls(name) ((id)objc_getClass(name))

extern id NSDefaultRunLoopMode;
void *objc_autoreleasePoolPush(void);
void objc_autoreleasePoolPop(void *pool);

typedef struct {
    float x, y;
    float u, v;
    unsigned char r, g, b, a;
    float type; // 0=solid, 1=tex, 2=circle, 3=rounded rect
    float radius;
    float rect_w, rect_h;
} r_Vertex;

#define MAX_VERTICES 65536
#define MAX_TEXTURES 256
#define MAX_BATCHES 256
#define MAX_RENDER_TARGETS 64

// Retained geometry batch
typedef struct {
    r_Vertex *vertices;
    int count;
    int capacity;
    int texture_id;
} r_Batch;

static struct {
    id app;
    id window;
    id layer;
    id defaultMode;
    id distantPast;
    
    MtDevice *device;
    MtCommandQueue *cmdQueue;
    MtRenderPipeline *pipelineState;
    MtRenderPipeline *pipelineState_MSAA;
    id msaaTexture;
    unsigned long msaaWidth, msaaHeight;
    
    MtRenderPassDesc *passDesc;
    MtCommandBuffer *currentCmdBuffer;
    MtRenderCommandEncoder *currentEncoder;
    id currentDrawable;
    
    r_Color clearColor;
    bool isRunning;
    
    r_Vertex vertices[MAX_VERTICES];
    int vertexCount;
    
    MtBuffer *vertexBuffer;
    void *vertexData;
    size_t bufferOffset;
    
    int width, height;
    
    int current_texture_id;
    MtTexture *textures[MAX_TEXTURES];
    
    MtTexture *render_targets[MAX_RENDER_TARGETS];
    int current_render_target; // 0 for screen
    
    r_Batch batches[MAX_BATCHES];
    int current_batch_id; // 0 for none
    
    r_RendererStats stats;
    
} g_renderer;

// --- Shaders ---
static const char *shaderSource =
    "#include <metal_stdlib>\n"
    "using namespace metal;\n"
    "struct VertexIn {\n"
    "    packed_float2 position;\n"
    "    packed_float2 uv;\n"
    "    uchar4 color;\n"
    "    float type;\n"
    "    float radius;\n"
    "    float rect_w;\n"
    "    float rect_h;\n"
    "};\n"
    "struct VertexOut {\n"
    "    float4 position [[position]];\n"
    "    float2 uv;\n"
    "    float4 color;\n"
    "    float type;\n"
    "    float radius;\n"
    "    float2 rectSize;\n"
    "};\n"
    "vertex VertexOut vertexShader(uint vertexID [[vertex_id]], constant VertexIn *vertices [[buffer(0)]], constant float4x4 &projection [[buffer(1)]]) {\n"
    "    VertexIn in = vertices[vertexID];\n"
    "    VertexOut out;\n"
    "    out.position = projection * float4(float2(in.position), 0.0, 1.0);\n"
    "    out.uv = float2(in.uv);\n"
    "    out.color = float4(in.color) / 255.0;\n"
    "    out.type = in.type;\n"
    "    out.radius = in.radius;\n"
    "    out.rectSize = float2(in.rect_w, in.rect_h);\n"
    "    return out;\n"
    "}\n"
    "fragment float4 fragmentShader(VertexOut in [[stage_in]], texture2d<float> tex [[texture(0)]]) {\n"
    "    if (in.type == 0.0) {\n"
    "        return in.color;\n"
    "    } else if (in.type == 1.0) {\n"
    "        constexpr sampler s(mag_filter::linear, min_filter::linear);\n"
    "        return tex.sample(s, in.uv) * in.color;\n"
    "    } else if (in.type == 2.0) {\n"
    "        float r = max(1.0, in.radius);\n"
    "        float dist_px = length(in.uv) * r;\n"
    "        float alpha = smoothstep(r + 0.5, r - 0.5, dist_px);\n"
    "        if (alpha <= 0.0) discard_fragment();\n"
    "        return float4(in.color.rgb, in.color.a * alpha);\n"
    "    } else if (in.type == 3.0) {\n"
    "        float2 halfSize = in.rectSize * 0.5;\n"
    "        float2 p = in.uv * halfSize;\n"
    "        float2 d = abs(p) - halfSize + in.radius;\n"
    "        float dist = length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - in.radius;\n"
    "        float alpha = smoothstep(0.5, -0.5, dist);\n"
    "        if (alpha <= 0.0) discard_fragment();\n"
    "        return float4(in.color.rgb, in.color.a * alpha);\n"
    "    } else if (in.type == 5.0) {\n"
    "        float r = max(1.0, in.radius);\n"
    "        float dist_px = length(in.uv) * r;\n"
    "        float line_dist = abs(dist_px - (r - 0.5));\n"
    "        float alpha = smoothstep(1.0, 0.0, line_dist);\n"
    "        if (alpha <= 0.0) discard_fragment();\n"
    "        return float4(in.color.rgb, in.color.a * alpha);\n"
    "    } else if (in.type == 6.0) {\n"
    "        float2 halfSize = in.rectSize * 0.5;\n"
    "        float2 p = in.uv * halfSize;\n"
    "        float2 d = abs(p) - halfSize + in.radius;\n"
    "        float dist = length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - in.radius;\n"
    "        float line_dist = abs(dist + 0.5);\n"
    "        float alpha = smoothstep(1.0, 0.0, line_dist);\n"
    "        if (alpha <= 0.0) discard_fragment();\n"
    "        return float4(in.color.rgb, in.color.a * alpha);\n"
    "    }\n"
    "    return in.color;\n"
    "}\n";

// --- Internal Helpers ---
static void flush_geometry() {
    if (g_renderer.vertexCount == 0 || !g_renderer.currentEncoder) return;
    
    float res_w = (float)g_renderer.width;
    float res_h = (float)g_renderer.height;
    
    if (g_renderer.current_render_target > 0) {
        MtTexture *t = g_renderer.render_targets[g_renderer.current_render_target];
        res_w = ((NSUInteger (*)(id, SEL))objc_msgSend)((id)t, sel_registerName("width"));
        res_h = ((NSUInteger (*)(id, SEL))objc_msgSend)((id)t, sel_registerName("height"));
    }
    
    simd_float4x4 projection = dim_mat4_ortho(0.0f, res_w, res_h, 0.0f, -1.0f, 1.0f);
    
    size_t bytes = g_renderer.vertexCount * sizeof(r_Vertex);
    memcpy((char*)g_renderer.vertexData + g_renderer.bufferOffset, g_renderer.vertices, bytes);
    
    mtVertexBuffer(g_renderer.currentEncoder, g_renderer.vertexBuffer, g_renderer.bufferOffset, 0);
    mtVertexBytes(g_renderer.currentEncoder, &projection, sizeof(projection), 1);
    
    if (g_renderer.current_texture_id > 0 && g_renderer.current_texture_id < MAX_TEXTURES) {
        ((void (*)(id, SEL, id, NSUInteger))objc_msgSend)((id)g_renderer.currentEncoder, sel_registerName("setFragmentTexture:atIndex:"), (id)g_renderer.textures[g_renderer.current_texture_id], 0);
    }
    
    mtDrawPrims(g_renderer.currentEncoder, MtPrimitiveTypeTriangle, 0, g_renderer.vertexCount);
    
    g_renderer.bufferOffset += bytes;
    g_renderer.stats.draw_calls++;
    g_renderer.stats.drawn_vertices += g_renderer.vertexCount;
    
    g_renderer.vertexCount = 0;
}

static void push_vertices(const r_Vertex *v, int count) {
    if (g_renderer.current_batch_id > 0) {
        r_Batch *b = &g_renderer.batches[g_renderer.current_batch_id];
        if (b->count + count > b->capacity) {
            b->capacity = (b->capacity == 0) ? count * 2 : (b->capacity + count) * 2;
            b->vertices = realloc(b->vertices, b->capacity * sizeof(r_Vertex));
        }
        memcpy(&b->vertices[b->count], v, count * sizeof(r_Vertex));
        b->count += count;
        return;
    }

    if (g_renderer.vertexCount + count >= MAX_VERTICES) flush_geometry();
    memcpy(&g_renderer.vertices[g_renderer.vertexCount], v, count * sizeof(r_Vertex));
    g_renderer.vertexCount += count;
}

static void check_texture_switch(int tex_id) {
    if (g_renderer.current_texture_id != tex_id) {
        flush_geometry();
        g_renderer.current_texture_id = tex_id;
    }
}

// --- Implementation ---

void r_init(const char *title, int width, int height) {
    memset(&g_renderer, 0, sizeof(g_renderer));
    
    g_renderer.app = msg(cls("NSApplication"), "sharedApplication");
    ((void (*)(id, SEL, long))objc_msgSend)(g_renderer.app, sel_registerName("setActivationPolicy:"), 0);
    
    CGRect frame = CGRectMake(0, 0, width, height);
    unsigned long styleMask = 1 | 2 | 4 | 8; 
    id windowAlloc = msg(cls("NSWindow"), "alloc");
    g_renderer.window = ((id (*)(id, SEL, CGRect, unsigned long, unsigned long, bool))objc_msgSend)(
        windowAlloc, sel_registerName("initWithContentRect:styleMask:backing:defer:"), 
        frame, styleMask, 2, false);
    
    id titleStr = ((id (*)(id, SEL, const char*))objc_msgSend)(cls("NSString"), sel_registerName("stringWithUTF8String:"), title);
    msg_void_id(g_renderer.window, "setTitle:", titleStr);
    msg(g_renderer.window, "center");
    
    g_renderer.device = mtCreateSystemDefaultDevice();
    if (!g_renderer.device) {
        MtDevice **devices = mtCopyAllDevices();
        if (devices && devices[0]) g_renderer.device = devices[0];
    }
    
    id contentView = msg(g_renderer.window, "contentView");
    msg_void_bool(contentView, "setWantsLayer:", true);
    
    g_renderer.layer = msg(cls("CAMetalLayer"), "layer");
    msg_void_id(g_renderer.layer, "setDevice:", (id)g_renderer.device);
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(g_renderer.layer, sel_registerName("setPixelFormat:"), 80); 
    msg_void_id(contentView, "setLayer:", g_renderer.layer);
    
    msg_void_id(g_renderer.window, "makeKeyAndOrderFront:", NULL);
    ((void (*)(id, SEL, bool))objc_msgSend)(g_renderer.app, sel_registerName("activateIgnoringOtherApps:"), true);

    g_renderer.cmdQueue = mtNewCommandQueue(g_renderer.device);
    NsError *err = NULL;
    MtLibrary *lib = mtNewLibraryWithSource(g_renderer.device, (char*)shaderSource, NULL, &err);
    if (!lib) {
        printf("Failed to compile shaders in r_init.\n");
        exit(1);
    }
    
    MtFunction *vertFunc = mtNewFunctionWithName(lib, "vertexShader");
    MtFunction *fragFunc = mtNewFunctionWithName(lib, "fragmentShader");
    
    MtRenderDesc *pipDesc = mtNewRenderPipeline(MtPixelFormatBGRA8Unorm);
    mtSetFunc(pipDesc, vertFunc, MT_FUNC_VERT);
    mtSetFunc(pipDesc, fragFunc, MT_FUNC_FRAG);
    
    // Enable alpha blending
    id colorAttachments = ((id (*)(id, SEL))objc_msgSend)((id)pipDesc, sel_registerName("colorAttachments"));
    id colorAttachment0 = ((id (*)(id, SEL, NSUInteger))objc_msgSend)(colorAttachments, sel_registerName("objectAtIndexedSubscript:"), 0);
    ((void (*)(id, SEL, bool))objc_msgSend)(colorAttachment0, sel_registerName("setBlendingEnabled:"), true);
    ((void (*)(id, SEL, NSUInteger))objc_msgSend)(colorAttachment0, sel_registerName("setSourceRGBBlendFactor:"), 4); // SourceAlpha
    ((void (*)(id, SEL, NSUInteger))objc_msgSend)(colorAttachment0, sel_registerName("setDestinationRGBBlendFactor:"), 5); // OneMinusSourceAlpha
    ((void (*)(id, SEL, NSUInteger))objc_msgSend)(colorAttachment0, sel_registerName("setSourceAlphaBlendFactor:"), 4);
    ((void (*)(id, SEL, NSUInteger))objc_msgSend)(colorAttachment0, sel_registerName("setDestinationAlphaBlendFactor:"), 5);
    
    g_renderer.pipelineState = mtNewRenderState(g_renderer.device, pipDesc, &err);
    
    ((void (*)(id, SEL, NSUInteger))objc_msgSend)((id)pipDesc, sel_registerName("setRasterSampleCount:"), 4);
    g_renderer.pipelineState_MSAA = mtNewRenderState(g_renderer.device, pipDesc, &err);
    
    if (!g_renderer.pipelineState || !g_renderer.pipelineState_MSAA) {
        printf("Failed to create pipeline state.\n");
        exit(1);
    }
    
    #define MAX_BUFFER_VERTICES 2000000
    g_renderer.vertexBuffer = mtDeviceNewBufferWithLength(g_renderer.device, MAX_BUFFER_VERTICES * sizeof(r_Vertex), 0);
    g_renderer.vertexData = mtBufferContents(g_renderer.vertexBuffer);
    
    g_renderer.defaultMode = ((id (*)(id, SEL, const char*))objc_msgSend)(cls("NSString"), sel_registerName("stringWithUTF8String:"), "kCFRunLoopDefaultMode");
    g_renderer.distantPast = msg(cls("NSDate"), "distantPast");
    g_renderer.clearColor = (r_Color){0, 0, 0, 255};
}

void r_shutdown(void) {
    if (g_renderer.msaaTexture) {
        ((void (*)(id, SEL))objc_msgSend)(g_renderer.msaaTexture, sel_registerName("release"));
        g_renderer.msaaTexture = NULL;
    }
    for (int i=1; i<MAX_TEXTURES; i++) {
        if (g_renderer.textures[i]) mtRelease(g_renderer.textures[i]);
    }
    for (int i=1; i<MAX_RENDER_TARGETS; i++) {
        if (g_renderer.render_targets[i]) mtRelease(g_renderer.render_targets[i]);
    }
    for (int i=1; i<MAX_BATCHES; i++) {
        if (g_renderer.batches[i].vertices) free(g_renderer.batches[i].vertices);
    }
}

bool r_poll_event(r_Context *ctx, r_Event *e) {
    if (ctx && ctx->event_head != ctx->event_tail) {
        *e = ctx->event_queue[ctx->event_head];
        ctx->event_head = (ctx->event_head + 1) % R_MAX_EVENTS;
        return true;
    }
    return false;
}

void r_clear_events(r_Context *ctx) {
    if (ctx) {
        ctx->event_head = 0;
        ctx->event_tail = 0;
    }
}

static bool r_begin_frame() {
    g_renderer.bufferOffset = 0;
    MtCommandBuffer *cmdb = mtNewCommandBuffer(g_renderer.cmdQueue);
    g_renderer.stats.draw_calls = 0;
    g_renderer.stats.drawn_vertices = 0;
    g_renderer.stats.drawn_elements = 0;
    
    g_renderer.currentDrawable = msg(g_renderer.layer, "nextDrawable");
    if (!g_renderer.currentDrawable) return false;
    
    id texture = msg(g_renderer.currentDrawable, "texture");
    unsigned long w = ((unsigned long (*)(id, SEL))objc_msgSend)(texture, sel_registerName("width"));
    unsigned long h = ((unsigned long (*)(id, SEL))objc_msgSend)(texture, sel_registerName("height"));
    
    if (!g_renderer.msaaTexture || w != g_renderer.msaaWidth || h != g_renderer.msaaHeight) {
        if (g_renderer.msaaTexture) ((void (*)(id, SEL))objc_msgSend)(g_renderer.msaaTexture, sel_registerName("release"));
        id desc = msg(msg(cls("MTLTextureDescriptor"), "alloc"), "init");
        ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setTextureType:"), 4); // Multisample
        ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setPixelFormat:"), 80); // BGRA8Unorm
        ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setWidth:"), w);
        ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setHeight:"), h);
        ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setSampleCount:"), 4);
        ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setUsage:"), 1 | 4);
        g_renderer.msaaTexture = ((id (*)(id, SEL, id))objc_msgSend)((id)g_renderer.device, sel_registerName("newTextureWithDescriptor:"), desc);
        g_renderer.msaaWidth = w;
        g_renderer.msaaHeight = h;
        ((void (*)(id, SEL))objc_msgSend)(desc, sel_registerName("release"));
    }

    g_renderer.passDesc = mtNewPass();
    id colorAttachments = ((id (*)(id, SEL))objc_msgSend)((id)g_renderer.passDesc, sel_registerName("colorAttachments"));
    id colorAttachment0 = ((id (*)(id, SEL, NSUInteger))objc_msgSend)(colorAttachments, sel_registerName("objectAtIndexedSubscript:"), 0);
    
    ((void (*)(id, SEL, id))objc_msgSend)(colorAttachment0, sel_registerName("setTexture:"), g_renderer.msaaTexture);
    ((void (*)(id, SEL, id))objc_msgSend)(colorAttachment0, sel_registerName("setResolveTexture:"), texture);
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(colorAttachment0, sel_registerName("setStoreAction:"), 2); // MultisampleResolve
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(colorAttachment0, sel_registerName("setLoadAction:"), 2); // Clear

    struct { double red, green, blue, alpha; } clearColor = {
        g_renderer.clearColor.r / 255.0, g_renderer.clearColor.g / 255.0,
        g_renderer.clearColor.b / 255.0, g_renderer.clearColor.a / 255.0
    };
    ((void (*)(id, SEL, typeof(clearColor)))objc_msgSend)(colorAttachment0, sel_registerName("setClearColor:"), clearColor);
    
    g_renderer.currentCmdBuffer = mtNewCommandBuffer(g_renderer.cmdQueue);
    g_renderer.currentEncoder = mtNewRenderCommandEncoder(g_renderer.currentCmdBuffer, g_renderer.passDesc);
    mtSetRenderState(g_renderer.currentEncoder, g_renderer.pipelineState_MSAA);
    
    g_renderer.vertexCount = 0;
    g_renderer.current_render_target = 0;
    g_renderer.current_texture_id = 0;
    return true;
}

void r_present(void) {
    flush_geometry();
    
    if (g_renderer.currentEncoder) {
        mtCommandEncoderEndEncoding((MtCommandEncoder*)g_renderer.currentEncoder);
        if (g_renderer.current_render_target == 0 && g_renderer.currentDrawable) {
            mtCommandBufferPresentDrawable(g_renderer.currentCmdBuffer, (MtDrawable*)g_renderer.currentDrawable);
        }
        mtCommandBufferCommit(g_renderer.currentCmdBuffer);
        g_renderer.currentEncoder = NULL;
        g_renderer.currentCmdBuffer = NULL;
    }
}

void r_run_loop(r_loop_config *config) {
    g_renderer.isRunning = true;
    
    while (g_renderer.isRunning) {
        void *loopPool = objc_autoreleasePoolPush();
        
        while(true) {
            id event = ((id (*)(id, SEL, unsigned long, id, id, bool))objc_msgSend)(
                g_renderer.app, sel_registerName("nextEventMatchingMask:untilDate:inMode:dequeue:"), 
                ~0UL, g_renderer.distantPast, g_renderer.defaultMode, true);
            
            if (!event) break;
            
            unsigned long type = ((unsigned long (*)(id, SEL))objc_msgSend)(event, sel_registerName("type"));
            
            r_Event rev = {0};
            bool pushEvent = false;
            
            CGPoint loc = ((CGPoint (*)(id, SEL))objc_msgSend)(event, sel_registerName("locationInWindow"));
            
            if (type == 5) { // MouseMoved
                rev.type = R_EVENT_MOUSE_MOTION;
                rev.mouse_x = loc.x;
                rev.mouse_y = loc.y;
                pushEvent = true;
            } else if (type == 1) { // LeftMouseDown
                rev.type = R_EVENT_MOUSE_DOWN;
                rev.button = 1;
                rev.mouse_x = loc.x;
                rev.mouse_y = loc.y;
                pushEvent = true;
            } else if (type == 2) { // LeftMouseUp
                rev.type = R_EVENT_MOUSE_UP;
                rev.button = 1;
                rev.mouse_x = loc.x;
                rev.mouse_y = loc.y;
                pushEvent = true;
            } else if (type == 10) { // KeyDown
                rev.type = R_EVENT_KEY_DOWN;
                rev.key = ((unsigned short (*)(id, SEL))objc_msgSend)(event, sel_registerName("keyCode"));
                pushEvent = true;
            } else if (type == 11) { // KeyUp
                rev.type = R_EVENT_KEY_UP;
                rev.key = ((unsigned short (*)(id, SEL))objc_msgSend)(event, sel_registerName("keyCode"));
                pushEvent = true;
            }
            
            if (pushEvent && config->ctx) {
                int next_tail = (config->ctx->event_tail + 1) % R_MAX_EVENTS;
                if (next_tail != config->ctx->event_head) {
                    config->ctx->event_queue[config->ctx->event_tail] = rev;
                    config->ctx->event_tail = next_tail;
                    config->ctx->mouse_x = rev.mouse_x;
                    config->ctx->mouse_y = rev.mouse_y;
                }
            }
            
            msg_void_id(g_renderer.app, "sendEvent:", event);
            msg(g_renderer.app, "updateWindows");
        }
        
        bool isVisible = ((bool (*)(id, SEL))objc_msgSend)(g_renderer.window, sel_registerName("isVisible"));
        if (!isVisible) {
            printf("Window is not visible, exiting...\n");
            g_renderer.isRunning = false;
        }

        if (g_renderer.isRunning && config->on_frame) {
            CGRect rect = ((CGRect (*)(id, SEL))objc_msgSend)(msg(g_renderer.window, "contentView"), sel_registerName("frame"));
            g_renderer.width = rect.size.width;
            g_renderer.height = rect.size.height;
            config->ctx->window_width = g_renderer.width;
            config->ctx->window_height = g_renderer.height;
            
            double scale = ((double (*)(id, SEL))objc_msgSend)(g_renderer.window, sel_registerName("backingScaleFactor"));
            ((void (*)(id, SEL, double))objc_msgSend)(g_renderer.layer, sel_registerName("setContentsScale:"), scale);
            CGSize drawableSize = { rect.size.width * scale, rect.size.height * scale };
            if (drawableSize.width <= 0) drawableSize.width = 1;
            if (drawableSize.height <= 0) drawableSize.height = 1;
            ((void (*)(id, SEL, CGSize))objc_msgSend)(g_renderer.layer, sel_registerName("setDrawableSize:"), drawableSize);
            
            if (r_begin_frame()) {
                config->on_frame(config->ctx);
                r_present();
            }
        }
        
        objc_autoreleasePoolPop(loopPool);
    }
}

void r_clear(r_Color color) {
    g_renderer.clearColor = color;
}

void r_draw_rect(r_Rect rect, r_Color color) {
    check_texture_switch(0);
    float x1 = rect.x, y1 = rect.y;
    float x2 = rect.x + rect.w, y2 = rect.y + rect.h;
    
    r_Vertex v[6] = {
        { x1, y1, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x2, y1, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x1, y2, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x2, y1, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x2, y2, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x1, y2, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 }
    };
    push_vertices(v, 6);
}

void r_draw_line(int x0, int y0, int x1, int y1, r_Color color) {
    check_texture_switch(0);
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len = sqrtf(dx*dx + dy*dy);
    if (len == 0) return;
    
    float nx = -dy / len;
    float ny = dx / len;
    float t = 1.0f; // thickness
    
    r_Vertex v[6] = {
        { x0 + nx*t, y0 + ny*t, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x1 + nx*t, y1 + ny*t, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x0 - nx*t, y0 - ny*t, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x1 + nx*t, y1 + ny*t, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x1 - nx*t, y1 - ny*t, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 },
        { x0 - nx*t, y0 - ny*t, 0, 0, color.r, color.g, color.b, color.a, 0, 0, 0, 0 }
    };
    push_vertices(v, 6);
}

void r_draw_circle(r_Vec2f center, float radius, r_Color color) {
    check_texture_switch(0);
    float x1 = center.x - radius, y1 = center.y - radius;
    float x2 = center.x + radius, y2 = center.y + radius;
    
    r_Vertex v[6] = {
        { x1, y1, -1, -1, color.r, color.g, color.b, color.a, 2, radius, 0, 0 },
        { x2, y1,  1, -1, color.r, color.g, color.b, color.a, 2, radius, 0, 0 },
        { x1, y2, -1,  1, color.r, color.g, color.b, color.a, 2, radius, 0, 0 },
        { x2, y1,  1, -1, color.r, color.g, color.b, color.a, 2, radius, 0, 0 },
        { x2, y2,  1,  1, color.r, color.g, color.b, color.a, 2, radius, 0, 0 },
        { x1, y2, -1,  1, color.r, color.g, color.b, color.a, 2, radius, 0, 0 }
    };
    push_vertices(v, 6);
}

void r_draw_rounded_rect(r_Rect rect, float radius, r_Color color) {
    check_texture_switch(0);
    float x1 = rect.x, y1 = rect.y;
    float x2 = rect.x + rect.w, y2 = rect.y + rect.h;
    
    r_Vertex v[6] = {
        { x1, y1, -1, -1, color.r, color.g, color.b, color.a, 3, radius, rect.w, rect.h },
        { x2, y1,  1, -1, color.r, color.g, color.b, color.a, 3, radius, rect.w, rect.h },
        { x1, y2, -1,  1, color.r, color.g, color.b, color.a, 3, radius, rect.w, rect.h },
        { x2, y1,  1, -1, color.r, color.g, color.b, color.a, 3, radius, rect.w, rect.h },
        { x2, y2,  1,  1, color.r, color.g, color.b, color.a, 3, radius, rect.w, rect.h },
        { x1, y2, -1,  1, color.r, color.g, color.b, color.a, 3, radius, rect.w, rect.h }
    };
    push_vertices(v, 6);
}

void r_draw_image(r_Rect rect, int texture_id) {
    if (texture_id <= 0 || texture_id >= MAX_TEXTURES || !g_renderer.textures[texture_id]) return;
    check_texture_switch(texture_id);
    
    float x1 = rect.x, y1 = rect.y;
    float x2 = rect.x + rect.w, y2 = rect.y + rect.h;
    
    r_Vertex v[6] = {
        { x1, y1, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0 },
        { x2, y1, 1, 0, 255, 255, 255, 255, 1, 0, 0, 0 },
        { x1, y2, 0, 1, 255, 255, 255, 255, 1, 0, 0, 0 },
        { x2, y1, 1, 0, 255, 255, 255, 255, 1, 0, 0, 0 },
        { x2, y2, 1, 1, 255, 255, 255, 255, 1, 0, 0, 0 },
        { x1, y2, 0, 1, 255, 255, 255, 255, 1, 0, 0, 0 }
    };
    push_vertices(v, 6);
}

r_RendererStats r_get_stats(void) { return g_renderer.stats; }
void r_reset_stats(void) { memset(&g_renderer.stats, 0, sizeof(r_RendererStats)); }
double r_get_time(void) { return CFAbsoluteTimeGetCurrent(); }
void r_set_vsync(bool vsync) { msg_void_bool(g_renderer.layer, "setDisplaySyncEnabled:", vsync); }

void r_draw_rect_outline(r_Rect rect, r_Color color) {
    r_draw_line(rect.x, rect.y, rect.x + rect.w, rect.y, color);
    r_draw_line(rect.x + rect.w, rect.y, rect.x + rect.w, rect.y + rect.h, color);
    r_draw_line(rect.x + rect.w, rect.y + rect.h, rect.x, rect.y + rect.h, color);
    r_draw_line(rect.x, rect.y + rect.h, rect.x, rect.y, color);
}

void r_draw_polyline(const r_Vec2 *pts, int n, r_Color color) {
    for (int i=0; i<n-1; i++) {
        r_draw_line(pts[i].x, pts[i].y, pts[i+1].x, pts[i+1].y, color);
    }
}
void r_draw_polygon(const r_Vec2 *pts, int n, r_Color color) {
    r_draw_polyline(pts, n, color);
    if (n > 2) r_draw_line(pts[n-1].x, pts[n-1].y, pts[0].x, pts[0].y, color);
}

void r_draw_icon(int id, r_Rect rect, r_Color color) {
    if (id == R_ICON_CLOSE) {
        r_draw_line(rect.x, rect.y, rect.x + rect.w, rect.y + rect.h, color);
        r_draw_line(rect.x, rect.y + rect.h, rect.x + rect.w, rect.y, color);
    } else if (id == R_ICON_CHECK) {
        r_draw_line(rect.x, rect.y + rect.h/2, rect.x + rect.w/3, rect.y + rect.h, color);
        r_draw_line(rect.x + rect.w/3, rect.y + rect.h, rect.x + rect.w, rect.y, color);
    }
}

void r_set_clip_rect(r_Rect rect) {
    flush_geometry();
    // MTLScissorRect struct: NSUInteger x, y, width, height;
    struct { NSUInteger x, y, w, h; } sr = { rect.x, rect.y, rect.w, rect.h };
    if (g_renderer.currentEncoder) {
        ((void (*)(id, SEL, typeof(sr)))objc_msgSend)((id)g_renderer.currentEncoder, sel_registerName("setScissorRect:"), sr);
    }
}

r_BatchID r_create_geometry_batch(void) {
    for (int i=1; i<MAX_BATCHES; i++) {
        if (!g_renderer.batches[i].vertices) {
            g_renderer.batches[i].vertices = NULL;
            g_renderer.batches[i].capacity = 0;
            g_renderer.batches[i].count = 0;
            return i;
        }
    }
    return 0;
}
void r_begin_geometry_batch(r_BatchID batch) {
    if (batch > 0 && batch < MAX_BATCHES) {
        g_renderer.current_batch_id = batch;
        g_renderer.batches[batch].count = 0;
    }
}
void r_end_geometry_batch(void) {
    g_renderer.current_batch_id = 0;
}
void r_draw_geometry_batch(r_BatchID batch) {
    if (batch > 0 && batch < MAX_BATCHES && g_renderer.batches[batch].count > 0) {
        check_texture_switch(g_renderer.batches[batch].texture_id);
        push_vertices(g_renderer.batches[batch].vertices, g_renderer.batches[batch].count);
    }
}
void r_destroy_geometry_batch(r_BatchID batch) {
    if (batch > 0 && batch < MAX_BATCHES) {
        if (g_renderer.batches[batch].vertices) free(g_renderer.batches[batch].vertices);
        g_renderer.batches[batch].vertices = NULL;
    }
}
void r_clear_geometry_batch(r_BatchID batch) {
    if (batch > 0 && batch < MAX_BATCHES) g_renderer.batches[batch].count = 0;
}

int r_create_texture(int w, int h) {
    for (int i=1; i<MAX_TEXTURES; i++) {
        if (!g_renderer.textures[i]) {
            id desc = msg(msg(cls("MTLTextureDescriptor"), "alloc"), "init");
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setTextureType:"), 2); // 2D
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setPixelFormat:"), 70); // RGBA8Unorm
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setWidth:"), w);
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setHeight:"), h);
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setMipmapLevelCount:"), 1);
            
            id tex = ((id (*)(id, SEL, id))objc_msgSend)((id)g_renderer.device, sel_registerName("newTextureWithDescriptor:"), desc);
            g_renderer.textures[i] = (MtTexture*)tex;
            return i;
        }
    }
    return 0;
}
void r_update_texture(int id_tex, int w, int h, const void *pixels) {
    if (id_tex <= 0 || id_tex >= MAX_TEXTURES || !g_renderer.textures[id_tex]) return;
    struct { NSUInteger x, y, z; } origin = {0, 0, 0};
    struct { NSUInteger w, h, d; } size = {w, h, 1};
    struct { typeof(origin) o; typeof(size) s; } region = {origin, size};
    
    ((void (*)(id, SEL, typeof(region), NSUInteger, const void*, NSUInteger))objc_msgSend)(
        (id)g_renderer.textures[id_tex], sel_registerName("replaceRegion:mipmapLevel:withBytes:bytesPerRow:"),
        region, 0, pixels, w * 4);
}

int r_create_render_target(int w, int h) {
    for (int i=1; i<MAX_RENDER_TARGETS; i++) {
        if (!g_renderer.render_targets[i]) {
            id desc = msg(msg(cls("MTLTextureDescriptor"), "alloc"), "init");
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setTextureType:"), 2); // 2D
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setPixelFormat:"), 80); // BGRA8Unorm
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setWidth:"), w);
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setHeight:"), h);
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setMipmapLevelCount:"), 1);
            ((void (*)(id, SEL, NSUInteger))objc_msgSend)(desc, sel_registerName("setUsage:"), 1 | 4); // ShaderRead | RenderTarget
            
            id tex = ((id (*)(id, SEL, id))objc_msgSend)((id)g_renderer.device, sel_registerName("newTextureWithDescriptor:"), desc);
            g_renderer.render_targets[i] = (MtTexture*)tex;
            return i;
        }
    }
    return 0;
}
void r_destroy_render_target(int id_target) {
    if (id_target > 0 && id_target < MAX_RENDER_TARGETS && g_renderer.render_targets[id_target]) {
        mtRelease(g_renderer.render_targets[id_target]);
        g_renderer.render_targets[id_target] = NULL;
    }
}
void r_set_render_target(int id_target) {
    if (id_target == g_renderer.current_render_target) return;
    flush_geometry();
    if (g_renderer.currentEncoder) {
        mtCommandEncoderEndEncoding((MtCommandEncoder*)g_renderer.currentEncoder);
    }
    g_renderer.current_render_target = id_target;
    
    MtRenderPassDesc *passDesc = mtNewPass();
    id colorAttachments = ((id (*)(id, SEL))objc_msgSend)((id)passDesc, sel_registerName("colorAttachments"));
    id colorAttachment0 = ((id (*)(id, SEL, NSUInteger))objc_msgSend)(colorAttachments, sel_registerName("objectAtIndexedSubscript:"), 0);

    if (id_target > 0 && id_target < MAX_RENDER_TARGETS && g_renderer.render_targets[id_target]) {
        ((void (*)(id, SEL, id))objc_msgSend)(colorAttachment0, sel_registerName("setTexture:"), (id)g_renderer.render_targets[id_target]);
    } else {
        id texture = msg(g_renderer.currentDrawable, "texture");
        ((void (*)(id, SEL, id))objc_msgSend)(colorAttachment0, sel_registerName("setTexture:"), g_renderer.msaaTexture);
        ((void (*)(id, SEL, id))objc_msgSend)(colorAttachment0, sel_registerName("setResolveTexture:"), texture);
        ((void (*)(id, SEL, unsigned long))objc_msgSend)(colorAttachment0, sel_registerName("setStoreAction:"), 2);
    }
    
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(colorAttachment0, sel_registerName("setLoadAction:"), 2); // Clear
    
    struct { double red, green, blue, alpha; } clearColor = {
        g_renderer.clearColor.r / 255.0, g_renderer.clearColor.g / 255.0,
        g_renderer.clearColor.b / 255.0, g_renderer.clearColor.a / 255.0
    };
    ((void (*)(id, SEL, typeof(clearColor)))objc_msgSend)(colorAttachment0, sel_registerName("setClearColor:"), clearColor);
    
    g_renderer.currentEncoder = mtNewRenderCommandEncoder(g_renderer.currentCmdBuffer, passDesc);
    mtSetRenderState(g_renderer.currentEncoder, (id_target == 0) ? g_renderer.pipelineState_MSAA : g_renderer.pipelineState);
}
void r_set_render_target_screen(void) {
    r_set_render_target(0);
}

// Unimplemented text API
void r_draw_text(const char *text, r_Vec2 pos, r_Color color) {}
int r_get_text_width(const char *text, int len) { return 0; }
int r_get_text_height(void) { return 0; }
int r_load_font(const char *filepath, float size) { return 0; }
void r_draw_text_ex(int font_id, const char *text, r_Vec2 pos, r_Color color, float fontSize) {}
int r_get_text_width_ex(int font_id, const char *text, int len, float fontSize) { return 0; }
void r_draw_circle_outline(r_Vec2f center, float radius, r_Color color) {
    check_texture_switch(0);
    float x1 = center.x - radius, y1 = center.y - radius;
    float x2 = center.x + radius, y2 = center.y + radius;
    
    r_Vertex v[6] = {
        { x1, y1, -1, -1, color.r, color.g, color.b, color.a, 5, radius, 0, 0 },
        { x2, y1,  1, -1, color.r, color.g, color.b, color.a, 5, radius, 0, 0 },
        { x1, y2, -1,  1, color.r, color.g, color.b, color.a, 5, radius, 0, 0 },
        { x2, y1,  1, -1, color.r, color.g, color.b, color.a, 5, radius, 0, 0 },
        { x2, y2,  1,  1, color.r, color.g, color.b, color.a, 5, radius, 0, 0 },
        { x1, y2, -1,  1, color.r, color.g, color.b, color.a, 5, radius, 0, 0 }
    };
    push_vertices(v, 6);
}

void r_draw_rounded_rect_outline(r_Rect rect, float radius, r_Color color) {
    check_texture_switch(0);
    float x1 = rect.x, y1 = rect.y;
    float x2 = rect.x + rect.w, y2 = rect.y + rect.h;
    
    r_Vertex v[6] = {
        { x1, y1, -1, -1, color.r, color.g, color.b, color.a, 6, radius, rect.w, rect.h },
        { x2, y1,  1, -1, color.r, color.g, color.b, color.a, 6, radius, rect.w, rect.h },
        { x1, y2, -1,  1, color.r, color.g, color.b, color.a, 6, radius, rect.w, rect.h },
        { x2, y1,  1, -1, color.r, color.g, color.b, color.a, 6, radius, rect.w, rect.h },
        { x2, y2,  1,  1, color.r, color.g, color.b, color.a, 6, radius, rect.w, rect.h },
        { x1, y2, -1,  1, color.r, color.g, color.b, color.a, 6, radius, rect.w, rect.h }
    };
    push_vertices(v, 6);
}

void r_draw_rect_gradient(r_Rect rect, r_Color topleft, r_Color topright, r_Color bottomright, r_Color bottomleft) {
    check_texture_switch(0);
    float x1 = rect.x, y1 = rect.y;
    float x2 = rect.x + rect.w, y2 = rect.y + rect.h;
    
    r_Vertex v[6] = {
        { x1, y1, 0, 0, topleft.r, topleft.g, topleft.b, topleft.a, 0, 0, 0, 0 },
        { x2, y1, 0, 0, topright.r, topright.g, topright.b, topright.a, 0, 0, 0, 0 },
        { x1, y2, 0, 0, bottomleft.r, bottomleft.g, bottomleft.b, bottomleft.a, 0, 0, 0, 0 },
        { x2, y1, 0, 0, topright.r, topright.g, topright.b, topright.a, 0, 0, 0, 0 },
        { x2, y2, 0, 0, bottomright.r, bottomright.g, bottomright.b, bottomright.a, 0, 0, 0, 0 },
        { x1, y2, 0, 0, bottomleft.r, bottomleft.g, bottomleft.b, bottomleft.a, 0, 0, 0, 0 }
    };
    push_vertices(v, 6);
}
