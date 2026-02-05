#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <string.h>
#include <limits.h>
#include <math.h>
#include "raylib.h"

//all Constants
#define TILE_SIZE 1
#define WIDTH 1000
#define HEIGHT 1000
#define PARTICLE_COUNT 2000
#define PARTICLE_SIZE 5
#define GAP 1
#define TARGET_FPS 100
#define DAMPENING 0.8f
#define ELASTIC_DAMPENING 0.9f
#define DENSITY_DIFF_FACTOR 1
#define FAST 100
#define SLOW 50
#define FONT_SIZE 20
#define GOD_PULL 100.0f
#define DRAG_COEFF 0.99f
#define BOUNCE 0.2f
#define FLOOR_FRICTION 0.9f
#define TOO_SLOW 5.0f

typedef struct{
    float x;
    float y;
}Vec2;
typedef struct{
    Vec2 vel;
    Vec2 pos;
    float density_per_radius;
    int id;
    Color visual;
}particle;

//function prototyping
float square(float a){return a*a;}
void render();
void init(int n);
void stepOne();
void handleCollision(particle* P1);
float euc_dist_square(float x1,float y1,float x2,float y2);
void updateVelocity(particle* p1,particle* p2);
Vec2 scalarMult(float scalar,Vec2 vector){return (Vec2){scalar*vector.x,scalar*vector.y};}
Vec2 vectorSub(Vec2 v1,Vec2 v2);
float magnitude(Vec2 a){return (sqrt(square(a.x)+square(a.y)));}
float getRandVel(int absLimit);
void applyAcc(particle* a,float time);
void followGod(particle* a);
void applyDrag(particle* a);
float dotProd(Vec2 a,Vec2 b){return (a.x * b.x)+(a.y * b.y);}

//colors
Color GREY={128,128,128,255};







particle* P;
Vec2 gravity={0.0f,500.0f};



//main function
int main()
{
    srand(time(NULL));
    init(PARTICLE_COUNT);
    // InitWindow(GetMonitorWidth(0),GetMonitorHeight(0),"FLUID_SIM");
    InitWindow(WIDTH,HEIGHT,TextFormat("FLUID_SIM- %d x %d",PARTICLE_COUNT,PARTICLE_SIZE));
    SetTargetFPS(TARGET_FPS);
    while(!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(BLACK);
        render();
        stepOne();
        EndDrawing();
    }
    free(P);
    CloseWindow();
}


//function that initialises n number of particles
void init(int n)
{
    const int particle_per_row=sqrt(PARTICLE_COUNT);
    particle* out=(particle*) malloc(sizeof(particle)*n);
    const int startx=WIDTH/2 - (particle_per_row*PARTICLE_SIZE+(particle_per_row/2 * GAP));
    const int starty=GAP+PARTICLE_SIZE;
    for(int i=0;i<n;i++)
    {
        particle* current=out+i;
        current->pos.x=(startx+ ((i%particle_per_row)*(PARTICLE_SIZE*2 +GAP)))* 1.0f;
        current->pos.y=(starty+ ((i/particle_per_row)*(PARTICLE_SIZE*2 +GAP)))* 1.0f;
        current->vel.x=1.0f * getRandVel(FAST);
        current->vel.y=1.0f * getRandVel(FAST);
        current->id=i;

        current->density_per_radius=1+rand()%DENSITY_DIFF_FACTOR;
    }
    P=out;
}

//function to render all particles
void render()
{
    DrawText(TextFormat("FPS:%d",GetFPS()), 0, 0, FONT_SIZE, LIGHTGRAY);
    const Vector2 mouseCord=GetMousePosition();
    DrawText(TextFormat("Mouse-> X:%d Y:%d",(int)mouseCord.x,(int)mouseCord.y), 0, FONT_SIZE, FONT_SIZE, LIGHTGRAY);
    for(int i=0;i<PARTICLE_COUNT;i++)
    {
        particle* current=P+i;
        DrawCircle((int) current->pos.x,(int) current->pos.y,PARTICLE_SIZE,current->visual);
        // DrawText(TextFormat("%d",(int)magnitude(current->vel)), current->pos.x, current->pos.y, 5, BLACK);
    }
}

//function to step one fram
void stepOne()
{
    const float dt=GetFrameTime();
    for(int i=0;i<PARTICLE_COUNT;i++)
    {
        particle* current=P+i;
        const float dx=current->vel.x * dt;
        const float dy=current->vel.y * dt;
        current->pos.x+=dx;
        current->pos.y+=dy;
        applyAcc(current,dt);
        followGod(current);
        applyDrag(current);
        const int scalar_speed=magnitude(current->vel);
        current->visual=(abs(scalar_speed)>FAST)?
            RED : (abs(scalar_speed)>SLOW)?
            ORANGE : (scalar_speed!=0)?
            (Color){0,128,0,255}:(Color){128,128,128,255};
        if(current->pos.y >= HEIGHT-PARTICLE_SIZE)
        {
            current->pos.y=(HEIGHT-PARTICLE_SIZE) * 1.0f;
            if (fabs(current->vel.y) < TOO_SLOW) 
            {
                current->vel.y = 0;
                current->vel.x*=FLOOR_FRICTION;
            }
            else{
                current->vel.y*=-DAMPENING;
            }
        }
        else if(current->pos.y <= PARTICLE_SIZE)
        {
            current->pos.y=(PARTICLE_SIZE+GAP) * 1.0f;
            current->vel.y*=-1.0f * (1-DAMPENING);
        }
        if(current->pos.x >= WIDTH-PARTICLE_SIZE)
        {
            current->pos.x=(WIDTH-PARTICLE_SIZE) * 1.0f;
            current->vel.x*=-1.0f * (1-DAMPENING);
        }
        else if(current->pos.x <= PARTICLE_SIZE)
        {
            current->pos.x=(PARTICLE_SIZE+GAP) * 1.0f;
            current->vel.x*=-1.0f * (1-DAMPENING);
        }
        handleCollision(current);
    }
}


