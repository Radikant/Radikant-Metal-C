#include <cmt/cmt.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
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

#include "../SRC/dimensions.h"

// --- Geometry ---

typedef struct {
    float position[3];
    float pad;
    float color[4];
} Vertex;

Vertex cubeVertices[] = {
    // Front face
    {{-1.0f, -1.0f, -1.0f}, 0.0f, {1.0f, 0.0f, 0.0f, 1.0f}},
    {{ 1.0f, -1.0f, -1.0f}, 0.0f, {0.0f, 1.0f, 0.0f, 1.0f}},
    {{ 1.0f,  1.0f, -1.0f}, 0.0f, {0.0f, 0.0f, 1.0f, 1.0f}},
    {{-1.0f, -1.0f, -1.0f}, 0.0f, {1.0f, 0.0f, 0.0f, 1.0f}},
    {{ 1.0f,  1.0f, -1.0f}, 0.0f, {0.0f, 0.0f, 1.0f, 1.0f}},
    {{-1.0f,  1.0f, -1.0f}, 0.0f, {1.0f, 1.0f, 0.0f, 1.0f}},
    
    // Back face
    {{-1.0f, -1.0f,  1.0f}, 0.0f, {1.0f, 0.0f, 1.0f, 1.0f}},
    {{-1.0f,  1.0f,  1.0f}, 0.0f, {0.0f, 1.0f, 1.0f, 1.0f}},
    {{ 1.0f,  1.0f,  1.0f}, 0.0f, {1.0f, 1.0f, 1.0f, 1.0f}},
    {{-1.0f, -1.0f,  1.0f}, 0.0f, {1.0f, 0.0f, 1.0f, 1.0f}},
    {{ 1.0f,  1.0f,  1.0f}, 0.0f, {1.0f, 1.0f, 1.0f, 1.0f}},
    {{ 1.0f, -1.0f,  1.0f}, 0.0f, {0.0f, 0.0f, 0.0f, 1.0f}},
    
    // Top face
    {{-1.0f,  1.0f, -1.0f}, 0.0f, {1.0f, 1.0f, 0.0f, 1.0f}},
    {{ 1.0f,  1.0f, -1.0f}, 0.0f, {0.0f, 0.0f, 1.0f, 1.0f}},
    {{ 1.0f,  1.0f,  1.0f}, 0.0f, {1.0f, 1.0f, 1.0f, 1.0f}},
    {{-1.0f,  1.0f, -1.0f}, 0.0f, {1.0f, 1.0f, 0.0f, 1.0f}},
    {{ 1.0f,  1.0f,  1.0f}, 0.0f, {1.0f, 1.0f, 1.0f, 1.0f}},
    {{-1.0f,  1.0f,  1.0f}, 0.0f, {0.0f, 1.0f, 1.0f, 1.0f}},
    
    // Bottom face
    {{-1.0f, -1.0f, -1.0f}, 0.0f, {1.0f, 0.0f, 0.0f, 1.0f}},
    {{-1.0f, -1.0f,  1.0f}, 0.0f, {1.0f, 0.0f, 1.0f, 1.0f}},
    {{ 1.0f, -1.0f,  1.0f}, 0.0f, {0.0f, 0.0f, 0.0f, 1.0f}},
    {{-1.0f, -1.0f, -1.0f}, 0.0f, {1.0f, 0.0f, 0.0f, 1.0f}},
    {{ 1.0f, -1.0f,  1.0f}, 0.0f, {0.0f, 0.0f, 0.0f, 1.0f}},
    {{ 1.0f, -1.0f, -1.0f}, 0.0f, {0.0f, 1.0f, 0.0f, 1.0f}},
    
    // Left face
    {{-1.0f, -1.0f,  1.0f}, 0.0f, {1.0f, 0.0f, 1.0f, 1.0f}},
    {{-1.0f, -1.0f, -1.0f}, 0.0f, {1.0f, 0.0f, 0.0f, 1.0f}},
    {{-1.0f,  1.0f, -1.0f}, 0.0f, {1.0f, 1.0f, 0.0f, 1.0f}},
    {{-1.0f, -1.0f,  1.0f}, 0.0f, {1.0f, 0.0f, 1.0f, 1.0f}},
    {{-1.0f,  1.0f, -1.0f}, 0.0f, {1.0f, 1.0f, 0.0f, 1.0f}},
    {{-1.0f,  1.0f,  1.0f}, 0.0f, {0.0f, 1.0f, 1.0f, 1.0f}},
    
    // Right face
    {{ 1.0f, -1.0f, -1.0f}, 0.0f, {0.0f, 1.0f, 0.0f, 1.0f}},
    {{ 1.0f, -1.0f,  1.0f}, 0.0f, {0.0f, 0.0f, 0.0f, 1.0f}},
    {{ 1.0f,  1.0f,  1.0f}, 0.0f, {1.0f, 1.0f, 1.0f, 1.0f}},
    {{ 1.0f, -1.0f, -1.0f}, 0.0f, {0.0f, 1.0f, 0.0f, 1.0f}},
    {{ 1.0f,  1.0f,  1.0f}, 0.0f, {1.0f, 1.0f, 1.0f, 1.0f}},
    {{ 1.0f,  1.0f, -1.0f}, 0.0f, {0.0f, 0.0f, 1.0f, 1.0f}}
};

