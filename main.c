#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <io/pad.h>
#include <sysutil/sysutil.h>
#include <tiny3d.h>
#include <matrix.h>

#include "assets_data.h"

#define PI_F 3.14159265f

static volatile int app_running = 1;

static void sys_callback(uint64_t status, uint64_t param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) {
        app_running = 0;
    }
}

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float norm_axis(uint16_t raw) {
    float v = ((float)raw - 128.0f) / 127.0f;
    if (fabsf(v) < 0.14f) return 0.0f;
    return clampf(v, -1.0f, 1.0f);
}

static float lerp_angle(float a, float b, float t) {
    float diff = fmodf(b - a + PI_F, 2.0f * PI_F);
    if (diff < 0.0f) diff += 2.0f * PI_F;
    diff -= PI_F;
    return a + diff * t;
}

static void draw_mesh(const MeshVertex *verts, int n_verts, const uint16_t *indices, int n_tris, int use_tex) {
    (void)n_verts;
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    int total = n_tris * 3;
    for (int i = 0; i < total; i++) {
        const MeshVertex *v = &verts[indices[i]];
        tiny3d_VertexPos(v->x, v->y, v->z);
        if (use_tex) {
            tiny3d_VertexFcolor(1.0f, 1.0f, 1.0f, 1.0f);
            tiny3d_VertexTexture(v->u, v->v);
        } else {
            tiny3d_VertexFcolor(v->r, v->g, v->b, 1.0f);
            tiny3d_VertexTexture(0.5f, 0.5f);
        }
    }
    tiny3d_End();
}

static void draw_box(float cx, float cy, float cz, float sx, float sy, float sz, float r, float g, float b) {
    float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    float x0 = cx - hx, x1 = cx + hx;
    float y0 = cy - hy, y1 = cy + hy;
    float z0 = cz - hz, z1 = cz + hz;

    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    // Top
    tiny3d_VertexPos(x0, y1, z0); tiny3d_VertexFcolor(r, g, b, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y1, z1); tiny3d_VertexFcolor(r, g, b, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y1, z1); tiny3d_VertexFcolor(r, g, b, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y1, z0); tiny3d_VertexFcolor(r, g, b, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y1, z1); tiny3d_VertexFcolor(r, g, b, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y1, z0); tiny3d_VertexFcolor(r, g, b, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);

    // Front (+Z)
    float fr = r * 0.85f, fg = g * 0.85f, fb = b * 0.85f;
    tiny3d_VertexPos(x0, y0, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y0, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y1, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y0, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y1, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y1, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);

    // Back (-Z)
    tiny3d_VertexPos(x1, y0, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y0, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y1, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y0, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y1, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y1, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);

    // Right (+X)
    float sr = r * 0.70f, sg = g * 0.70f, sb = b * 0.70f;
    tiny3d_VertexPos(x1, y0, z1); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y0, z0); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y1, z0); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y0, z1); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y1, z0); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x1, y1, z1); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);

    // Left (-X)
    tiny3d_VertexPos(x0, y0, z0); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y0, z1); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y1, z1); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y0, z0); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y1, z1); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_VertexPos(x0, y1, z0); tiny3d_VertexFcolor(sr, sg, sb, 1.0f); tiny3d_VertexTexture(0.5f, 0.5f);
    tiny3d_End();
}

static void draw_world_ground(void) {
    // Main asphalt ground
    draw_box(0.0f, -0.25f, 0.0f, 160.0f, 0.5f, 160.0f, 0.22f, 0.24f, 0.28f);
    // Main road strip
    draw_box(-8.0f, 0.01f, 0.0f, 10.0f, 0.02f, 150.0f, 0.14f, 0.15f, 0.18f);
    // Dashed center line
    for (int z = -70; z <= 70; z += 10) {
        draw_box(-8.0f, 0.025f, (float)z, 0.35f, 0.02f, 4.5f, 0.92f, 0.78f, 0.20f);
    }
    // Cross road
    draw_box(0.0f, 0.012f, 0.0f, 150.0f, 0.02f, 10.0f, 0.14f, 0.15f, 0.18f);

    // Stylized Vice/Miami city blocks around perimeter
    draw_box(24.0f, 8.0f, -24.0f, 14.0f, 16.0f, 14.0f, 0.85f, 0.45f, 0.55f);
    draw_box(24.0f, 12.0f, 22.0f, 12.0f, 24.0f, 12.0f, 0.35f, 0.72f, 0.82f);
    draw_box(-30.0f, 10.0f, -28.0f, 16.0f, 20.0f, 14.0f, 0.90f, 0.72f, 0.45f);
    draw_box(-30.0f, 7.0f, 26.0f, 14.0f, 14.0f, 16.0f, 0.55f, 0.50f, 0.80f);
    draw_box(0.0f, 14.0f, -48.0f, 22.0f, 28.0f, 12.0f, 0.42f, 0.78f, 0.65f);
    draw_box(0.0f, 9.0f, 48.0f, 20.0f, 18.0f, 12.0f, 0.82f, 0.55f, 0.38f);
}

