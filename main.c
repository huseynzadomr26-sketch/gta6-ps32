#include <stdio.h>
#include <string.h>
#include <math.h>
#include <io/pad.h>
#include <sysutil/sysutil.h>
#include <tiny3d.h>
#include <matrix.h>

static volatile int app_running = 1;

static void sys_callback(uint64_t status, uint64_t param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) app_running = 0;
}

static void draw_box(float cx, float cy, float cz, float sx, float sy, float sz, float r, float g, float b) {
    float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    float x0 = cx - hx, x1 = cx + hx;
    float y0 = cy - hy, y1 = cy + hy;
    float z0 = cz - hz, z1 = cz + hz;

    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    tiny3d_VertexPos(x0, y1, z0); tiny3d_VertexFcolor(r, g, b, 1.0f);
    tiny3d_VertexPos(x0, y1, z1); tiny3d_VertexFcolor(r, g, b, 1.0f);
    tiny3d_VertexPos(x1, y1, z1); tiny3d_VertexFcolor(r, g, b, 1.0f);
    tiny3d_VertexPos(x0, y1, z0); tiny3d_VertexFcolor(r, g, b, 1.0f);
    tiny3d_VertexPos(x1, y1, z1); tiny3d_VertexFcolor(r, g, b, 1.0f);
    tiny3d_VertexPos(x1, y1, z0); tiny3d_VertexFcolor(r, g, b, 1.0f);

    float fr = r * 0.8f, fg = g * 0.8f, fb = b * 0.8f;
    tiny3d_VertexPos(x0, y0, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x1, y0, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x1, y1, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x0, y0, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x1, y1, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x0, y1, z1); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);

    tiny3d_VertexPos(x1, y0, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x0, y0, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x0, y1, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x1, y0, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x0, y1, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_VertexPos(x1, y1, z0); tiny3d_VertexFcolor(fr, fg, fb, 1.0f);
    tiny3d_End();
}

int main(void) {
    tiny3d_Init(1024 * 1024);
    ioPadInit(7);
    sysUtilRegisterCallback(0, sys_callback, NULL);

    float px = 0.0f, pz = 0.0f;
    padInfo padinfo;
    padData paddata;
    memset(&paddata, 0, sizeof(padData));

    while (app_running) {
        sysUtilCheckCallback();
        ioPadGetInfo(&padinfo);
        if (padinfo.status[0]) {
            ioPadGetData(0, &paddata);
            float lx = ((float)paddata.ANA_L_H - 128.0f) / 127.0f;
            float ly = ((float)paddata.ANA_L_V - 128.0f) / 127.0f;
            if (fabsf(lx) > 0.15f) px += lx * 0.15f;
            if (fabsf(ly) > 0.15f) pz += ly * 0.15f;
        }

        tiny3d_Clear(0xff2266cc, TINY3D_CLEAR_ALL);
        tiny3d_Project3D();

        MATRIX proj = MatrixProjPerspective(60.0f, 16.0f / 9.0f, 0.2f, 100.0f);
        tiny3d_SetProjectionMatrix(&proj);

        MATRIX view = MatrixMultiply(MatrixTranslation(-px, -3.0f, -pz - 7.0f), MatrixRotationX(0.35f));
        tiny3d_SetMatrixModelView(&view);

        draw_box(0.0f, -0.5f, 0.0f, 40.0f, 0.5f, 40.0f, 0.25f, 0.25f, 0.30f);
        draw_box(px, 0.75f, pz, 1.0f, 1.5f, 1.0f, 0.2f, 0.9f, 0.3f);
        draw_box(-5.0f, 0.6f, 0.0f, 2.2f, 1.2f, 4.2f, 0.95f, 0.2f, 0.2f);

        tiny3d_Flip();
    }

    ioPadEnd();
    return 0;
}
