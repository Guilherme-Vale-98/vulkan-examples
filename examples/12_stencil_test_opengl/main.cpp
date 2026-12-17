#include "VulkanBase.h"
#include "VulkanDescriptorHeap.h"
#include "VulkanSamplerHeap.h"
#include "VulkanTexture.h"
#include "VulkanCamera.h"

#include <array>
#include <vulkan/vulkan_core.h>

struct PushBlock {
    glm::mat4       mvp;
    VkDeviceAddress vertices;
    uint32_t        textureIndex;
};
static_assert(sizeof(PushBlock) == 80);

struct Vertex {
    glm::vec3 pos;
    glm::vec2 uv;
};
static_assert(sizeof(Vertex) == 20);

static const std::array<Vertex, 36> kCubeVertices{{
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}},
    {{ 0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}},
    {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}},
    {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}},
    {{-0.5f,  0.5f, -0.5f}, {0.0f, 1.0f}},
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}},

    {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.0f}},
    {{ 0.5f, -0.5f,  0.5f}, {1.0f, 0.0f}},
    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 1.0f}},
    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 1.0f}},
    {{-0.5f,  0.5f,  0.5f}, {0.0f, 1.0f}},
    {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.0f}},

    {{-0.5f,  0.5f,  0.5f}, {1.0f, 0.0f}},
    {{-0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}},
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
    {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.0f}},
    {{-0.5f,  0.5f,  0.5f}, {1.0f, 0.0f}},

    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 0.0f}},
    {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}},
    {{ 0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
    {{ 0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
    {{ 0.5f, -0.5f,  0.5f}, {0.0f, 0.0f}},
    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 0.0f}},

    {{-0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
    {{ 0.5f, -0.5f, -0.5f}, {1.0f, 1.0f}},
    {{ 0.5f, -0.5f,  0.5f}, {1.0f, 0.0f}},
    {{ 0.5f, -0.5f,  0.5f}, {1.0f, 0.0f}},
    {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.0f}},
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},

    {{-0.5f,  0.5f, -0.5f}, {0.0f, 1.0f}},
    {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}},
    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 0.0f}},
    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 0.0f}},
    {{-0.5f,  0.5f,  0.5f}, {0.0f, 0.0f}},
    {{-0.5f,  0.5f, -0.5f}, {0.0f, 1.0f}},
}};

static const std::array<Vertex, 6> kPlaneVertices{{
    {{ 5.0f, -0.5f,  5.0f}, {2.0f, 0.0f}},
    {{-5.0f, -0.5f,  5.0f}, {0.0f, 0.0f}},
    {{-5.0f, -0.5f, -5.0f}, {0.0f, 2.0f}},

    {{ 5.0f, -0.5f,  5.0f}, {2.0f, 0.0f}},
    {{-5.0f, -0.5f, -5.0f}, {0.0f, 2.0f}},
    {{ 5.0f, -0.5f, -5.0f}, {2.0f, 2.0f}},
}};

const std::array<glm::mat4, 2> cubes{
    glm::translate(glm::mat4(1.0f), glm::vec3(-1.0f, 0.0f, -1.0f)),
    glm::translate(glm::mat4(1.0f), glm::vec3( 2.0f, 0.0f,  0.0f)),
};

class StencilExample : public VulkanBase {
public:
    StencilExample() : VulkanBase(makeConfig()) {}

    ~StencilExample() override {
        if (pipeline_) vkDestroyPipeline(context().device(), pipeline_, nullptr);
        if (outlinePipeline_) vkDestroyPipeline(context().device(), outlinePipeline_, nullptr);
        if (cubePipeline_) vkDestroyPipeline(context().device(), cubePipeline_, nullptr);
    }

protected:
    void onFeatures(FeatureChain& chain) override {
        DescriptorHeap::requireFeature(chain);
    }

