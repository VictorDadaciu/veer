#include "shader.h"

#include "vk_pipeline.h"

#include <veer_core/bits.h>
#include <veer_core/file.h>
#include <veer_core/log.h>

#include <slang/slang.h>
#include <slang/slang-com-ptr.h>

#include <array>
#include <cassert>
#include <vector>

namespace
{
using namespace ve;
static Slang::ComPtr<slang::IGlobalSession> slang_global_session{};
static Slang::ComPtr<slang::ISession> slang_session{};

std::vector<vk_pipeline> pipelines{};

error_code init_slang()
{
    SlangGlobalSessionDesc desc{};
    if (LEGACY_FAILED(slang::createGlobalSession(&desc, slang_global_session.writeRef())))
        return error(error_code::shader, "Failed to initialize slang global session");

    auto slang_targets{
        std::to_array<slang::TargetDesc>({{
            .format{SLANG_SPIRV},
            .profile{slang_global_session->findProfile("spirv_1_5")}
        }})
    };

    auto slang_options{
        std::to_array<slang::CompilerOptionEntry>({{
            slang::CompilerOptionName::EmitSpirvDirectly,
            {slang::CompilerOptionValueKind::Int, 1}
        }})
    };

    slang::SessionDesc slang_session_desc{
        .targets{slang_targets.data()},
        .targetCount{static_cast<SlangInt>(slang_targets.size())},
        .defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR,
        .compilerOptionEntries{slang_options.data()},
        .compilerOptionEntryCount{static_cast<uint32_t>(slang_options.size())}
    };
    if (!slang_session && LEGACY_FAILED(slang_global_session->createSession(slang_session_desc, slang_session.writeRef())))
        return error(error_code::shader, "Failed to initialize slang session");

    return error_code::success;
}

expect<Slang::ComPtr<slang::IComponentType>> link_module(Slang::ComPtr<slang::IModule> slang_module, const std::string& path)
{
    std::vector<slang::IComponentType*> components{ slang_module };
    for (int i = 0zu; i < slang_module->getDefinedEntryPointCount(); ++i)
    {
        Slang::ComPtr<slang::IEntryPoint> entry_point;
        if (LEGACY_FAILED(slang_module->getDefinedEntryPoint(i, entry_point.writeRef())))
            return std::unexpected(error(error_code::shader, "Failed to read entry point for \"{}\"", path));
        components.push_back(entry_point);
    }
    if (components.empty())
        return std::unexpected(error(error_code::shader, "No entry points/stages found in shader \"{}\"", path));

    Slang::ComPtr<slang::IComponentType> program;
    if (LEGACY_FAILED(slang_session->createCompositeComponentType(components.data(), components.size(), program.writeRef())))
        return std::unexpected(error(error_code::shader, "Failed to compose shader for \"{}\"", path));
    
    Slang::ComPtr<slang::IComponentType> linked_program;
    Slang::ComPtr<ISlangBlob> errs{};
    if (LEGACY_FAILED(program->link(linked_program.writeRef(), errs.writeRef())))
    {
        if (errs) debug(reinterpret_cast<c_string>(errs->getBufferPointer()));
        return std::unexpected(error(error_code::shader, "Failed to link shader code for \"{}\"", path));
    }
    return linked_program;
}

struct shader_info
{
    std::string code;
    VkShaderStageFlags stages;
};

expect<shader_info> load_slang_shader(const std::string& path)
{
    if (!slang_global_session) SAFE_CALL_RETURN_EXPECTED(init_slang());

    std::string SAFE_CALL_EXPECTED(code, file::read_entire_file(path))
    Slang::ComPtr<ISlangBlob> errs{};
    Slang::ComPtr<slang::IModule> slang_module{
        slang_session->loadModuleFromSourceString(
            file::stem(path).c_str(),
            file::absolute(path).c_str(),
            code.c_str(),
            errs.writeRef()
        )
    };

    if (!slang_module)
    {
        if (errs) debug(reinterpret_cast<c_string>(errs->getBufferPointer()));
        return std::unexpected(error(error_code::file_read, "Failed to compile shader file \"{}\"", path));
    }
    
    Slang::ComPtr<slang::IComponentType> SAFE_CALL_EXPECTED(linked_program, link_module(slang_module, path));

    Slang::ComPtr<ISlangBlob> spirv{};
    if (LEGACY_FAILED(linked_program->getTargetCode(0, spirv.writeRef())))
        return std::unexpected(error(error_code::shader, "Failed to get shader code for \"{}\"", path));

    shader_info ret{
        .code = std::string(reinterpret_cast<const char*>(spirv->getBufferPointer()), spirv->getBufferSize()),
        .stages = {}
    };
    
    slang::ProgramLayout* layout = linked_program->getLayout();
    for (size_t i = 0zu; i < layout->getEntryPointCount(); ++i)
        switch (layout->getEntryPointByIndex(i)->getStage())
        {
            case SLANG_STAGE_VERTEX:
                ret.stages |= VK_SHADER_STAGE_VERTEX_BIT;
                break;
            case SLANG_STAGE_FRAGMENT:
                ret.stages |= VK_SHADER_STAGE_FRAGMENT_BIT;
                break;
            default:
                break;
        }
    if ((ret.stages & VK_SHADER_STAGE_VERTEX_BIT) == 0)
        return std::unexpected(error(error_code::shader, "Shader \"{}\" does not have vertex stage", path));

    info("Loaded shader ({} stages) file: \"{}\" under name \"{}\"", layout->getEntryPointCount(), path, file::stem(path));
    return ret;
}

expect<size_t> create_pipeline(const shader_info& info)
{
    vk_pipeline pipeline{};
    SAFE_CALL_RETURN_EXPECTED(pipeline.init(info.code, info.stages));
    size_t ret = pipelines.size();
    pipelines.push_back(std::move(pipeline));
    return ret;
}

expect<size_t> create_pipeline_from_source(const std::string& path)
{
    shader_info SAFE_CALL_EXPECTED(info, load_slang_shader(path));
    return create_pipeline(info);
}
}

namespace ve::shader
{
expect<size_t> load(const std::string& path)
{
    if (!file::exists(path))
        return std::unexpected(error(error_code::file_not_exists, "Shader file \"{}\" doesn't exist", path));
    std::string extension = file::extension(path);
    info("Loading shader file at \"{}\"...", path);
    if (extension == ".slang")
    {
        return create_pipeline_from_source(path);
    }
    else
    {
        return std::unexpected(error(error_code::wrong_file_type, "Invalid shader file type \"{}\"", path));
    }
}

vk_pipeline& get(size_t index)
{
    assert(index < pipelines.size());
    return pipelines[index];
}

void destroy_all()
{
    for (auto& pipeline : pipelines)
        pipeline.destroy();
    pipelines.clear();
}
}
