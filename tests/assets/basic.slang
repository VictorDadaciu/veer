module basic;

public struct VSInput
{
    public float3 Pos;
    public float3 Normal;
    public float2 UV;
};

public Sampler2D textures[];

public struct CameraData
{
    public float4x4 proj;
    public float4x4 view;
};

public struct InstanceData
{
    public float4x4 model;
    public uint albedo;
};

public float blinn_phong(float3 normal, float3 light, float3 view)
{
    float3 N = normalize(normal);
    float3 L = normalize(light);
    float3 V = normalize(view);
    float3 H = normalize(V - L);
    float diffuse = saturate(dot(N, -L));
    float specular = float(diffuse > 0.0) * pow(max(dot(N, H), 0.0), 16.0);
    return diffuse + 0.4 * specular;
}

public static float ambient = 0.02;
public static const uint shadow_map_index = 1024;
