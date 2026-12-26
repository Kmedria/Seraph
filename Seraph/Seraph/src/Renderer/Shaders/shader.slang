struct VSInput {
    float3 Pos;
    float3 Normal;
    float2 UV;
    uint texIndex;
};

Sampler2DArray rungHoltArray;

struct ShaderData {
    float4x4 projection;
    float4x4 view;
    float4x4 model[4];
    int32_t isTextured[4];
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
    nointerpolation int32_t isTextured;
    nointerpolation uint32_t texIndex;
};

[shader("vertex")]
VSOutput main(VSInput input, uniform ShaderData *shaderData, uint instanceIndex : SV_VulkanInstanceID) {
    VSOutput output;
    float4x4 modelMat = shaderData->model[instanceIndex];
    output.Normal = mul((float3x3)modelMat, input.Normal);
    output.UV = input.UV;
    output.Pos = mul(shaderData->projection, mul(shaderData->view, mul(modelMat, float4(input.Pos.xyz, 1.0))));
    output.InstanceIndex = instanceIndex;
    output.isTextured = shaderData->isTextured[instanceIndex];
    output.texIndex = input.texIndex;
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
    float3 L = normalize(- input.LightPos);
    float3 V = normalize(input.CamPos - input.FragPos);
    float3 H = normalize(L + V);
    
    float3 sunColour = float3(1.30, 1.18, 0.98); // golden light.

    if (input.isTextured > -1) {
        float4 texColour = rungHoltArray.Sample(float3(input.UV, float(input.texIndex)));
        if (texColour.a < 0.5) {discard;}
        float3 ambient = sunColour * 0.005 + texColour.rgb * 0.995;
        float3 diffuse = (max(dot(N, L), 0.0)) * sunColour * 0.05;
        float3 specular = pow(max(dot(N, H), 0.0), 32.0) * 0.12 * sunColour;
        return float4(ambient + diffuse + specular, 1.0);

    } else {
        float3 ambient = sunColour*0.1;
        float3 diffuse = (max(dot(N, L), 0.0)) * sunColour*0.1;
        float3 specular = pow(max(dot(N, H), 0.0), 32.0) * 0.12 * sunColour *0.1;
        return float4(ambient + diffuse + specular, 1.0);
    }   
}