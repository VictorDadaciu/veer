#pragma once

#include "inputs.h"

#include <veer_core/error_code.h>
#include <veer_core/utils.h>

#include <spiel/table.h>

#include <flat_map>

namespace ve
{
enum button_state
{
    e_just_pressed,
    e_just_released,
    e_just_double_pressed,
    e_is_pressed,
};

struct [[=spl::pluralise]] button
{
    [[=spl::rename("flags")]]
    uint8_t state_flags;
    time_point last_pressed;
    time_point last_released;
    float hold_duration;
    float double_press_duration;
};

keycode SDL_keycode_to_veer_keycode(size_t);
mouse_button SDL_mouse_button_to_veer_mouse_button(size_t);

struct input_manager
{
public:
    VEER_DECLARE_NO_COPY_NO_MOVE(input_manager);
    ~input_manager() = default;

    error_code init();
    
    size_t get_or_insert_in_keycode_map(keycode);

    std::flat_map<keycode, size_t> keycode_map;
    
    glm::vec2 mouse_rel;
    glm::vec2 mouse_abs;
    bool quit{};
    
    spl::table<button> buttons{20};

    _VEER_SINGLETON(input_manager);
};
}