// --- Shader Source ---

const char *shaderSource =
    "#include <metal_stdlib>\n"
    "using namespace metal;\n"
    "struct VertexIn {\n"
    "    packed_float3 position;\n"
    "    float4 color;\n"
    "};\n"
    "struct VertexOut {\n"
    "    float4 position [[position]];\n"
    "    float4 color;\n"
    "};\n"
    "struct Uniforms {\n"
    "    float4x4 mvp;\n"
    "};\n"
    "vertex VertexOut vertexShader(uint vertexID [[vertex_id]],\n"
    "                             constant VertexIn *vertices [[buffer(0)]],\n"
    "                             constant Uniforms &u [[buffer(1)]]) {\n"
    "    VertexOut out;\n"
    "    out.position = u.mvp * float4(vertices[vertexID].position, 1.0);\n"
    "    out.color = vertices[vertexID].color;\n"
    "    return out;\n"
    "}\n"
    "fragment float4 fragmentShader(VertexOut in [[stage_in]]) {\n"
    "    return in.color;\n"
    "}\n";

int main() {
    void *pool = objc_autoreleasePoolPush();
    
    // 1. App setup
    id app = msg(cls("NSApplication"), "sharedApplication");
    ((void (*)(id, SEL, long))objc_msgSend)(app, sel_registerName("setActivationPolicy:"), 0); 
    
    // 2. Window setup
    float windowWidth = 800.0f;
    float windowHeight = 600.0f;
    CGRect frame = CGRectMake(0, 0, windowWidth, windowHeight);
    unsigned long styleMask = 1 | 2 | 4 | 8; // Titled | Closable | Miniaturizable | Resizable
    id windowAlloc = msg(cls("NSWindow"), "alloc");
    id window = ((id (*)(id, SEL, CGRect, unsigned long, unsigned long, bool))objc_msgSend)(
        windowAlloc, sel_registerName("initWithContentRect:styleMask:backing:defer:"), 
        frame, styleMask, 2, false);
    
    id titleStr = ((id (*)(id, SEL, const char*))objc_msgSend)(cls("NSString"), sel_registerName("stringWithUTF8String:"), "Radikant Metal C - 3D Cube");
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
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(layer, sel_registerName("setPixelFormat:"), 80); // BGRA8Unorm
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
    
    // Configure depth attachment format for the pipeline
    ((void (*)(id, SEL, unsigned long))objc_msgSend)((id)pipDesc, sel_registerName("setDepthAttachmentPixelFormat:"), 252); // MTLPixelFormatDepth32Float
    
    MtRenderPipeline *pip = mtNewRenderState(device, pipDesc, &err);
    if (!pip) {
        printf("Failed to create Render Pipeline State.\n");
        return -1;
    }
    
    // Depth Stencil State
    id dsDesc = msg(msg(cls("MTLDepthStencilDescriptor"), "alloc"), "init");
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(dsDesc, sel_registerName("setDepthCompareFunction:"), 1); // MTLCompareFunctionLess
    ((void (*)(id, SEL, bool))objc_msgSend)(dsDesc, sel_registerName("setDepthWriteEnabled:"), true);
    id depthStencilState = ((id (*)(id, SEL, id))objc_msgSend)((id)device, sel_registerName("newDepthStencilStateWithDescriptor:"), dsDesc);
    
    printf("Entering pure C 3D render loop. Close the window to exit.\n");
    
    // 6. Run loop
    bool running = true;
    id distantPast = msg(cls("NSDate"), "distantPast");
    id defaultMode = ((id (*)(id, SEL, const char*))objc_msgSend)(cls("NSString"), sel_registerName("stringWithUTF8String:"), "kCFRunLoopDefaultMode");
    
    id depthTexture = NULL;
    unsigned long currentDepthWidth = 0;
    unsigned long currentDepthHeight = 0;
    
    float angle = 0.0f;
    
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

        CGRect rect = ((CGRect (*)(id, SEL))objc_msgSend)(contentView, sel_registerName("frame"));
        double scale = ((double (*)(id, SEL))objc_msgSend)(window, sel_registerName("backingScaleFactor"));
        
        CGSize drawableSize = { rect.size.width * scale, rect.size.height * scale };
        if (drawableSize.width <= 0) drawableSize.width = 1;
        if (drawableSize.height <= 0) drawableSize.height = 1;
        
        ((void (*)(id, SEL, double))objc_msgSend)(layer, sel_registerName("setContentsScale:"), scale);
        ((void (*)(id, SEL, CGSize))objc_msgSend)(layer, sel_registerName("setDrawableSize:"), drawableSize);

        // Manage Depth Texture
        if (!depthTexture || currentDepthWidth != drawableSize.width || currentDepthHeight != drawableSize.height) {
            if (depthTexture) ((void (*)(id, SEL))objc_msgSend)(depthTexture, sel_registerName("release"));
            id desc = msg(msg(cls("MTLTextureDescriptor"), "alloc"), "init");
            ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setTextureType:"), 2); // MTLTextureType2D
            ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setPixelFormat:"), 252); // MTLPixelFormatDepth32Float
            ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setWidth:"), drawableSize.width);
            ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setHeight:"), drawableSize.height);
            ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setUsage:"), 1); // MTLTextureUsageRenderTarget
            ((void (*)(id, SEL, unsigned long))objc_msgSend)(desc, sel_registerName("setStorageMode:"), 2); // MTLStorageModePrivate
            
            depthTexture = ((id (*)(id, SEL, id))objc_msgSend)((id)device, sel_registerName("newTextureWithDescriptor:"), desc);
            currentDepthWidth = drawableSize.width;
            currentDepthHeight = drawableSize.height;
            ((void (*)(id, SEL))objc_msgSend)(desc, sel_registerName("release"));
        }

        // Render
        id drawable = msg(layer, "nextDrawable");
        if (drawable) {
            id texture = msg(drawable, "texture");
            
            MtRenderPassDesc *pass = mtNewPass();
            mtPassTexture(pass, 0, (MtTexture*)texture);
            mtPassLoadAction(pass, 0, MtLoadActionClear);
            
            // Clear color
            id colorAttachments = ((id (*)(id, SEL))objc_msgSend)((id)pass, sel_registerName("colorAttachments"));
            id colorAttachment0 = ((id (*)(id, SEL, unsigned long))objc_msgSend)(colorAttachments, sel_registerName("objectAtIndexedSubscript:"), 0);
            struct { double r,g,b,a; } clearColor = {0.1, 0.1, 0.15, 1.0};
            ((void (*)(id, SEL, typeof(clearColor)))objc_msgSend)(colorAttachment0, sel_registerName("setClearColor:"), clearColor);
            
            // Depth attachment setup
            id depthAttachment = ((id (*)(id, SEL))objc_msgSend)((id)pass, sel_registerName("depthAttachment"));
            ((void (*)(id, SEL, id))objc_msgSend)(depthAttachment, sel_registerName("setTexture:"), depthTexture);
            ((void (*)(id, SEL, unsigned long))objc_msgSend)(depthAttachment, sel_registerName("setLoadAction:"), 2); // MTLLoadActionClear
            ((void (*)(id, SEL, unsigned long))objc_msgSend)(depthAttachment, sel_registerName("setStoreAction:"), 0); // MTLStoreActionDontCare
            ((void (*)(id, SEL, double))objc_msgSend)(depthAttachment, sel_registerName("setClearDepth:"), 1.0);

            MtCommandBuffer *cmdb = mtNewCommandBuffer(cmdQueue);
            MtRenderCommandEncoder *rce = mtNewRenderCommandEncoder(cmdb, pass);
            
            mtSetRenderState(rce, pip);
            ((void (*)(id, SEL, id))objc_msgSend)((id)rce, sel_registerName("setDepthStencilState:"), depthStencilState);
            
            // Math
            angle += 0.02f;
            float aspect = (float)drawableSize.width / (float)drawableSize.height;
            simd_float4x4 proj = dim_mat4_perspective(1.047f, aspect, 0.1f, 100.0f); // 60 deg fov
            simd_float4x4 trans = dim_mat4_translate(0.0f, 0.0f, 5.0f); // move camera back
            simd_float4x4 rot = dim_mat4_mul(dim_mat4_rotate_y(angle), dim_mat4_rotate_x(angle * 0.5f));
            simd_float4x4 model = dim_mat4_mul(trans, rot);
            simd_float4x4 mvp = dim_mat4_mul(proj, model);
            
            mtVertexBytes(rce, cubeVertices, sizeof(cubeVertices), 0);
            mtVertexBytes(rce, &mvp, sizeof(mvp), 1);

            // Draw a cube with 36 vertices (12 triangles)
            mtDrawPrims(rce, MtPrimitiveTypeTriangle, 0, 36);
            
            mtCommandEncoderEndEncoding((MtCommandEncoder*)rce);
            
            mtCommandBufferPresentDrawable(cmdb, (MtDrawable*)drawable);
            mtCommandBufferCommit(cmdb);
        }
        
        objc_autoreleasePoolPop(loopPool);
    }
    
    objc_autoreleasePoolPop(pool);
    return 0;
}