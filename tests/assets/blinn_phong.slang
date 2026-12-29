module blinn_phong;
import basic;

struct VSOutput
{
    float4 Pos : SV_POSITION;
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
    float4 fragPos = mul(cam->view, mul(instance->model, float4(input.Pos, 1.0)));
    output.Pos = mul(cam->proj, fragPos);

    // Calculate view vectors required for lighting
    output.LightVec = mul((float3x3)cam->view, float3(-10.0, -10.0, -10.0));
    output.ViewVec = -fragPos.xyz;

    output.TexIndex = instance->albedo;
    return output;
}

[shader("fragment")]
float4 main(VSOutput input)
{
    float3 color = textures[NonUniformResourceIndex(input.TexIndex)].Sample(input.UV).rgb;
    float light = blinn_phong(input.Normal, input.LightVec, input.ViewVec);
    return float4(color * light, 1.0);
}