    std::array<VkDescriptorSetAndBindingMappingEXT, 3> mappings() {
        std::array<VkDescriptorSetAndBindingMappingEXT, 3> m{};
        for (uint32_t i = 0; i < m.size(); ++i) {
            m[i].sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_AND_BINDING_MAPPING_EXT;
            m[i].descriptorSet = 0;
            m[i].firstBinding  = i;
            m[i].bindingCount  = 1;
        }

        m[0].resourceMask = VK_SPIRV_RESOURCE_TYPE_READ_ONLY_STORAGE_BUFFER_BIT_EXT;
        m[0].source       = VK_DESCRIPTOR_MAPPING_SOURCE_PUSH_ADDRESS_EXT;
        m[0].sourceData.pushAddressOffset = offsetof(PushBlock, vertices);

        m[1].resourceMask = VK_SPIRV_RESOURCE_TYPE_UNIFORM_BUFFER_BIT_EXT;
        m[1].source       = VK_DESCRIPTOR_MAPPING_SOURCE_PUSH_DATA_EXT;
        m[1].sourceData.pushDataOffset = offsetof(PushBlock, mvp);

        m[2].resourceMask = VK_SPIRV_RESOURCE_TYPE_COMBINED_SAMPLED_IMAGE_BIT_EXT;
        m[2].source       = VK_DESCRIPTOR_MAPPING_SOURCE_HEAP_WITH_PUSH_INDEX_EXT;
        m[2].sourceData.pushIndex.pushOffset        = offsetof(PushBlock, textureIndex);
        m[2].sourceData.pushIndex.heapIndexStride   = cubeTextureSlot_.size;
        m[2].sourceData.pushIndex.samplerHeapOffset = samplerSlot_.offset;
        return m;
    }

    void onInit() override {
        camera_.setPosition({0.0f, 0.0f, 3.0f});
        camera_.setPerspective(45.0f, float(config().width) / float(config().height), 0.1f, 100.0f);

        cubeVertices_  = VulkanResources::createBufferWithData(context(), kCubeVertices.data(),
                             sizeof(kCubeVertices), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        planeVertices_ = VulkanResources::createBufferWithData(context(), kPlaneVertices.data(),
                             sizeof(kPlaneVertices), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);

        cubeTexture_  = VulkanTextures::loadRgba8(context(), "assets/metal.png",
                            TEXTURE_COLOR_SPACE::SRGB, MIP_MODE::GENERATE);
        floorTexture_ = VulkanTextures::loadRgba8(context(), "assets/marble.jpg",
                            TEXTURE_COLOR_SPACE::SRGB, MIP_MODE::GENERATE);

        heap_ = VulkanDescriptorHeap(context());
        cubeTextureSlot_  = heap_.allocate(context(), VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE);
        floorTextureSlot_ = heap_.allocate(context(), VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE);
        heap_.writeImage(cubeTextureSlot_,  cubeTexture_.viewInfo(),  cubeTexture_.layout());
        heap_.writeImage(floorTextureSlot_, floorTexture_.viewInfo(), floorTexture_.layout());

        VkSamplerCreateInfo sampler{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        sampler.magFilter    = VK_FILTER_LINEAR;
        sampler.minFilter    = VK_FILTER_LINEAR;
        sampler.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        sampler.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sampler.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sampler.maxLod       = VK_LOD_CLAMP_NONE;

        samplerHeap_ = VulkanSamplerHeap(context());
        samplerSlot_ = samplerHeap_.allocate(context());
        samplerHeap_.write(samplerSlot_, sampler);

        const auto m = mappings();

        VkStencilOpState mark{};
        mark.failOp      = VK_STENCIL_OP_KEEP;
        mark.depthFailOp = VK_STENCIL_OP_KEEP;
        mark.passOp      = VK_STENCIL_OP_REPLACE;
        mark.compareOp   = VK_COMPARE_OP_ALWAYS;
        mark.compareMask = 0xFF;
        mark.writeMask   = 0xFF;
        mark.reference   = 1;

        VkStencilOpState outside{};
        outside.failOp      = VK_STENCIL_OP_KEEP;
        outside.depthFailOp = VK_STENCIL_OP_KEEP;
        outside.passOp      = VK_STENCIL_OP_KEEP;
        outside.compareOp   = VK_COMPARE_OP_NOT_EQUAL;
        outside.compareMask = 0xFF;
        outside.writeMask   = 0x00;
        outside.reference   = 1;

        auto makePipeline = [&](const char* frag,bool depthTest, const VkStencilOpState* stencil) {
            return GraphicsPipelineBuilder(context().device())
                  .shaders(
                      VulkanPipeline::loadSpirv(shaderPath("cube.vert.spv")),
                      VulkanPipeline::loadSpirv(shaderPath(frag))
                  )
                  .colorFormat(swapchain().format())
                  .depthFormat(swapchain().depthFormat())
                  .depthTest(depthTest)
                  .configure([&](PipelineBuildContext& ctx) {
                      ctx.rendering.stencilAttachmentFormat = swapchain().depthFormat();
                      if(stencil){
                          ctx.depthStencil.stencilTestEnable = VK_TRUE;
                          ctx.depthStencil.front = *stencil;
                          ctx.depthStencil.back  = *stencil;
                      }
                      DescriptorHeap::chainMappings(ctx, m.data(), static_cast<uint32_t>(m.size()));
                  })
                  .build(VK_NULL_HANDLE);
        };
        pipeline_        = makePipeline("object.frag.spv", true, nullptr);
        cubePipeline_        = makePipeline("object.frag.spv", true, &mark);
        outlinePipeline_ = makePipeline("outline.frag.spv", false, &outside);
    }

    void onUpdate(float dt) override {
        camera_.update(dt);
    }

    void onResize(uint32_t w, uint32_t h) override {
        camera_.setAspect(float(w) / float(h));
    }

    void onEvent(const SDL_Event& event) override {
        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT) {
            SDL_SetWindowRelativeMouseMode(SDL_GetWindowFromID(event.button.windowID), true);
            looking_ = true;
        }
        if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT) {
            SDL_SetWindowRelativeMouseMode(SDL_GetWindowFromID(event.button.windowID), false);
            looking_ = false;
        }
        if (looking_ || event.type != SDL_EVENT_MOUSE_MOTION) camera_.handleEvent(event);
    }

