
uniform float time;
uniform float bobAmplitude;
uniform float bobSpeed;

void main()
{
    // Per-tile phase.
    float tilePhase = gl_Color.r * 6.2831853;

    // Position within this individual bird tile.
    float localX = gl_Color.g;
    float localY = gl_Color.b;

    // Spatially varying animation.
    float localPhase = localX * 12.0 + localY * 4.0;

    // Different horizontal positions also move at different speeds.
    float localSpeed = bobSpeed * (0.75 + localX * 0.5);

    float phase = tilePhase + localPhase;

    vec4 vertex = gl_Vertex;

    vertex.y -= sin(time * localSpeed + phase) * bobAmplitude;

    gl_Position = gl_ModelViewProjectionMatrix * vertex;

    // Preserve SFML's atlas texture coordinates.
    gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;

    // Preserve alpha.
    gl_FrontColor = vec4(1.0, 1.0, 1.0, gl_Color.a);
}
