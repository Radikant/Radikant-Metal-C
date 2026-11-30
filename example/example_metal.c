#include <cmt/cmt.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <objc/runtime.h>
#include <objc/message.h>
#include <CoreGraphics/CoreGraphics.h>

// Helper macros for ObjC runtime in pure C
#define msg(obj, sel) ((id (*)(id, SEL))objc_msgSend)(obj, sel_registerName(sel))
#define msg_id(obj, sel, arg1) ((id (*)(id, SEL, id))objc_msgSend)(obj, sel_registerName(sel), arg1)
#define msg_void_id(obj, sel, arg1) ((void (*)(id, SEL, id))objc_msgSend)(obj, sel_registerName(sel), arg1)
#define msg_void_bool(obj, sel, arg1) ((void (*)(id, SEL, bool))objc_msgSend)(obj, sel_registerName(sel), arg1)
#define cls(name) ((id)objc_getClass(name))

extern id NSDefaultRunLoopMode;
void *objc_autoreleasePoolPush(void);
void objc_autoreleasePoolPop(void *pool);

// --- Bouncing Balls Logic ---

#define NUM_BALLS 100

typedef struct {
    float position[2];
    float radius;
    float padding; // for 16-byte alignment
    float color[4];
} BallData;

typedef struct {
    float velocity[2];
} BallPhysics;

BallData balls[NUM_BALLS];
BallPhysics physics[NUM_BALLS];

void init_balls() {
    srand((unsigned int)time(NULL));
    for(int i = 0; i < NUM_BALLS; i++) {
        balls[i].position[0] = 400.0f + (rand() % 100 - 50);
        balls[i].position[1] = 300.0f + (rand() % 100 - 50);
        balls[i].radius = 5.0f + (rand() % 25);
        balls[i].color[0] = (rand() % 100) / 100.0f;
        balls[i].color[1] = (rand() % 100) / 100.0f;
        balls[i].color[2] = (rand() % 100) / 100.0f;
        balls[i].color[3] = 1.0f;
        
        physics[i].velocity[0] = ((rand() % 100) / 50.0f) - 1.0f;
        physics[i].velocity[1] = ((rand() % 100) / 50.0f) - 1.0f;
        physics[i].velocity[0] *= 4.0f;
        physics[i].velocity[1] *= 4.0f;
    }
}

void update_balls(float width, float height) {
    for(int i = 0; i < NUM_BALLS; i++) {
        balls[i].position[0] += physics[i].velocity[0];
        balls[i].position[1] += physics[i].velocity[1];
        
        if (balls[i].position[0] - balls[i].radius < 0) {
            balls[i].position[0] = balls[i].radius;
            physics[i].velocity[0] *= -1;
        }
        if (balls[i].position[0] + balls[i].radius > width) {
            balls[i].position[0] = width - balls[i].radius;
            physics[i].velocity[0] *= -1;
        }
        if (balls[i].position[1] - balls[i].radius < 0) {
            balls[i].position[1] = balls[i].radius;
            physics[i].velocity[1] *= -1;
        }
        if (balls[i].position[1] + balls[i].radius > height) {
            balls[i].position[1] = height - balls[i].radius;
            physics[i].velocity[1] *= -1;
        }
    }
}

// --- Shader Source ---

const char *shaderSource =
    "#include <metal_stdlib>\n"
    "using namespace metal;\n"
    "struct Ball {\n"
    "    float2 position;\n"
    "    float radius;\n"
    "    float padding;\n"
    "    float4 color;\n"
    "};\n"
    "struct VertexIn {\n"
    "    float4 position [[position]];\n"
    "    float4 color;\n"
    "    float2 uv;\n"
    "};\n"
    "vertex VertexIn vertexShader(uint vertexID [[vertex_id]],\n"
    "                             constant Ball *balls [[buffer(0)]],\n"
    "                             constant float2 &resolution [[buffer(1)]]) {\n"
    "    uint ballIndex = vertexID / 6;\n"
    "    uint vertexOfQuad = vertexID % 6;\n"
    "    Ball b = balls[ballIndex];\n"
    "    const float2 quad[6] = {\n"
    "        float2(-1.0, -1.0), float2( 1.0, -1.0), float2(-1.0,  1.0),\n"
    "        float2( 1.0, -1.0), float2( 1.0,  1.0), float2(-1.0,  1.0)\n"
    "    };\n"
    "    float2 q = quad[vertexOfQuad];\n"
    "    float2 pos = b.position + q * b.radius;\n"
    "    // normalize to clip space (-1 to 1) with bottom-left origin\n"
    "    float2 clipPos = (pos / resolution) * 2.0 - 1.0;\n"
    "    VertexIn out;\n"
    "    out.position = float4(clipPos, 0.0, 1.0);\n"
    "    out.color = b.color;\n"
    "    out.uv = q;\n"
    "    return out;\n"
    "}\n"
    "fragment float4 fragmentShader(VertexIn in [[stage_in]]) {\n"
    "    float dist = length(in.uv);\n"
    "    if (dist > 1.0) discard_fragment();\n"
    "    return in.color;\n"
    "}\n";

