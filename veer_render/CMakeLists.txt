cmake_minimum_required(VERSION 3.21..4.4)

set(VEER_RENDER_SOURCES
    src/assets.cpp
    src/camera.cpp
    src/draw.cpp
    src/graphics.cpp
    src/inputs.cpp
    src/mesh.cpp
    src/render_data.cpp
    src/shader.cpp
    src/shadow_map.cpp
    src/staging_buffer_async.cpp
    src/texture.cpp
    src/timing.cpp
    src/vk_command.cpp
    src/vk_context.cpp
    src/vk_pipeline.cpp
    src/vk_swapchain.cpp
    src/vk_sync.cpp
    src/vk_utils.cpp
    src/vk_queue.cpp
    src/window.cpp

    src/buffer.cpp
    src/context.cpp
    src/device.cpp
    src/gltf.cpp
    src/image.cpp
    src/instance.cpp
    src/ktx2.cpp
    src/physical_device.cpp
    src/sampler.cpp
    src/queue.cpp
    src/wrapper.cpp
)

set(VEER_RENDER_HEADERS
    include/veer_render/assets.h
    include/veer_render/camera.h
    include/veer_render/draw.h
    include/veer_render/graphics.h
    include/veer_render/mesh.h
    include/veer_render/render_data.h
    include/veer_render/shader.h
    include/veer_render/texture.h
    include/veer_render/timing.h
    include/veer_render/shadow_map.h
    include/veer_render/static_storage_buffer.h
    include/veer_render/vk_buffer.h
    include/veer_render/vk_command.h
    include/veer_render/vk_context.h
    include/veer_render/vk_image.h
    include/veer_render/vk_pipeline.h
    include/veer_render/vk_swapchain.h
    include/veer_render/vk_sync.h
    include/veer_render/vk_utils.h
    include/veer_render/vk_ptr.h
    include/veer_render/vk_queue.h
    include/veer_render/window.h

    include/internal/asset_manager.h
    include/internal/game_clock.h
    include/internal/gltf.h
    include/internal/input_manager.h
    include/internal/ktx2.h
    include/internal/staging_buffer_async.h

    include/internal/vk/allocator.h
    include/internal/vk/buffer.h
    include/internal/vk/context.h
    include/internal/vk/device.h
    include/internal/vk/image.h
    include/internal/vk/instance.h
    include/internal/vk/physical_device.h
    include/internal/vk/sampler.h
    include/internal/vk/queue.h
    include/internal/vk/wrapper.h
)

add_library(veer_render STATIC
    ../extern/tinygltf/tiny_gltf_v3.h
    $<TARGET_OBJECTS:SDL3-static>
    $<TARGET_OBJECTS:ktx>
    $<TARGET_OBJECTS:basisu_encoder>
    $<TARGET_OBJECTS:dfdutils>
    ${VEER_RENDER_SOURCES}
    ${VEER_RENDER_HEADERS}
)

veer_target_common(veer_render)

target_include_directories(veer_render
    PRIVATE
        ../extern
        ../extern/vma/include
        ../extern/spiel
)

target_link_libraries(
    veer_render
    PUBLIC
        veer_core
        Vulkan::Vulkan
        slang::slang
    PRIVATE
        $<BUILD_LOCAL_INTERFACE:glm-header-only>
        $<BUILD_LOCAL_INTERFACE:SDL3-static>
        $<BUILD_LOCAL_INTERFACE:ktx>
)
