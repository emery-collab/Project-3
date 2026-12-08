uniform sampler2D texture;
uniform float time;

void main()
{
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);

    // Smooth pulse between 0 and 1.
    float pulse = 0.5 + 0.5 * sin(time * 1.5);

    // Vary brightness between 0.85 and 1.15.
    float brightness = 0.85 + 0.60 * pulse;

    gl_FragColor = vec4(
        pixel.rgb * brightness,
        pixel.a
    );
}