int main() {
    void *pool = objc_autoreleasePoolPush();
    
    // 1. App setup
    id app = msg(cls("NSApplication"), "sharedApplication");
    ((void (*)(id, SEL, long))objc_msgSend)(app, sel_registerName("setActivationPolicy:"), 0); // NSApplicationActivationPolicyRegular
    
    // 2. Window setup
    float windowWidth = 800.0f;
    float windowHeight = 600.0f;
    CGRect frame = CGRectMake(0, 0, windowWidth, windowHeight);
    unsigned long styleMask = 1 | 2 | 4 | 8; // Titled | Closable | Miniaturizable | Resizable
    id windowAlloc = msg(cls("NSWindow"), "alloc");
    id window = ((id (*)(id, SEL, CGRect, unsigned long, unsigned long, bool))objc_msgSend)(
        windowAlloc, sel_registerName("initWithContentRect:styleMask:backing:defer:"), 
        frame, styleMask, 2, false); // 2 = NSBackingStoreBuffered
    
    id titleStr = ((id (*)(id, SEL, const char*))objc_msgSend)(cls("NSString"), sel_registerName("stringWithUTF8String:"), "Radikant Metal C - Bouncing Balls");
    msg_void_id(window, "setTitle:", titleStr);
    msg(window, "center");
    
    // 3. Metal Device
    printf("Initializing Metal...\n");
    MtDevice *device = mtCreateSystemDefaultDevice();
    if (!device) {
        MtDevice **devices = mtCopyAllDevices();
        if (devices && devices[0]) device = devices[0];
    }
    if (!device) {
        printf("Failed to create Metal device.\n");
        return -1;
    }
    
    // 4. CAMetalLayer setup
    id contentView = msg(window, "contentView");
    msg_void_bool(contentView, "setWantsLayer:", true);
    
    id layer = msg(cls("CAMetalLayer"), "layer");
    msg_void_id(layer, "setDevice:", (id)device);
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(layer, sel_registerName("setPixelFormat:"), 80); // 80 = MTLPixelFormatBGRA8Unorm
    msg_void_id(contentView, "setLayer:", layer);
    
    msg_void_id(window, "makeKeyAndOrderFront:", NULL);
    ((void (*)(id, SEL, bool))objc_msgSend)(app, sel_registerName("activateIgnoringOtherApps:"), true);

    // 5. Metal Pipeline
    MtCommandQueue *cmdQueue = mtNewCommandQueue(device);
    NsError *err = NULL;
    MtLibrary *lib = mtNewLibraryWithSource(device, (char*)shaderSource, NULL, &err);
    if (!lib) {
        printf("Failed to compile shaders.\n");
        return -1;
    }
    
    MtFunction *vertFunc = mtNewFunctionWithName(lib, "vertexShader");
    MtFunction *fragFunc = mtNewFunctionWithName(lib, "fragmentShader");
    
    MtRenderDesc *pipDesc = mtNewRenderPipeline(MtPixelFormatBGRA8Unorm);
    mtSetFunc(pipDesc, vertFunc, MT_FUNC_VERT);
    mtSetFunc(pipDesc, fragFunc, MT_FUNC_FRAG);
    MtRenderPipeline *pip = mtNewRenderState(device, pipDesc, &err);
    if (!pip) {
        printf("Failed to create Render Pipeline State.\n");
        return -1;
    }
    
    init_balls();
    printf("Entering pure C render loop. Close the window to exit.\n");
    
    // 6. Run loop
    bool running = true;
    id distantPast = msg(cls("NSDate"), "distantPast");
    id defaultMode = ((id (*)(id, SEL, const char*))objc_msgSend)(cls("NSString"), sel_registerName("stringWithUTF8String:"), "kCFRunLoopDefaultMode");
    
    while (running) {
        void *loopPool = objc_autoreleasePoolPush();
        
        // Pump events
        id event = ((id (*)(id, SEL, unsigned long, id, id, bool))objc_msgSend)(
            app, sel_registerName("nextEventMatchingMask:untilDate:inMode:dequeue:"), 
            ~0UL, distantPast, defaultMode, true);
        
        if (event) {
            msg_void_id(app, "sendEvent:", event);
            msg(app, "updateWindows");
        }
        
        bool isVisible = ((bool (*)(id, SEL))objc_msgSend)(window, sel_registerName("isVisible"));
        if (!isVisible) {
            running = false;
            objc_autoreleasePoolPop(loopPool);
            break;
        }

        // Update physics
        // Note: For simplicity, using window content size.
        CGRect rect = ((CGRect (*)(id, SEL))objc_msgSend)(contentView, sel_registerName("frame"));
        update_balls(rect.size.width, rect.size.height);

        // Render
        id drawable = msg(layer, "nextDrawable");
        if (drawable) {
            id texture = msg(drawable, "texture");
            
            MtRenderPassDesc *pass = mtNewPass();
            mtPassTexture(pass, 0, (MtTexture*)texture);
            mtPassLoadAction(pass, 0, MtLoadActionClear);

            MtCommandBuffer *cmdb = mtNewCommandBuffer(cmdQueue);
            MtRenderCommandEncoder *rce = mtNewRenderCommandEncoder(cmdb, pass);
            
            mtSetRenderState(rce, pip);

            // Pass uniforms
            float resolution[2] = { rect.size.width, rect.size.height };
            mtVertexBytes(rce, balls, sizeof(balls), 0);
            mtVertexBytes(rce, resolution, sizeof(resolution), 1);

            // Draw NUM_BALLS quads (each quad is 6 vertices)
            mtDrawPrims(rce, MtPrimitiveTypeTriangle, 0, NUM_BALLS * 6);
            
            mtCommandEncoderEndEncoding((MtCommandEncoder*)rce);
            
            mtCommandBufferPresentDrawable(cmdb, (MtDrawable*)drawable);
            mtCommandBufferCommit(cmdb);
        }
        
        objc_autoreleasePoolPop(loopPool);
    }
    
    objc_autoreleasePoolPop(pool);
    return 0;
}