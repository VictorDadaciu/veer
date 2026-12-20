#include <spiel/table.h>
#include <veer_core/log.h>
#include <veer_core/math_utils.h>

#include <veer_render/assets.h>
#include <veer_render/camera.h>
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

struct object
{
    glm::vec3 pos;
    [[=spl::rename("rots")]]
    glm::vec3 rot;

    [[=spl::rename("texes")]]
    uint32_t tex;
    [[=spl::rename("meshes")]]
    uint32_t mesh;
    [[=spl::rename("shaders")]]
    uint32_t shader;
};

static spl::table<object> objects;

void load_shaders()
{
    auto _ = ve::shader::load(PREFIX "tests/assets/unlit.slang");
    auto _ = ve::shader::load(PREFIX "tests/assets/phong.slang");
}

uint32_t load_asset(const std::string& path)
{
    auto res = ve::assets::load(path);
    if (!res)
        return std::numeric_limits<uint32_t>::max();
    return static_cast<uint32_t>((*res)[0].index);
}

void initialize_objects()
{
    load_shaders();
    // TODO: export with +z forward
    load_asset(PREFIX "tests/assets/dog.ktx2");
    load_asset(PREFIX "tests/assets/cone.glb");
    load_asset(PREFIX "tests/assets/box.glb");
    load_asset(PREFIX "tests/assets/bench.glb");
    for (int i = 0; i < 15; ++i)
        objects.push_back({
            .pos = glm::vec3(5.f * i, 0, 0),
            .rot = ve::constants<glm::vec3>::origin,
            .tex = 0,
            .mesh = 0,
            .shader = 0
        });
    for (size_t i = 0; i < 15; ++i)
        objects.push_back({
            .pos = glm::vec3(5.f * i, 0, 5.f),
            .rot = ve::constants<glm::vec3>::origin,
            .tex = 0,
            .mesh = 1,
            .shader = 0
        });
    for (size_t i = 0; i < 15; ++i)
        objects.push_back({
            .pos = glm::vec3(5.f * i, 0, 10.f),
            .rot = ve::constants<glm::vec3>::origin,
            .tex = 0,
            .mesh = 2,
            .shader = 1
        });
}

void run_gfx()
{
    if (ve::failed(ve::gfx::init()))
        return;
    ve::window win;
    auto _ = win.open("Arena");
    initialize_objects();
    auto cam = ve::simple_fps_camera(win.aspect_ratio()).translate_to(10.f * ve::constants<glm::vec3>::backward);

    size_t frames{};
    auto start_time = ve::time::now();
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
                    (7.5f + 10.f * ve::inputs::is_pressed(ve::keycode::left_shift)) *
                    glm::normalize(glm::mat3(cam.right(), cam.up(), cam.forward()) * glm::vec3(x, y, z))
                );
        }
        // objects move
        for (size_t i = 0zu; i != objects.count(); ++i)
        {
            auto now = ve::time::now_in_seconds();
            objects.views.pos[i].y = std::sin(now + i);
            objects.views.rots[i].y = 0.25f * now;
        }

        auto cb = ve::gfx::prepare_next_frame(win);
        if (!cb)
        {
            ve::error("Failed to prepare next frame");
            break;
        }
        ve::gfx::update_camera(cam.proj(), cam.view());

        // draw
        spl::apply<ve::gfx::draw>(objects, *cb);

        if (ve::failed(ve::gfx::end_draw(win, *cb)))
        {
            ve::error("Failed to end draw");
            break;
        }

        ve::gfx::advance_frame();
        ++frames;
    }
    ve::trace("# frames: {}", frames);
    ve::trace("Avg. frame time: {}", ve::time::duration(start_time, ve::time::now()) / frames);
    ve::trace("Avg. fps: {}", frames / ve::time::duration(start_time, ve::time::now()));
    win.close();
    ve::gfx::destroy();
}

int main()
{
    ve::log::init("arena", ve::log::level::debug);

    run_gfx();
    
    return 0;
}
