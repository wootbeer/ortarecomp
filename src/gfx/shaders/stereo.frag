#version 450
// Stereoscopic 3D (F1, Display: 3D), as Descent GX does it: each eye's
// picture is the finished frame with each pixel moved sideways by how far
// away it is (the frame's depth), found back from the eye's side in three
// steps. What was drawn after the 3D view (the HUD, menus, text) is told
// apart by comparing the finished frame with the frame right after its last
// 3D draw, and stays where it is, at the screen's depth. A full-screen fade,
// flash or tint drawn after that is drawn into that copy too (renderer.c,
// flash_overlay), so the view under it keeps its depth.
//
// src: the finished picture (after the present pass); depth_tex: the 3D
// view's depth (Orta draws the view in a target of its own and stretches it
// over the screen: that target's); final_tex: the frame before the present
// pass; scene_tex: the frame with the view on it, before the HUD.
// st0: x mode (1 side by side, 2 side by side for VR, 3 red/cyan), y the
// separation (of the width), z convergence (times the distance at the
// picture's middle), w reversed depth (1); st1: x and y the depth terms
// (z_ndc = x + y / w, w the distance), z the scene snapshot is there (1);
// st2: where the view is on the screen (x0 y0 x1 y1, of
// the frame), st3: the part of its target it is drawn in (x0 y0 x1 y1), to
// read its depth there. st1.w: 1 to take the screen's plane from conv_tex.
// Mode 20 and 21 draw conv_tex's next value instead (one pixel): the
// distance found this frame, eased towards from the one before by st1.w
// (21: taken at once), so that something passing near the middle does not
// move the whole picture sideways at once and back. Mode + 10
// (PDO_STEREO_DEBUG): what is flat in magenta, the rest by its depth (near
// dark, far light).
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 2, binding = 0) uniform sampler2D src;
layout(set = 2, binding = 1) uniform sampler2D depth_tex;
layout(set = 2, binding = 2) uniform sampler2D final_tex;
layout(set = 2, binding = 3) uniform sampler2D scene_tex;
layout(set = 2, binding = 4) uniform sampler2D conv_tex;    // the screen's plane, eased (1x1)
layout(set = 3, binding = 0) uniform Stereo { vec4 st0; vec4 st1; vec4 st2; vec4 st3; };

float view_z(float d)
{
    // z_ndc = x + y / z: y is negative (nearer is lower), and so is
    // z_ndc - x; a positive z only where both agree.
    float ndc = st0.w != 0.0 ? 1.0 - d : d;
    float den = ndc - st1.x;
    float z = abs(den) > 1e-9 ? st1.y / den : 1e9;
    return z > 0.0 ? z : 1e9;
}

bool far_at(float d)
{
    return st0.w != 0.0 ? d <= 0.00001 : d >= 0.99999;
}

// Drawn after the 3D view (the HUD and the rest): no depth of its own.
bool flat_at(vec2 uv)
{
    if (st1.z == 0.0)
        return true;
    vec3 w = abs(texture(final_tex, uv).rgb - texture(scene_tex, uv).rgb);
    return max(w.r, max(w.g, w.b)) > 0.03;
}

float conv_z;

// The eyes' sideways difference there, of the picture's width.
float shift_at(vec2 uv)
{
    vec2 duv = (uv - st2.xy) / max(st2.zw - st2.xy, vec2(1e-4));
    if (any(lessThan(duv, vec2(0.0))) || any(greaterThan(duv, vec2(1.0))))
        return st0.y;               // outside the view (bars): as far as can be
    float d = texture(depth_tex, mix(st3.xy, st3.zw, duv)).r;
    if (far_at(d))
        return st0.y;               // nothing there: as far as can be
    float z = max(view_z(d), 1e-4);
    return clamp(st0.y * (1.0 - conv_z / z), -0.6 * st0.y, st0.y);
}

vec3 eye(vec2 uv, float side)
{
    if (flat_at(uv))
        return texture(src, uv).rgb;
    vec2 s = uv;
    for (int i = 0; i < 3; i++)
        s = vec2(uv.x + side * 0.5 * shift_at(s), uv.y);
    s.x = clamp(s.x, 0.0, 1.0);
    if (flat_at(s))                 // the view under the HUD is not there: as it is
        return texture(src, uv).rgb;
    return texture(src, s).rgb;
}

void main()
{
    // The screen's plane: at the distance of what is nearest around the
    // picture's middle (the dragon, mostly), times the setting; the sky
    // alone: far. An average over there put it in the distance, behind the
    // background, and the dragon came out of the screen past the limit.
    // The second nearest of a 5x5 grid, so that something small passing
    // one point (a pole, a shot) does not move the whole picture sideways.
    float z1 = 1e9, z2 = 1e9;
    for (int gy = -2; gy <= 2; gy++)
        for (int gx = -2; gx <= 2; gx++) {
            float d = texture(depth_tex, mix(st3.xy, st3.zw, vec2(0.5, 0.6) + vec2(float(gx) * 0.06, float(gy) * 0.07))).r;
            if (!far_at(d)) {
                float z = view_z(d);
                if (z < z1) {
                    z2 = z1;
                    z1 = z;
                } else if (z < z2)
                    z2 = z;
            }
        }
    float found = z2 < 1e9 ? z2 : z1 < 1e9 ? z1 : 1e9;
    if (st0.x > 19.5) {         // conv_tex's next value
        float prev = texture(conv_tex, vec2(0.5)).r;
        float next = st0.x > 20.5 || !(prev > 0.0) ? found : exp(mix(log(prev), log(found), st1.w));
        out_color = vec4(next, 0.0, 0.0, 1.0);
        return;
    }
    conv_z = (st1.w > 0.5 ? texture(conv_tex, vec2(0.5)).r : found) * st0.z;

    int mode = int(st0.x + 0.5);
    if (mode >= 10) {   // PDO_STEREO_DEBUG
        if (flat_at(v_uv))
            out_color = vec4(1.0, 0.0, 1.0, 1.0);
        else
            out_color = vec4(vec3(clamp((shift_at(v_uv) / max(st0.y, 1e-6) + 0.6) / 1.6, 0.0, 1.0)), 1.0);
        return;
    }
    if (mode == 3) {
        vec3 l = eye(v_uv, -1.0), r = eye(v_uv, 1.0);
        // Dubois's red/cyan matrices
        vec3 c = vec3(dot(l, vec3(0.437, 0.449, 0.164)) + dot(r, vec3(-0.011, -0.032, -0.007)),
                      dot(l, vec3(-0.062, -0.062, -0.024)) + dot(r, vec3(0.377, 0.761, 0.009)),
                      dot(l, vec3(-0.048, -0.050, -0.017)) + dot(r, vec3(-0.026, -0.093, 1.234)));
        out_color = vec4(clamp(c, 0.0, 1.0), 1.0);
        return;
    }
    float side = v_uv.x < 0.5 ? -1.0 : 1.0;
    vec2 uv = vec2(fract(v_uv.x * 2.0), v_uv.y);
    if (mode == 2) {    // VR: the whole picture in the eye's half, its shape kept: bars above and below
        uv.y = (v_uv.y - 0.25) * 2.0;
        if (uv.y < 0.0 || uv.y > 1.0) {
            out_color = vec4(0.0, 0.0, 0.0, 1.0);
            return;
        }
    }
    out_color = vec4(eye(uv, side), 1.0);
}