    void draw(VkCommandBuffer cmd, const VulkanBuffer& vertices, uint32_t count,
              DescriptorSlot texture, const glm::mat4& model) {
        PushBlock pb{};
        pb.mvp          = camera_.viewProjection() * model;
        pb.vertices     = vertices.address();
        pb.textureIndex = texture.offset / texture.size;

        VkPushDataInfoEXT push{VK_STRUCTURE_TYPE_PUSH_DATA_INFO_EXT};
        push.data.address = &pb;
        push.data.size    = sizeof(pb);

        vkCmdPushDataEXT(cmd, &push);
        vkCmdDraw(cmd, count, 1, 0, 0);
    }

    void onRender(VkCommandBuffer cmd, const FrameContext& frame) override {
        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView        = frame.swapchainView;
        color.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;
        color.clearValue.color = {{0.1f, 0.6f, 0.1f, 1.0f}};

        VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        depth.imageView               = frame.depthView;
        depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depth.clearValue.depthStencil = {1.0f, 0};

        VkRenderingAttachmentInfo stencil = depth;

        VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea           = {{0, 0}, frame.extent};
        rendering.layerCount           = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments    = &color;
        rendering.pDepthAttachment     = frame.depthView ? &depth   : nullptr;
        rendering.pStencilAttachment   = frame.depthView ? &stencil : nullptr;

        vkCmdBeginRendering(cmd, &rendering);
        samplerHeap_.bind(cmd);
        heap_.bind(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
        draw(cmd, planeVertices_, 6,  floorTextureSlot_, glm::mat4(1.0f));

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, cubePipeline_);
        for(const glm::mat4& cube : cubes){
            draw(cmd, cubeVertices_, 36,  cubeTextureSlot_, cube);
        }

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, outlinePipeline_);
        for(glm::mat4 const& cube : cubes){
            draw(cmd, cubeVertices_,  36, cubeTextureSlot_,  glm::scale(cube, glm::vec3(1.1f)));
        }


        vkCmdEndRendering(cmd);
    }

private:
    static ExampleConfig makeConfig() {
        ExampleConfig cfg;
        cfg.name   = "12_stencil_test_opengl";
        cfg.title  = "12 - stencil test";
        cfg.width  = 1280;
        cfg.height = 720;
        cfg.depth  = true;
        cfg.forceValidation = true;
        cfg.stencil = true;
        return cfg;
    }

    VulkanCamera         camera_;
    bool                 looking_ = false;

    VulkanBuffer         cubeVertices_;
    VulkanBuffer         planeVertices_;
    VulkanTexture        cubeTexture_;
    VulkanTexture        floorTexture_;

    VulkanDescriptorHeap heap_;
    DescriptorSlot       cubeTextureSlot_;
    DescriptorSlot       floorTextureSlot_;
    VulkanSamplerHeap    samplerHeap_;
    SamplerSlot          samplerSlot_;

    VkPipeline           pipeline_ = VK_NULL_HANDLE;
    VkPipeline           cubePipeline_ = VK_NULL_HANDLE;
    VkPipeline           outlinePipeline_ = VK_NULL_HANDLE;
};

int main(int, char*[]) {
    StencilExample app;
    return app.run();
}
