struct VSInput {
    float3 Pos;
    float3 Normal;
    float2 UV;
};

//Sampler2D textures[];

struct ShaderData {
    float4x4 projection;
    float4x4 view;
    float4x4 model[4];
    float4 lightPos;
    float3 camPos;
};

struct VSOutput {
    float4 Pos : SV_POSITION;
    float3 Normal;
    float2 UV;
    float3 FragPos;
    float3 LightPos;
    float3 CamPos;
    uint32_t InstanceIndex;
};

[shader("vertex")]
VSOutput main(VSInput input, uniform ShaderData *shaderData, uint instanceIndex : SV_VulkanInstanceID) {
    VSOutput output;
    float4x4 modelMat = shaderData->model[instanceIndex];
    output.Normal = mul((float3x3)modelMat, input.Normal);
    output.UV = input.UV;
    output.Pos = mul(shaderData->projection, mul(shaderData->view, mul(modelMat, float4(input.Pos.xyz, 1.0))));
    output.InstanceIndex = instanceIndex;
    // Calculate view vectors required for lighting
    output.FragPos = mul(modelMat, float4(input.Pos.xyz, 1.0)).xyz;
    output.LightPos = shaderData->lightPos.xyz;
    output.CamPos = shaderData->camPos;
    return output;
}

[shader("fragment")]
float4 main(VSOutput input) {
    // Phong lighting
    float3 N = normalize(input.Normal);
    float3 L = normalize(input.LightPos - input.FragPos);
    float3 V = normalize(input.CamPos - input.FragPos);
    float3 R = reflect(-L, N);
    float3 diffuse = max(dot(N, L), 0.0025);
    float3 specular = pow(max(dot(R, V), 0.0), 128.0) * 0.75;
    // Sample from texture
    //float3 color = textures[NonUniformResourceIndex(input.InstanceIndex)].Sample(input.UV).rgb;
    float3 colour = float3(249/255.0, 192/255.0, 67/255.0);
    return float4(diffuse * colour.rgb + specular, 1.0);
}