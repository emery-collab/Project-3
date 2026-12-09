uniform sampler2D texture;
uniform vec2 sunPosition;
uniform float sunRadius;
uniform float darkening;

void main()
{
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);

    // Distance from this pixel to the sun's screen-space centre.
    float distanceFromSun = distance(gl_FragCoord.xy, sunPosition);

    // Smooth transition near the sun's edge.
    float influence = 1.0 - smoothstep(
        sunRadius * 0.70,
        sunRadius,
        distanceFromSun
    );

    // Darken birds as they cross the sun.
    float brightness = 1.0 - darkening * influence;

    gl_FragColor = vec4(
        pixel.rgb * brightness,
        pixel.a * gl_Color.a
    );
}