//function to handle collision between balls
void handleCollision(particle* P1)
{
    const int unqid=P1->id;
    for(int i=unqid+1;i<PARTICLE_COUNT;i++)
    {
        particle* P2=P+i;
        if(P2->id==unqid)continue;
        const float dist=euc_dist_square(P1->pos.x,P1->pos.y,P2->pos.x,P2->pos.y);
        if(dist<=square(PARTICLE_SIZE*2))
        {
            Vec2 relVel=vectorSub(P1->vel,P2->vel);
            Vec2 relPos=vectorSub(P1->pos,P2->pos);
            if(dotProd(relVel,relPos)<0)
            {
                P1->visual=BLUE;
                P2->visual=BLUE;    
                updateVelocity(P1,P2);
            }
        }
    }
}
//function to find square of euclidian distance betwaeen two points
float euc_dist_square(float x1,float y1,float x2,float y2)
{
    return square(x1-x2)+square(y1-y2);
}
//function to update velocity after collsiion
void updateVelocity(particle* p1,particle* p2)
{
    const float m1=p1->density_per_radius*PARTICLE_SIZE;
    const float m2=p2->density_per_radius*PARTICLE_SIZE;
    const float dist=euc_dist_square(p1->pos.x,p1->pos.y,p2->pos.x,p2->pos.y);
    Vec2 displacementVec1={p1->pos.x-p2->pos.x,p1->pos.y-p2->pos.y};
    Vec2 displacementVec2={p2->pos.x-p1->pos.x,p2->pos.y-p1->pos.y};
    //fight overlap
    const float overlap=(PARTICLE_SIZE*2)-sqrt(dist);
    if(overlap>0)
    {
        Vec2 offset={
            (displacementVec1.x/sqrt(dist))*overlap /2,
            (displacementVec1.y/sqrt(dist))*overlap /2
        };

        //mve p1
        p1->pos.x+=offset.x;
        p1->pos.y+=offset.y;
        //mve p2
        p2->pos.x-=offset.x;
        p2->pos.y-=offset.y;
    }
    //calculate scalar result
    const float massC1=((1+BOUNCE)*m2)/(m1+m2);
    const float massC2=((1+BOUNCE)*m1)/(m1+m2);

    const Vec2 diffVel1=vectorSub(p1->vel,p2->vel);
    const Vec2 diffVel2=vectorSub(p2->vel,p1->vel);

    //scalar result
    const float scalarR1=massC1 * (dotProd(diffVel1,displacementVec1)/dist);
    const float scalarR2=massC2 * (dotProd(diffVel2,displacementVec2)/dist);

    if(magnitude(diffVel1)>TOO_SLOW)
    {
        p1->vel=vectorSub(p1->vel,scalarMult(scalarR1,displacementVec1));
        p2->vel=vectorSub(p2->vel,scalarMult(scalarR2,displacementVec2));
    }
    else if (magnitude(diffVel1) < 10.0f && p1->pos.y < p2->pos.y) {
        p1->vel.y *= 0.5f; 
        p2->vel.y *= 0.5f;
    }   
    else{
        p1->vel=scalarMult(0.8f,p1->vel);
        p2->vel=scalarMult(0.8f,p2->vel);
    }

}


//function to perform vector sub
Vec2 vectorSub(Vec2 v1,Vec2 v2)
{
    return (Vec2){v1.x-v2.x,v1.y-v2.y};
}

//function to generate rand velocity
float getRandVel(int absLimit)
{
    float out=1.0f;
    out*=(rand()%2)?-1:1;
    out*=rand()%absLimit;
    return out;
}

//function apply acceleration
void applyAcc(particle* a,float time)
{
    a->vel.x+=gravity.x * time;
    a->vel.y+=gravity.y * time;
}

//function that make a particle follow the cursor
void followGod(particle* a)
{
    Vector2 mousecords=GetMousePosition();
    const float screenDiag= sqrt(euc_dist_square(0,0,WIDTH,HEIGHT));
    float dist=sqrt(euc_dist_square(mousecords.x,mousecords.y,a->pos.x,a->pos.y));
    if(dist<=1.0f)return;
    if(mousecords.x>=WIDTH || mousecords.y>=HEIGHT || mousecords.x<0 || mousecords.y<0)return;
    Vec2 dirVector={
        (mousecords.x - a->pos.x)/dist,
        (mousecords.y - a->pos.y)/dist
    };
    dirVector=scalarMult(GOD_PULL*(dist/screenDiag),dirVector);
    a->vel.x+=dirVector.x;
    a->vel.y+=dirVector.y;
    const float frictionSphere=PARTICLE_SIZE*5.0f;
    if(dist<frictionSphere)
    {
        const float friction=1.0f-(dist/frictionSphere);
        a->vel.x*=1.0f-(friction*0.2f);
        a->vel.y*=1.0f-(friction*0.2f);
    }
}
//fucntion that applies drag
void applyDrag(particle* a)
{
    a->vel.x*=DRAG_COEFF;
    a->vel.y*=DRAG_COEFF;
}