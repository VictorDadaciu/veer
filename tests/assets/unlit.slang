module unlit;
import basic;

struct VSOutput
{
    float4 Pos : SV_POSITION;
    float2 UV;
    uint TexIndex;
};

[shader("vertex")]
VSOutput main(VSInput input, uniform CameraData *cam, uniform InstanceData *instance)
{
    VSOutput output;
    output.Pos = mul(cam->proj, mul(cam->view, mul(instance->model, float4(input.Pos, 1.0))));
    output.UV = input.UV;

    output.TexIndex = instance->albedo;
    return output;
}

[shader("fragment")]
float4 main(VSOutput input)
{
    // Sample from texture
    float3 color = textures[NonUniformResourceIndex(input.TexIndex)].Sample(input.UV).rgb;
    return float4(color, 1.0);
}
