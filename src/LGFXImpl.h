#pragma once
#include "lgfx/lgfx.h"
#include "lgfx/sync.h"

typedef struct LGFXInstanceImpl
{
    void *instance;
    bool runtimeErrorChecking;
    const char **enabledInstanceExtensions;
    const char **enabledErrorCheckerExtensions;
    LGFXBackendType backend;
} LGFXInstanceImpl;

typedef struct LGFXFunctionVariableBatchTemplateImpl
{
    void *handle;
    LGFXFunctionVariableMetadata *variables;
    uint32_t variablesCount;
} LGFXFunctionVariableBatchTemplateImpl;

typedef struct LGFXFencePool
{
	LGFXFence fences[LGFX_FENCE_POOL_SIZE];
    uint32_t numFences;
} LGFXFencePool;

LGFXFence LGFXFencePool_Rent(LGFXFencePool *pool, LGFXDevice device, bool initiallySignalled);
void LGFXFencePool_Return(LGFXFencePool *pool, LGFXFence fence);

typedef struct LGFXDeviceImpl
{
    LGFXInstance instance;

    void *physicalDevice;
    void *logicalDevice;
    void *memoryAllocator;
    void *descriptorPool;

    LGFXCommandQueue graphicsQueue;
    LGFXCommandQueue computeQueue;
    LGFXCommandQueue transferQueue;
    LGFXFencePool fencePool;

    LGFXBackendType backend;
} LGFXDeviceImpl;

typedef struct LGFXCommandQueueImpl
{
    void *queue;
    Lock queueLock;
    uint32_t queueFamilyID;

    void *regularCommandPool;
    void *transientCommandPool;
    Lock commandPoolLock;

    LGFXDevice inDevice;
    LGFXFence fence;
} LGFXCommandQueueImpl;

typedef struct LGFXSwapchainFrame
{
    LGFXTexture backbufferTexture;
    LGFXTexture backDepthbuffer;

    LGFXFence fence;
    LGFXSemaphore awaitAcquireNextImage;
    LGFXSemaphore awaitRenderComplete;
} LGFXSwapchainFrame;

typedef struct LGFXSwapchainImpl
{
    bool invalidated;
    bool justCreated;

    void *windowSurface;

    void *swapchain;
    LGFXCreateWindowSurfaceFunc createSurfaceFunc;
    void *windowHandle;
    LGFXDevice device;
    //Frame and image index may not always equate when running in vsync mode
    uint32_t currentFrameIndex;
    uint32_t currentImageIndex;
    LGFXSwapchainPresentationMode presentMode;
    LGFXWindowColorSpace preferredColorSpace;
    uint32_t width;
    uint32_t height;
    
    LGFXSwapchainFrame *frameDatas;
    uint32_t backbufferTexturesCount;
} LGFXSwapchainImpl;

typedef struct LGFXFenceImpl
{
    void *fence;
    LGFXDevice device;
} LGFXFenceImpl;

typedef struct LGFXSemaphoreImpl
{
    void *semaphore;
    LGFXDevice device;
} LGFXSemaphoreImpl;

typedef struct LGFXCommandBufferImpl
{
    void *cmdBuffer;
    LGFXCommandQueue queue;
    bool begun;
} LGFXCommandBufferImpl;

typedef struct LGFXFunctionImpl
{
    void *module1;
    void *module2;
    void *pipelineLayout;

    LGFXFunctionType type;
    LGFXDevice device;
} LGFXFunctionImpl;

typedef struct LGFXShaderPipelineImpl
{
    void *handle;
    LGFXFunction function;
    LGFXDevice device;
} LGFXShaderPipelineImpl;

typedef struct LGFXSamplerStateImpl
{
    void *handle;
    LGFXDevice device;
} LGFXSamplerStateImpl;