uniform sampler2D texture;

void main()
{

    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);

    float red = dot(pixel.rgb, vec3(1, 0, 0));

    gl_FragColor = vec4(red, 0, 0, pixel.a);
}