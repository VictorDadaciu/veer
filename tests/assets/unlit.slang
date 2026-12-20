struct VSInput
{
    float3 Pos;
    float3 Normal;
    float2 UV;
};

Sampler2D textures[];

struct VSOutput
{
    float4 Pos : SV_POSITION;
    float2 UV;
    uint TexIndex;
};

[shader("vertex")]
VSOutput main(VSInput input, uniform float4x4 *cam, uniform float4x4 *model, uniform uint *texID)
{
    float4x4 proj = cam[0];
    float4x4 view = cam[1];

    VSOutput output;
    output.Pos = mul(proj, mul(view, mul(*model, float4(input.Pos, 1.0))));
    output.UV = input.UV;

    output.TexIndex = *texID;
    return output;
}

[shader("fragment")]
float4 main(VSOutput input)
{
    // Sample from texture
    float3 color = textures[NonUniformResourceIndex(input.TexIndex)].Sample(input.UV).rgb;
    return float4(color, 1.0);
}
