#include <spiel/table.h>
#include <veer_core/log.h>
#include <veer_core/math_utils.h>

#include <veer_render/assets.h>
#include <veer_render/camera.h>
#include <veer_render/draw.h>
#include <veer_render/inputs.h>
#include <veer_render/mesh.h>
#include <veer_render/graphics.h>
#include <veer_render/shader.h>
#include <veer_render/texture.h>
#include <veer_render/timing.h>
#include <veer_render/window.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#if 0
#define PREFIX "../../../"
#else
#define PREFIX ""
#endif

struct [[=ve::labels::casts_shadows()]]
object
{
    [[=ve::props::position3()]]
    glm::vec3 pos;

    [[=spl::rename("rots")]]
    [[=ve::props::rotation3()]]
    glm::vec3 rot;

    [[=spl::rename("texes")]]
    uint32_t tex;
    [[=spl::rename("meshes")]]
    uint32_t mesh;
};

struct [[=ve::labels::receives_shadows()]]
terrain_patch
{
    [[=ve::props::position3()]]
    glm::vec3 pos;

    [[=spl::rename("scales")]]
    [[=ve::props::scale3()]]
    glm::vec3 scale;
};

static spl::table<object> objects;
static spl::table<terrain_patch> terrain_patches;

void load_shaders()
{
    auto _ = ve::shader::load(PREFIX "tests/assets/unlit.slang");
    auto _ = ve::shader::load(PREFIX "tests/assets/blinn_phong.slang");
    auto _ = ve::shader::load(PREFIX "tests/assets/shadow_pass.slang");
    auto _ = ve::shader::load(PREFIX "tests/assets/shadow_blinn_phong.slang");
}

uint32_t load_asset(const std::string& path)
{
    auto res = ve::assets::async_load(path);
    if (!res)
        return std::numeric_limits<uint32_t>::max();
    return static_cast<uint32_t>((*res)[0].index);
}

void initialize_objects()
{
    load_shaders();
    // TODO: export with +z forward
    load_asset(PREFIX "tests/assets/basic.ktx2");
    load_asset(PREFIX "tests/assets/dog.ktx2");
    load_asset(PREFIX "tests/assets/bowl2.ktx2");

    load_asset(PREFIX "tests/assets/plane.glb");
    load_asset(PREFIX "tests/assets/cone.glb");
    load_asset(PREFIX "tests/assets/box.glb");
    load_asset(PREFIX "tests/assets/bench.glb");
    load_asset(PREFIX "tests/assets/bowl2.gltf");
    static constexpr size_t n = 16;
    static constexpr size_t l = static_cast<size_t>(std::sqrt(n));
    for (size_t i = 0; i < n; ++i)
    {
        glm::vec3 grid = glm::vec3(i / l, 0, i % l);
        objects.push_back({
            .pos = 4.f * grid,
            .rot = ve::constants<glm::vec3>::origin,
            .tex = 2,
            .mesh = 4
        });
    }
    for (int i = 0; i < 64; ++i)
    {
        glm::vec3 grid = glm::vec3(i / 8, 0, i % 8);
        terrain_patches.push_back({
            .pos = 10.f * grid,
            .scale = glm::vec3(5.f)
        });
    }
}

void run_gfx()
{
    if (ve::failed(ve::gfx::init()))
        return;
    ve::window win;
    auto _ = win.open("Arena");
    initialize_objects();
    auto cam = ve::simple_fps_camera(win.aspect_ratio()).translate_to(10.f * ve::constants<glm::vec3>::backward + ve::constants<glm::vec3>::up);

    size_t frames{};
    auto start_time = ve::time::now();
    size_t max_objects{objects.count()};
    while (true)
    {
        ve::inputs::process();
        if (ve::inputs::quit() || ve::inputs::just_pressed(ve::keycode::escape))
            break;

        if (ve::inputs::just_double_pressed(ve::mouse_button::left))
            ve::trace("Just double-clicked mouse button left");
        if (ve::inputs::is_holding(ve::mouse_button::right))
            ve::trace("Holding right mouse button");
        
        // camera
        {
            cam.rotate_by(glm::radians(0.1f * ve::math::swapped(ve::inputs::mouse_rel())));

            int8_t x = ve::inputs::is_pressed(ve::keycode::d) - ve::inputs::is_pressed(ve::keycode::a);
            int8_t y = ve::inputs::is_pressed(ve::keycode::space) - ve::inputs::is_pressed(ve::keycode::left_ctrl);
            int8_t z = ve::inputs::is_pressed(ve::keycode::w) - ve::inputs::is_pressed(ve::keycode::s);
            if (x || y || z)
                cam.translate_by(
                    ve::time::dt() *
                    (15.f + 15.f * ve::inputs::is_pressed(ve::keycode::left_shift)) *
                    glm::normalize(glm::mat3(cam.right(), cam.up(), cam.forward()) * glm::vec3(x, y, z))
                );
        }
        
        if (ve::inputs::just_pressed(ve::mouse_button::left))
        {
            ve::trace("Adding new object");
            objects.push_back({
                .pos = cam.pos + cam.forward() * 5.f,
                .rot = ve::constants<glm::vec3>::origin,
                .tex = 2,
                .mesh = 4
            });
        }

        static float spin_speed = 0.35f;
        static float move_speed = 0.5f;
        for (size_t i = 0zu; i < objects.count(); ++i)
        {
            objects.views.rots[i].x += spin_speed * ve::time::dt();
            auto& y = objects.views.pos[i].y;
            y += move_speed * ve::time::dt();
            if (std::abs(y - 5.f) > 5.f) move_speed = -move_speed;
        }

        if (ve::failed(ve::gfx::prepare_next_frame(win)))
        {
            ve::error("Failed to prepare next frame");
            break;
        }
        cam.commit();

        spl::apply<ve::draw_blockers>(objects, win, cam);
        spl::apply<ve::draw_terrain>(terrain_patches, win, cam);
        ve::render_data::get().commit();

        if (ve::failed(ve::gfx::end_draw(win)))
        {
            ve::error("Failed to end draw");
            break;
        }

        ve::gfx::advance_frame();
        max_objects = std::max(objects.count() + terrain_patches.count(), max_objects);
        ++frames;

    }
    auto frame_time = ve::time::duration(start_time, ve::time::now()) / frames;
    ve::trace("# frames: {}", frames);
    ve::trace("Avg. frame time: {} us", 1'000'000.f * frame_time);
    ve::trace("Avg. fps: {}", 1.f / frame_time);
    ve::trace("Max rendered: {}", max_objects);
    ve::trace("Frame time / max rendered: {} us", 1'000'000.f * (frame_time / max_objects));
    win.close();
    ve::gfx::destroy();
}

int main()
{
    ve::log::init("arena", ve::log::level::debug);

    run_gfx();
    
    return 0;
}
