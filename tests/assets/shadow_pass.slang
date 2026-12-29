module shadow_pass;
import basic;

[shader("vertex")]
float4 main(VSInput input, uniform CameraData *cam, uniform InstanceData *instance) : SV_Position
{
    return mul(cam->proj, mul(cam->view, mul(instance->model, float4(input.Pos, 1.0))));
}
