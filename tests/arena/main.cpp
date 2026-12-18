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

struct object
{
    glm::vec3 pos;
    [[=spl::rename("texes")]]
    uint8_t tex;
    [[=spl::rename("meshes")]]
    uint8_t mesh;
    [[=spl::rename("shaders")]]
    uint8_t shader;
};

static spl::table<object> objects;

uint8_t load_shader()
{
    auto res = ve::shader::load("tests/assets/simple_model.slang");
    if (!res)
        return std::numeric_limits<uint8_t>::max();
    return static_cast<uint8_t>(*res);
}

uint8_t load_asset(const std::string& path)
{
    auto res = ve::assets::load(path);
    if (!res)
        return std::numeric_limits<uint8_t>::max();
    return static_cast<uint8_t>((*res)[0].index);
}

void initialize_objects()
{
    load_shader();
    // TODO: export with +z forward
    load_asset("tests/assets/dog.ktx2");
    load_asset("tests/assets/cone.glb");
    load_asset("tests/assets/box.glb");
    load_asset("tests/assets/bench.glb");
    objects.reserve(9zu);
    for (int i = 0; i < 3; ++i)
        objects.push_back({
            .pos = glm::vec3(4.5f * (i - 3), 0, 0),
            .tex = 0,
            .mesh = 0,
            .shader = 0
        });
    for (size_t i = 0; i < 3; ++i)
        objects.push_back({
            .pos = glm::vec3(4.5f * i, 0, 0),
            .tex = 0,
            .mesh = 1,
            .shader = 0
        });
    for (size_t i = 0; i < 3; ++i)
        objects.push_back({
            .pos = glm::vec3(4.5f * i + 13.5f, 0, 0),
            .tex = 0,
            .mesh = 2,
            .shader = 0
        });
}

static void handle_cam(ve::simple_fps_camera& cam)
{
    cam.rotate_by(glm::radians(0.1f * ve::math::swapped(ve::inputs::mouse_rel())));

    int8_t x = ve::inputs::is_pressed(ve::keycode::d) - ve::inputs::is_pressed(ve::keycode::a);
    int8_t y = ve::inputs::is_pressed(ve::keycode::space) - ve::inputs::is_pressed(ve::keycode::c);
    int8_t z = ve::inputs::is_pressed(ve::keycode::w) - ve::inputs::is_pressed(ve::keycode::s);
    if (!x && !y && !z) return;
    cam.translate_by(
        ve::time::dt() *
        (7.5f + 10.f * ve::inputs::is_pressed(ve::keycode::left_shift)) *
        glm::normalize(glm::mat3(cam.right(), cam.up(), cam.forward()) * glm::vec3(x, y, z))
    );
}

static void handle_objects(ve::pipeline_frame_data& frame_data)
{
    frame_data.model.resize(objects.count());
    for (size_t i = 0zu; i != objects.count(); ++i)
    {
        auto& pos = objects.views.pos[i];
        pos.y = std::sin(ve::time::now_in_seconds() + i);
        auto& model = frame_data.model[i];
        model.transform = glm::rotate(glm::translate(glm::mat4(1), pos), 0.25f * ve::time::now_in_seconds(), ve::constants<glm::vec3>::up);
        model.tex_index = objects.views.texes[i];
    }
    frame_data.model.commit();
}

void run_gfx()
{
    if (!ve::failed(ve::gfx::init()))
    {
        ve::window win;
        auto _ = win.open("Arena");
        initialize_objects();
        auto cam = ve::simple_fps_camera(win.aspect_ratio()).translate_to(10.f * ve::constants<glm::vec3>::backward);

        // TODO: actually handle correctly
        auto& pipeline = ve::shader::get(0);
        auto& tex = ve::assets::texture(0);

        size_t frames{};
        auto start_time = ve::time::now();
        while (true) // TODO: handle loop better
        {
            ve::inputs::process();
            if (ve::inputs::quit() || ve::inputs::just_pressed(ve::keycode::escape))
                break;

            if (ve::inputs::just_double_pressed(ve::mouse_button::left))
                ve::trace("Just double-clicked mouse button left");
            if (ve::inputs::is_holding(ve::mouse_button::right))
                ve::trace("Holding right mouse button");
            
            auto& frame_data = pipeline.current_frame();
            handle_cam(cam);
            frame_data.globals.resize(1);
            frame_data.globals[0].view = cam.view();
            frame_data.globals[0].proj = cam.proj();
            frame_data.globals.commit();
            handle_objects(frame_data);

            auto cb = ve::gfx::begin_draw(win);
            if (!cb)
            {
                ve::error("Failed to begin draw");
                break;
            }
            cb->bind_pipeline(pipeline);
            cb->bind_texture(tex, pipeline.layout);

            cb->push_constants(pipeline.layout, VK_SHADER_STAGE_VERTEX_BIT, &frame_data.globals.address);

            size_t i = 0zu;
            for (auto mesh : objects.views.meshes)
            {
                auto address = frame_data.model.address + i++ * sizeof(ve::model_data);
                cb->push_constants(pipeline.layout, VK_SHADER_STAGE_VERTEX_BIT, &address, sizeof(VkDeviceAddress));
                cb->draw_mesh(ve::assets::mesh(mesh));
            }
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
}

int main()
{
    ve::log::init("arena", ve::log::level::debug);

    run_gfx();
    
    return 0;
}
