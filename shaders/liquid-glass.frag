#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform GlassUniforms {
    mat4 qt_Matrix;
    float qt_Opacity;
    float cornerRadius;
    float dispersion;
    float pixelSize;
    vec2 panelSize;
    vec4 surfaceColor;
    vec4 primaryColor;
    vec4 secondaryColor;
    vec4 tertiaryColor;
} glass;

vec2 cornerVector(vec2 point)
{
    return abs(point) - glass.panelSize * 0.5 + glass.cornerRadius;
}

float outlineDistance(vec2 point)
{
    vec2 edge = cornerVector(point);
    return length(max(edge, vec2(0.0))) + min(max(edge.x, edge.y), 0.0)
           - glass.cornerRadius;
}

float lightPool(vec2 uv, vec2 center, vec2 spread)
{
    vec2 offset = (uv - center) / spread;
    return exp(-dot(offset, offset));
}

vec3 material(vec2 point)
{
    vec2 uv = point / glass.panelSize + 0.5;
    vec3 color = glass.surfaceColor.rgb;
    color = mix(color, glass.primaryColor.rgb, 0.29 * lightPool(uv, vec2(0.02, -0.04), vec2(0.76, 0.37)));
    color = mix(color, glass.secondaryColor.rgb, 0.19 * lightPool(uv, vec2(0.96, 0.35), vec2(0.58, 0.49)));
    color = mix(color, glass.tertiaryColor.rgb, 0.23 * lightPool(uv, vec2(0.88, 1.05), vec2(0.64, 0.42)));

    // A narrow reflection in the glass gives the separate color samples an edge to bend.
    float distance = outlineDistance(point);
    float ribbon = exp(-abs(distance + 2.6) / 1.7);
    float lighting = 0.20 + 0.52 * lightPool(uv, vec2(0.16, 0.05), vec2(0.62, 0.37))
                          + 0.28 * lightPool(uv, vec2(1.0, 1.0), vec2(0.42, 0.55));
    return mix(color, vec3(1.0), ribbon * lighting);
}

void main()
{
    vec2 point = (qt_TexCoord0 - 0.5) * glass.panelSize;
    vec2 edge = cornerVector(point);
    float distance = outlineDistance(point);
    float coverage = 1.0 - smoothstep(-glass.pixelSize, 0.0, distance);
    if (coverage <= 0.0) {
        fragColor = vec4(0.0);
        return;
    }

    float bevel = 1.0 - smoothstep(0.0, 14.0, -distance);
    vec3 color;
    if (bevel > 0.0) {
        vec2 normal;
        if (min(edge.x, edge.y) > 0.0)
            normal = normalize(edge) * sign(point);
        else
            normal = edge.x > edge.y ? vec2(sign(point.x), 0.0) : vec2(0.0, sign(point.y));

        float curvature = smoothstep(0.0, 0.55, abs(normal.x * normal.y) * 2.0);
        vec2 center = point + normal * (1.8 * bevel * bevel);
        vec2 separation = normal * glass.dispersion * bevel * (0.13 + 0.87 * curvature);
        color = vec3(material(center + separation).r,
                     material(center).g,
                     material(center - separation).b);

        float outline = 1.0 - smoothstep(0.0, 1.15, -distance);
        float facing = dot(normal, vec2(-0.60, -0.80));
        vec3 glint = mix(glass.tertiaryColor.rgb, vec3(1.0), 0.7);
        color = mix(color, glint, outline * (0.22 + 0.52 * max(facing, 0.0)));
    } else {
        color = material(point);
    }

    float alpha = coverage * glass.qt_Opacity * mix(0.48, 0.82, bevel);
    fragColor = vec4(color * alpha, alpha);
}
