module shadow_blinn_phong;
import basic;

struct VSOutput
{
    float4 Pos : SV_POSITION;
    float4 lightSpace;
    float3 Normal;
    float2 UV;
    float3 LightVec;
    float3 ViewVec;
    uint TexIndex;
};

[shader("vertex")]
VSOutput main(VSInput input, uniform CameraData *cam, uniform InstanceData *instance)
{
    VSOutput output;
    output.Normal = mul((float3x3)cam->view, mul((float3x3)instance->model, input.Normal));
    output.UV = input.UV;
    float4 worldPos = mul(instance->model, float4(input.Pos, 1.0));

    // Calculate view vectors required for lighting
    output.LightVec = mul((float3x3)cam->view, float3(-10.0, -10.0, -10.0));
    float4 fragPos = mul(cam->view, worldPos);
    output.Pos = mul(cam->proj, fragPos);
    output.ViewVec = -fragPos.xyz;

    output.TexIndex = instance->albedo;
    output.lightSpace = mul(cam[-1].proj, mul(cam[-1].view, worldPos));
    return output;
}

[shader("fragment")]
float4 main(VSOutput input)
{
    float3 proj_coords = input.lightSpace.xyz / input.lightSpace.w;
    proj_coords = proj_coords * 0.5 + 0.5;
    float closest_depth = textures[NonUniformResourceIndex(shadow_map_index)].Sample(proj_coords.xy).r;
    float current_depth = input.lightSpace.z;
    float in_shadow = current_depth + 0.005 > closest_depth ? 1.0 : 0.0;
    if (current_depth > 1.0)
        in_shadow = 0.0;
    float light = ambient + (1.0 - in_shadow) * blinn_phong(input.Normal, input.LightVec, input.ViewVec);
    float3 color = textures[NonUniformResourceIndex(input.TexIndex)].Sample(input.UV).rgb;
    return float4(color * light, 1.0);
}
