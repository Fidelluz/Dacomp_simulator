#version 330 core

in vec4 position_world;
in vec4 position_model;
in vec4 normal;
in vec2 texcoords;
in vec3 gouraud_color;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform int object_id;
uniform int ball_number;

out vec4 color;

// Paleta oficial de cores das bolas de sinuca (1 a 15)
vec3 GetPoolBallBaseColor(int num) {
    int c = (num > 8) ? (num - 8) : num;
    if (num == 8) return vec3(0.08, 0.08, 0.08); // Bola 8 Preta
    if (c == 1) return vec3(0.95, 0.80, 0.05);   // 1/9: Amarela
    if (c == 2) return vec3(0.05, 0.25, 0.85);   // 2/10: Azul
    if (c == 3) return vec3(0.88, 0.10, 0.10);   // 3/11: Vermelha
    if (c == 4) return vec3(0.45, 0.10, 0.65);   // 4/12: Roxa
    if (c == 5) return vec3(0.95, 0.42, 0.05);   // 5/13: Laranja
    if (c == 6) return vec3(0.05, 0.60, 0.20);   // 6/14: Verde
    if (c == 7) return vec3(0.55, 0.12, 0.10);   // 7/15: Marrom/Vinho
    return vec3(0.96, 0.96, 0.94);               // 0: Branca
}

void main()
{
    // Objeto 6 = Sombra Planar (Funcionalidade Extra)
    if (object_id == 6) {
        color = vec4(0.02, 0.08, 0.03, 1.0);
        return;
    }

    vec4 origin = vec4(0.0, 0.0, 0.0, 1.0);
    vec4 camera_position = inverse(view) * origin;
    vec4 light_pos = vec4(0.0, 2.8, 0.0, 1.0);

    vec4 n = normalize(normal);
    vec4 l = normalize(light_pos - position_world);
    vec4 v = normalize(camera_position - position_world);
    vec4 h = normalize(l + v); // Halfway vector para Blinn-Phong

    vec3 kd = vec3(1.0);
    vec3 ks = vec3(0.0);
    float q = 1.0;
    bool use_gouraud = false;

    if (object_id == 0) {
        // BOLAS DE SINUCA: Textura procedural UV (lisas, listradas e círculo branco) + Blinn-Phong
        vec3 base = GetPoolBallBaseColor(ball_number);
        vec3 p_local = normalize(position_model.xyz);

        if (ball_number == 0) {
            kd = vec3(0.97, 0.97, 0.94);
            // Pequena marca vermelha na bola branca para evidenciar o giro de rolamento
            if (abs(p_local.x) < 0.15 && abs(p_local.z) < 0.15 && p_local.y > 0.85)
                kd = vec3(0.85, 0.1, 0.1);
        } else if (ball_number >= 9) {
            // Bolas listradas (9 a 15): faixa colorida no equador e polos brancos
            kd = (abs(p_local.y) < 0.55) ? base : vec3(0.96, 0.96, 0.94);
        } else {
            kd = base;
        }

        // Círculo branco central onde fica o número da bola
        if (ball_number > 0 && length(p_local.xz) < 0.32 && abs(p_local.y) > 0.88) {
            kd = vec3(0.96, 0.96, 0.94);
        }

        ks = vec3(0.85, 0.85, 0.85); // Brilho especular intenso de resina polida
        q = 96.0;
    }
    else if (object_id == 1) {
        // FELTRO VERDE DA MESA: Acabamento fosco usando Lambert + Interpolação de Gouraud
        float noise = fract(sin(dot(position_world.xz * 80.0, vec2(12.9898, 78.233))) * 43758.5453);
        kd = vec3(0.06, 0.44, 0.18) + vec3(0.015 * noise);
        use_gouraud = true;
    }
    else if (object_id == 2) {
        // BORDAS DE MADEIRA ESCURA DA MESA: Veios procedurais + Blinn-Phong moderado
        float grain = 0.5 + 0.5 * sin(position_world.x * 25.0 + sin(position_world.z * 12.0) * 3.0);
        kd = mix(vec3(0.24, 0.11, 0.04), vec3(0.38, 0.18, 0.07), grain);
        ks = vec3(0.30);
        q = 32.0;
    }
    else if (object_id == 3) {
        // TACO DE SINUCA: Madeira clara com ponteira azul de giz e cabo escuro
        float t = position_model.z;
        if (t < -0.85) kd = vec3(0.1, 0.45, 0.85);       // Giz azul na ponta
        else if (t > 0.4) kd = vec3(0.15, 0.07, 0.03);   // Cabo de madeira escura
        else kd = vec3(0.82, 0.68, 0.45);                // Corpo de madeira marfim
        ks = vec3(0.40);
        q = 48.0;
    }
    else if (object_id == 4) {
        // CAÇAPAS: Cavidade escura
        kd = vec3(0.04, 0.04, 0.04);
        use_gouraud = true;
    }
   else if (object_id == 5) {
        // OBSTÁCULO DO MODO DESAFIO (COELHO DE PORCELANA DOURADA)
        kd = vec3(0.85, 0.65, 0.15);
        ks = vec3(0.90);
        q = 80.0;
    }
    else if (object_id == 7) {
        // ACABAMENTO DOURADO/LATÃO DAS CAÇAPAS (Como na Imagem 1 da especificação)
        kd = vec3(0.88, 0.72, 0.22);
        ks = vec3(0.92, 0.85, 0.55);
        q = 64.0;
    }

    vec3 rgb;
    if (use_gouraud) {
        rgb = kd * gouraud_color;
    } else {
        // Iluminação Blinn-Phong por fragmento (Interpolação de Phong)
        float lambert = max(0.0, dot(n, l));
        float blinn_phong = pow(max(0.0, dot(n, h)), q);
        vec3 ambient = vec3(0.18) * kd;
        rgb = ambient + kd * lambert + ks * blinn_phong;
    }

    color = vec4(pow(rgb, vec3(1.0 / 2.2)), 1.0);
}