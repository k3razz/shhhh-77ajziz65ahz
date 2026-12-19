#include <android_native_app_glue.h>
#include <android/input.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES/gl.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "FPSEngine", __VA_ARGS__)
namespace {
constexpr float PI = 3.14159265358979323846f;
constexpr float STAND_H = 1.8f;
struct Player { float x=0, y=0, z=4, vy=0, h=STAND_H; bool grounded=true; } player;
struct Touch { int32_t id=-1; float x=0, y=0, px=0, py=0; bool active=false; };
Touch touches[10];
android_app* app=nullptr;
EGLDisplay display=EGL_NO_DISPLAY;
EGLSurface surface=EGL_NO_SURFACE;
EGLContext context=EGL_NO_CONTEXT;
int screenW=1, screenH=1;
float yaw=0, pitch=0;
bool jumpWasDown=false;
float joyX=0, joyY=0;
bool crouchDown=false, slowDown=false, jumpDown=false;

void perspective(float fov, float aspect, float nearZ, float farZ) {
    const float top=nearZ*std::tan(fov*PI/360.0f), right=top*aspect;
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glFrustumf(-right,right,-top,top,nearZ,farZ);
    glMatrixMode(GL_MODELVIEW);
}
void quad(float x1,float z1,float x2,float z2,float y) {
    glVertex3f(x1,y,z1); glVertex3f(x1,y,z2); glVertex3f(x2,y,z2); glVertex3f(x2,y,z1);
}
void drawWorld() {
    constexpr float e=100;
    glColor4f(.24f,.27f,.30f,1);
    glBegin(GL_TRIANGLE_STRIP); quad(-e,-e,e,e,0); glEnd();
    glColor4f(.34f,.37f,.40f,1); glLineWidth(1);
    glBegin(GL_LINES);
    for(int i=-100;i<=100;i+=2) {
        float p=(float)i;
        glVertex3f(p,.008f,-e); glVertex3f(p,.008f,e);
        glVertex3f(-e,.008f,p); glVertex3f(e,.008f,p);
    }
    glEnd();
}
void circle(float x,float y,float r) {
    glBegin(GL_TRIANGLE_FAN); glVertex2f(x,y);
    for(int i=0;i<=32;i++){ float a=2*PI*i/32; glVertex2f(x+std::cos(a)*r,y+std::sin(a)*r); }
    glEnd();
}
void drawTouchUi() {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrthof(0,(float)screenW,(float)screenH,0,-1,1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity(); glDisable(GL_DEPTH_TEST);
    glColor4f(.8f,.8f,.8f,.22f); circle(125,screenH-145,82);
    glColor4f(.9f,.9f,.9f,.38f); circle(125+joyX*55,screenH-145+joyY*55,30);
    glColor4f(.8f,.8f,.8f,.30f); circle(screenW-95,screenH-115,42);
    glColor4f(.8f,.8f,.8f,.24f); circle(screenW-195,screenH-105,34);
    glColor4f(.8f,.8f,.8f,.24f); circle(screenW-95,screenH-215,34);
    glColor4f(1,1,1,.8f); glLineWidth(3); glBegin(GL_LINES);
    glVertex2f(screenW*.5f-9,screenH*.5f); glVertex2f(screenW*.5f+9,screenH*.5f);
    glVertex2f(screenW*.5f,screenH*.5f-9); glVertex2f(screenW*.5f,screenH*.5f+9);
    glEnd();
    glEnable(GL_DEPTH_TEST); glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
}
void initDisplay() {
    const EGLint attribs[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_DEPTH_SIZE,16,EGL_NONE};
    display=eglGetDisplay(EGL_DEFAULT_DISPLAY); eglInitialize(display,nullptr,nullptr);
    EGLConfig config; EGLint count;
    eglChooseConfig(display,attribs,&config,1,&count);
    const EGLint ctx[]={EGL_CONTEXT_CLIENT_VERSION,1,EGL_NONE};
    context=eglCreateContext(display,config,EGL_NO_CONTEXT,ctx);
    surface=eglCreateWindowSurface(display,config,app->window,nullptr);
    if(eglMakeCurrent(display,surface,surface,context)==EGL_FALSE) LOGE("eglMakeCurrent failed");
    eglQuerySurface(display,surface,EGL_WIDTH,&screenW); eglQuerySurface(display,surface,EGL_HEIGHT,&screenH);
    glEnable(GL_DEPTH_TEST); glShadeModel(GL_SMOOTH); glClearColor(.48f,.67f,.82f,1);
}
void shutdownDisplay() {
    if(display!=EGL_NO_DISPLAY){ eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
        if(context!=EGL_NO_CONTEXT) eglDestroyContext(display,context);
        if(surface!=EGL_NO_SURFACE) eglDestroySurface(display,surface);
        eglTerminate(display);
    }
    display=EGL_NO_DISPLAY; surface=EGL_NO_SURFACE; context=EGL_NO_CONTEXT;
}
int32_t input(android_app*, AInputEvent* event) {
    if(AInputEvent_getType(event)!=AINPUT_EVENT_TYPE_MOTION) return 0;
    const int action=AMotionEvent_getAction(event), masked=action&AMOTION_EVENT_ACTION_MASK;
    const int index=(action&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    const int count=AMotionEvent_getPointerCount(event);
    if(masked==AMOTION_EVENT_ACTION_DOWN || masked==AMOTION_EVENT_ACTION_POINTER_DOWN) {
        const int id=AMotionEvent_getPointerId(event,index);
        for(auto &t:touches) if(!t.active){ t={id,AMotionEvent_getX(event,index),AMotionEvent_getY(event,index),AMotionEvent_getX(event,index),AMotionEvent_getY(event,index),true}; break; }
    } else if(masked==AMOTION_EVENT_ACTION_UP || masked==AMOTION_EVENT_ACTION_POINTER_UP || masked==AMOTION_EVENT_ACTION_CANCEL) {
        const int id=masked==AMOTION_EVENT_ACTION_CANCEL?-1:AMotionEvent_getPointerId(event,index);
        for(auto &t:touches) if(t.active && (id==-1 || t.id==id)) t.active=false;
    }
    joyX=joyY=0; crouchDown=slowDown=jumpDown=false;
    for(auto &t:touches) if(t.active) {
        for(int i=0;i<count;i++) if(AMotionEvent_getPointerId(event,i)==t.id) {
            const float x=AMotionEvent_getX(event,i), y=AMotionEvent_getY(event,i);
            if(t.x<screenW*.42f && t.y>screenH*.55f) {
                joyX=std::clamp((x-t.x)/82.f,-1.f,1.f); joyY=std::clamp((y-t.y)/82.f,-1.f,1.f);
            } else if(t.x>screenW*.48f && t.y<screenH*.70f) {
                yaw+=(x-t.px)*.18f; pitch=std::clamp(pitch-(y-t.py)*.18f,-89.f,89.f);
            }
            t.px=x; t.py=y;
            if(t.x>screenW-150 && t.y>screenH-175) jumpDown=true;
            if(t.x>screenW-245 && t.x<screenW-145 && t.y>screenH-165) crouchDown=true;
            if(t.x>screenW-150 && t.y>screenH-275 && t.y<screenH-155) slowDown=true;
        }
    }
    return 1;
}
void command(android_app* state,int32_t cmd) {
    if(cmd==APP_CMD_INIT_WINDOW && state->window){ initDisplay(); }
    if(cmd==APP_CMD_TERM_WINDOW){ shutdownDisplay(); }
}
void frame(float dt) {
    const float target=crouchDown?STAND_H*.5f:STAND_H;
    player.h+=(target-player.h)*std::min(1.f,dt*12.f);
    const float a=yaw*PI/180.f, fx=std::sin(a), fz=-std::cos(a), rx=std::cos(a), rz=std::sin(a);
    float mx=fx*(-joyY)+rx*joyX, mz=fz*(-joyY)+rz*joyX;
    const float len=std::sqrt(mx*mx+mz*mz);
    if(len>.01f){ const float speed=slowDown?2.f:5.f; player.x+=mx/len*speed*std::min(len,1.f)*dt; player.z+=mz/len*speed*std::min(len,1.f)*dt; }
    if(jumpDown&&!jumpWasDown&&player.grounded){player.vy=6;player.grounded=false;}
    jumpWasDown=jumpDown; player.vy-=18*dt; player.y+=player.vy*dt;
    if(player.y<=0){player.y=0;player.vy=0;player.grounded=true;}
    glViewport(0,0,screenW,screenH); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    perspective(75.f,(float)screenW/std::max(1,screenH),.05f,300.f);
    glLoadIdentity(); glRotatef(-pitch,1,0,0); glRotatef(-yaw,0,1,0);
    glTranslatef(-player.x,-(player.y+player.h*.88f),-player.z);
    drawWorld(); drawTouchUi(); eglSwapBuffers(display,surface);
}
}
void android_main(android_app* state) {
    app=state; app->onAppCmd=command; app->onInputEvent=input;
    int events; android_poll_source* source; int64_t last=0;
    while(!app->destroyRequested) {
        while(ALooper_pollAll(display==EGL_NO_DISPLAY?-1:0,nullptr,&events,(void**)&source)>=0) {
            if(source) source->process(app,source);
            if(app->destroyRequested) return;
        }
        if(display!=EGL_NO_DISPLAY) {
            timespec ts{}; clock_gettime(CLOCK_MONOTONIC,&ts);
            const int64_t now=(int64_t)ts.tv_sec*1000000000LL+ts.tv_nsec;
            float dt=last?std::min((now-last)/1000000000.f,.05f):.016f; last=now;
            frame(dt);
        }
    }
    shutdownDisplay();
}