int main(void) {
    tiny3d_Init(1024 * 1024);
    ioPadInit(7);
    sysUtilRegisterCallback(0, sys_callback, NULL);

    // Upload Car Texture (256x256 A8R8G8B8)
    uint32_t *car_tex_mem = (uint32_t *)tiny3d_AllocTexture(CAR_TEX_W * CAR_TEX_H * 4);
    memcpy(car_tex_mem, car_tex_argb, CAR_TEX_W * CAR_TEX_H * 4);
    uint32_t car_tex_off = tiny3d_TextureOffset(car_tex_mem);

    // Upload 1x1 White Texture for untextured meshes
    uint32_t *white_tex_mem = (uint32_t *)tiny3d_AllocTexture(16);
    white_tex_mem[0] = 0xFFFFFFFFU;
    uint32_t white_tex_off = tiny3d_TextureOffset(white_tex_mem);

    // Game State (matching main.tscn initial positions)
    float player_x = 0.0f, player_y = 0.0f, player_z = 0.0f;
    float player_vy = 0.0f;
    float player_yaw = 0.0f;
    int on_ground = 1;

    float car_x = -8.0f, car_y = 0.0f, car_z = 0.0f;
    float car_yaw = 0.0f;
    float car_speed = 0.0f;
    float car_steer = 0.0f;

    float jack_x = 8.0f, jack_y = 0.0f, jack_z = -8.0f;
    float jack_yaw = -0.6f;

    int in_car = 0;
    float cam_yaw = 0.0f;
    float cam_pitch = 0.30f;

    int prev_tri = 0;
    int prev_cross = 0;
    float time_acc = 0.0f;
    const float dt = 1.0f / 60.0f;

    padInfo padinfo;
    padData paddata;
    memset(&paddata, 0, sizeof(padData));

    while (app_running) {
        sysUtilCheckCallback();
        ioPadGetInfo(&padinfo);

        float lx = 0.0f, ly = 0.0f, rx = 0.0f, ry = 0.0f;
        int btn_cross = 0, btn_tri = 0, btn_sq = 0, btn_cir = 0;
        int btn_l1 = 0, btn_start = 0;
        float gas_amt = 0.0f, brake_amt = 0.0f;

        if (padinfo.status[0]) {
            ioPadGetData(0, &paddata);
            lx = norm_axis(paddata.ANA_L_H);
            ly = norm_axis(paddata.ANA_L_V);
            rx = norm_axis(paddata.ANA_R_H);
            ry = norm_axis(paddata.ANA_R_V);

            if (paddata.BTN_LEFT)  lx = -1.0f;
            if (paddata.BTN_RIGHT) lx =  1.0f;
            if (paddata.BTN_UP)    ly = -1.0f;
            if (paddata.BTN_DOWN)  ly =  1.0f;

            btn_cross = paddata.BTN_CROSS ? 1 : 0;
            btn_tri   = paddata.BTN_TRIANGLE ? 1 : 0;
            btn_sq    = paddata.BTN_SQUARE ? 1 : 0;
            btn_cir   = paddata.BTN_CIRCLE ? 1 : 0;
            btn_l1    = paddata.BTN_L1 ? 1 : 0;
            btn_start = paddata.BTN_START ? 1 : 0;

            gas_amt   = paddata.PRE_R2 / 255.0f;
            if (paddata.BTN_R2 && gas_amt < 0.5f) gas_amt = 1.0f;
            if (btn_cross) gas_amt = 1.0f;

            brake_amt = paddata.PRE_L2 / 255.0f;
            if (paddata.BTN_L2 && brake_amt < 0.5f) brake_amt = 1.0f;
            if (btn_sq) brake_amt = 1.0f;
        }

        int tri_pressed   = btn_tri && !prev_tri;
        int cross_pressed = btn_cross && !prev_cross;
        prev_tri = btn_tri;
        prev_cross = btn_cross;
        time_acc += dt;

        // Reset with START
        if (btn_start) {
            player_x = 0.0f; player_y = 0.0f; player_z = 0.0f; player_vy = 0.0f;
            car_x = -8.0f; car_y = 0.0f; car_z = 0.0f; car_yaw = 0.0f; car_speed = 0.0f;
            in_car = 0;
            cam_yaw = 0.0f; cam_pitch = 0.30f;
        }

        // Right Stick Camera Orbit (DualShock 3)
        cam_yaw   -= rx * 2.4f * dt;
        cam_pitch += ry * 1.8f * dt;
        cam_pitch  = clampf(cam_pitch, -0.35f, 1.05f);

        float dx_car = player_x - car_x;
        float dz_car = player_z - car_z;
        float dist_to_car = sqrtf(dx_car * dx_car + dz_car * dz_car);

        // Enter / Exit Car (Triangle)
        if (tri_pressed) {
            if (!in_car && dist_to_car < 4.5f) {
                in_car = 1;
            } else if (in_car) {
                in_car = 0;
                player_x = car_x - cosf(car_yaw) * 2.4f;
                player_z = car_z + sinf(car_yaw) * 2.4f;
                player_y = 0.0f;
                player_vy = 0.0f;
                car_speed *= 0.5f;
            }
        }

        if (!in_car) {
            // On-Foot Movement relative to Camera Yaw
            float sin_c = sinf(cam_yaw);
            float cos_c = cosf(cam_yaw);
            float move_x = lx * cos_c + ly * sin_c;
            float move_z = -lx * sin_c + ly * cos_c;
            float mag = sqrtf(move_x * move_x + move_z * move_z);
            float speed = (btn_sq || btn_l1) ? 10.5f : 5.5f;

            if (mag > 0.05f) {
                if (mag > 1.0f) {
                    move_x /= mag;
                    move_z /= mag;
                }
                player_x += move_x * speed * dt;
                player_z += move_z * speed * dt;
                float target_yaw = atan2f(move_x, move_z);
                player_yaw = lerp_angle(player_yaw, target_yaw, 10.0f * dt);
            }

            // Jump (Cross)
            if (cross_pressed && on_ground) {
                player_vy = 6.8f;
                on_ground = 0;
            }

            // Gravity & Floor Collision
            player_vy -= 16.0f * dt;
            player_y += player_vy * dt;
            if (player_y <= 0.0f) {
                player_y = 0.0f;
                player_vy = 0.0f;
                on_ground = 1;
            }

            player_x = clampf(player_x, -76.0f, 76.0f);
            player_z = clampf(player_z, -76.0f, 76.0f);

            // Coasting car slows down
            car_speed *= 0.96f;
            car_x += sinf(car_yaw) * car_speed * dt;
            car_z += cosf(car_yaw) * car_speed * dt;
        } else {
            // Driving Physics
            float accel = 24.0f;
            float max_fwd = 28.0f;
            float max_rev = -10.0f;

            if (gas_amt > 0.05f) {
                car_speed += gas_amt * accel * dt;
            } else if (brake_amt > 0.05f) {
                if (car_speed > 0.5f) {
                    car_speed -= brake_amt * 32.0f * dt;
                } else {
                    car_speed -= brake_amt * 14.0f * dt;
                }
            } else {
                car_speed *= 0.985f;
            }

            if (btn_cir) {
                car_speed *= 0.90f; // Handbrake
            }

            car_speed = clampf(car_speed, max_rev, max_fwd);

            // Steering
            float target_steer = -lx * 1.15f;
            car_steer += (target_steer - car_steer) * 8.0f * dt;
            float steer_factor = clampf(fabsf(car_speed) / 6.0f, 0.0f, 1.0f);
            float dir_sign = (car_speed >= 0.0f) ? 1.0f : -1.0f;
            car_yaw += car_steer * steer_factor * dir_sign * 1.8f * dt;

            car_x += sinf(car_yaw) * car_speed * dt;
            car_z += cosf(car_yaw) * car_speed * dt;
            car_x = clampf(car_x, -75.0f, 75.0f);
            car_z = clampf(car_z, -75.0f, 75.0f);

            player_x = car_x;
            player_y = car_y + 0.5f;
            player_z = car_z;

            // Gentle camera follow when right stick is idle
            if (fabsf(rx) < 0.05f && fabsf(car_speed) > 1.0f) {
                cam_yaw = lerp_angle(cam_yaw, car_yaw + PI_F, 2.2f * dt);
            }
        }

        // Jack NPC interaction (rotates toward player when close)
        float dx_j = player_x - jack_x;
        float dz_j = player_z - jack_z;
        if (dx_j * dx_j + dz_j * dz_j < 36.0f) {
            jack_yaw += 2.0f * dt;
        }

        // Render Frame
        tiny3d_Clear(0xff1e2842, TINY3D_CLEAR_ALL);
        tiny3d_Project3D();

        MATRIX proj = MatrixProjPerspective(60.0f, 16.0f / 9.0f, 0.2f, 250.0f);
        tiny3d_SetProjectionMatrix(&proj);

        float target_x = in_car ? car_x : player_x;
        float target_y = in_car ? (car_y + 1.1f) : (player_y + 1.4f);
        float target_z = in_car ? car_z : player_z;
        float cam_dist = in_car ? 7.5f : 5.0f;

        float cam_x = target_x + cam_dist * cosf(cam_pitch) * sinf(cam_yaw);
        float cam_y = target_y + cam_dist * sinf(cam_pitch);
        float cam_z = target_z + cam_dist * cosf(cam_pitch) * cosf(cam_yaw);
        if (cam_y < 0.6f) cam_y = 0.6f;

        MATRIX view = MatrixMultiply(
            MatrixMultiply(MatrixTranslation(-cam_x, -cam_y, -cam_z), MatrixRotationY(-cam_yaw)),
            MatrixRotationX(cam_pitch)
        );

        // 1. Draw Ground & City Blocks (white 1x1 texture)
        tiny3d_SetTexture(0, white_tex_off, 1, 1, 4, TINY3D_TEX_FORMAT_A8R8G8B8, TEXTURE_LINEAR);
        tiny3d_SetMatrixModelView(&view);
        draw_world_ground();

        // 2. Draw Car
        MATRIX m_car = MatrixMultiply(MatrixRotationY(car_yaw), MatrixTranslation(car_x, car_y, car_z));
        MATRIX mv_car = MatrixMultiply(m_car, view);
        tiny3d_SetMatrixModelView(&mv_car);
        tiny3d_SetTexture(0, car_tex_off, CAR_TEX_W, CAR_TEX_H, CAR_TEX_W * 4, TINY3D_TEX_FORMAT_A8R8G8B8, TEXTURE_LINEAR);
        draw_mesh(car_verts, CAR_VERTS, car_indices, CAR_TRIS, 1);

        // 3. Draw Untextured Characters & Marker
        tiny3d_SetTexture(0, white_tex_off, 1, 1, 4, TINY3D_TEX_FORMAT_A8R8G8B8, TEXTURE_LINEAR);

        // Floating yellow marker above car when player is nearby on foot
        if (!in_car && dist_to_car < 4.5f) {
            float bob = 2.6f + 0.25f * sinf(time_acc * 5.0f);
            MATRIX m_mk = MatrixTranslation(car_x, car_y + bob, car_z);
            MATRIX mv_mk = MatrixMultiply(m_mk, view);
            tiny3d_SetMatrixModelView(&mv_mk);
            draw_box(0.0f, 0.0f, 0.0f, 0.45f, 0.45f, 0.45f, 1.0f, 0.85f, 0.10f);
        }

        // Draw Player (only when on foot)
        if (!in_car) {
            MATRIX m_pl = MatrixMultiply(MatrixRotationY(player_yaw), MatrixTranslation(player_x, player_y, player_z));
            MATRIX mv_pl = MatrixMultiply(m_pl, view);
            tiny3d_SetMatrixModelView(&mv_pl);
            draw_mesh(player_verts, PLAYER_VERTS, player_indices, PLAYER_TRIS, 0);
        }

        // Draw Jack NPC
        MATRIX m_jk = MatrixMultiply(MatrixRotationY(jack_yaw), MatrixTranslation(jack_x, jack_y, jack_z));
        MATRIX mv_jk = MatrixMultiply(m_jk, view);
        tiny3d_SetMatrixModelView(&mv_jk);
        draw_mesh(jack_verts, JACK_VERTS, jack_indices, JACK_TRIS, 0);

        tiny3d_Flip();
    }

    ioPadEnd();
    return 0;
}
