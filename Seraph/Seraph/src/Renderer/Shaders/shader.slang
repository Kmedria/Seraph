struct VSInput {
    float3 Pos;
    float3 Normal;
    float2 UV;
};

Sampler2D textures[];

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
    nointerpolation int32_t IsTextured;
};

[shader("vertex")]
VSOutput main(VSInput input, uniform ShaderData *shaderData, uint instanceIndex : SV_VulkanInstanceID) {
    VSOutput output;
    float4x4 modelMat = shaderData->model[instanceIndex];
    output.Normal = mul((float3x3)modelMat, input.Normal);
    output.UV = input.UV;
    output.Pos = mul(shaderData->projection, mul(shaderData->view, mul(modelMat, float4(input.Pos.xyz, 1.0))));
    output.InstanceIndex = instanceIndex;
    output.IsTextured = shaderData->isTextured[instanceIndex];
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
    //float3 L = normalize(- input.LightPos);
    float3 L = normalize(float3(0.55, 0.75, 0.35));
    float3 V = normalize(input.CamPos - input.FragPos);
    float3 H = normalize(L + V); // Blinn-Phong half-vector (cleaner than reflect)

    float NdotL = dot(N, L);
    float wrap = pow(NdotL * 0.5 + 0.5, 2.0);
    float3 sunColor = float3(1.30, 1.18, 0.98); // Warm vibrant sunlight
    float3 diffuse = wrap * sunColor;

    // 2. Hemisphere sky/ground ambient (cool blue sky on top, darker warm bounce underneath)
    float hemi = N.y * 0.5 + 0.5;
    float3 skyAmbient    = float3(0.20, 0.25, 0.35); // Cool sky fill in shadows
    float3 groundAmbient = float3(0.08, 0.07, 0.06); // Darker underside shadow
    float3 ambient = lerp(groundAmbient, skyAmbient, hemi) * 1.1;

    // 3. Subtle specular edge highlight
    float3 specular = pow(max(dot(N, H), 0.0), 32.0) * 0.12 * sunColor;

    // 4. Sample albedo & boost vibrancy slightly
    float3 colour = (input.IsTextured > -1)
        ? textures[input.IsTextured].Sample(input.UV).rgb
        : float3(249.0 / 255.0, 192.0 / 255.0, 67.0 / 255.0);

    // Optional: slight saturation boost (1.15 = 15% more vibrant)
    float luma = dot(colour, float3(0.299, 0.587, 0.114));
    colour = lerp(float3(luma), colour, 1.15);

    float3 finalColor = colour * (ambient + diffuse) + specular;

// 2. Height-based street shadow (alleyways & lower streets get darker than rooftops)
// Adjust -10.0 and 60.0 to match your Rungholt Y min/max height
float heightAO = saturate((input.FragPos.y + 10.0) / 70.0);
finalColor *= lerp(0.55, 1.05, heightAO);

// 3. Atmospheric distance haze (gives massive scale across the city)
float dist = length(input.CamPos - input.FragPos);
float fogFactor = 1.0 - exp(-dist * 0.00002); // Was 0.0022 — 18x lighter!
fogFactor = clamp(fogFactor, 0.0, 0.45);     // Never let fog exceed 45% so buildings stay crisp
float3 skyHaze = float3(0.32, 0.46, 0.72);   // Deeper linear blue so ACES doesn't wash it to white
finalColor = lerp(finalColor, skyHaze, fogFactor);

float3 dNdx = ddx(N);
float3 dNdy = ddy(N);
float edgeCrease = saturate(length(dNdx) + length(dNdy));
float creaseFade = 1.0 - saturate(dist / 600.0);
finalColor *= lerp(1.0, 0.85, edgeCrease * creaseFade);

// 4. ACES Filmic Tone Mapping (gives rich, vibrant contrast)
float3 x = finalColor;
finalColor = saturate((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14));
    

    return float4(finalColor, 1.0);   
}