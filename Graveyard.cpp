/*
 * MPC-MPG 2026 - Zaverecny projekt
 *
 * Autor:        D. Rechtorík
 * Student ID:   247164
 * Email:        247164@vutbr.cz
 * Nazov:        Graveyard - Projekt 2026
 * Očakávaný počet bodov: 24
 *
 * Zoznam vypracovanych uloh a body:
 * 1. Modelovanie objektov (3 b) - kocka, ihlan, hroby, oltar, strom, rakva (cez polia)
 * 2. Animacia (1 b) - levitujuci duch
 * 3. Osvetlenie (1 b) - mesiac
 * 4. Volny pohyb (1 b)
 * 5. Menu (2 b) - 10 poloziek
 * 6. Vypis textu (2 b) - info o akcii vpravo dole
 * 7. Rucne svietidlo (2 b) - baterka z kamery
 * 8. Blender model (2 b) - Duch
 * 10. Stupanie, klesanie (1 b) - Page Up/Down
 * 11. Hod predmetu (2 b) - svietiaca svetlica
 * 12. Simulacia krokov (2 b)
 * 14. Priehladnost (1 b) - duch
 * 15. Nepriechodny objekt (2 b) - oltar
 * 16. Texturovanie (2 b) - externa (trava) a generovana (sum na hroboch)
 *
 * Vlastne napady a rozsirenia:
 * - Fyzika skoku (gravitacia, detekcia dopadu na objekt) a plynuly drep + možnosť vyskočiť/zoskočiť z oltára.
 * - Casticovy system (poletujuci prach) a hmla (GL_FOG) pre lepsiu atmosferu.
 * - Pokrocila svetlica (vlastne svetlo, odrazy od zeme, casovac zhasnutia). 
 * - Nezávislosť na FPS: Pohyb hráča, fyzika skoku, headbobbing a animácie 
 * (duch, svetlica) sú počítané pomocou delta time (fpsScale), vďaka čomu 
 * bežia rovnakou rýchlosťou bez ohľadu na výkon počítača.
 *
 *
 * Ovladanie:
 * W, A, S, D     - pohyb v rovine
 * Mys            - rozhliadanie
 * Prave tlac.    - menu
 * Medzernik      - skok
 * C              - drep / postavenie
 * R              - baterka (zap/vyp)
 * F              - hod svetlice
 * Page Up/Down   - zmena vysky kamery
 * +, -			  - zmena intenzity svetla
 *
 * Konfigurácia projektu:
 * Projekt je vyladený pre Visual Studio 2026, konfiguráciu Debug x86.
 */

#include "imageLoad.h"
#include <cmath>
#include <string>
#include <GL/glut.h>

#define PI 3.141592653589793f

float camX = 0.0f, camY = 5.0f, camZ = 20.0f; // Pozicia hraca
float lookYaw = -PI / 2, lookPitch = 0.0f;      // Uhly pohladu
float dirX = 0.0f, dirY = 0.0f, dirZ = -1.0f; // Vektor pohladu

float playerBaseY = 5.0f; // Zakladna vyska tela
float jumpY = 0.0f;       // Aktualna vyska skoku
float velocityY = 0.0f;   // Sila vyskoku (gravitacia)
bool isJumping = false;
float cameraOffset = 0.0f; // Offset pre Page Up/Down "drona"
// Pre cd drepu
float targetBaseY = 5.0f; 
// Pre cd skoku
int lastJumpTime = 0;    
int jumpCooldown = 300;   

// Klávesy
bool keyW = false, keyS = false, keyA = false, keyD = false;

// Simulacia krokov (Bobbing)
float walkTime = 0.0f;
bool isWalking = false;

// Baterka a duch
bool flashlightOn = false;
bool showGhost = true;
float ghostAnim = 0.0f;
std::string lastAction = "Hra spustena";

// Svetlica
bool isFlareActive = false;
float flareX = 0.0f, flareY = 0.0f, flareZ = 0.0f; // Pozicia svetlice
float flareVX = 0.0f, flareVY = 0.0f, flareVZ = 0.0f; // Rychlost (vektor) letu
int flareSpawnTime = 0; // Cas hodenia (na vypocet 10 sekund)

objl::Loader ghostLoader;

// Textury
GLuint texStone;
GLuint texGrass; // externa
GLuint texNoise; // generovana kodom
GLuint texGhost;

// Prach
struct Particle {
    float x, y, z;
    float speed;
};
const int PARTICLE_COUNT = 300;
Particle particles[PARTICLE_COUNT];

bool animationRunning = true;
float lightIntensity = 0.2f;

// KOCKA
const GLfloat cubeVertices[] = {
    // Predna
    -0.5f,-0.5f, 0.5f,  0.5f,-0.5f, 0.5f,  0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f,
    // Zadna
    -0.5f,-0.5f,-0.5f, -0.5f, 0.5f,-0.5f,  0.5f, 0.5f,-0.5f,  0.5f,-0.5f,-0.5f,
    // Horna
    -0.5f, 0.5f,-0.5f, -0.5f, 0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  0.5f, 0.5f,-0.5f,
    // Dolna
    -0.5f,-0.5f,-0.5f,  0.5f,-0.5f,-0.5f,  0.5f,-0.5f, 0.5f, -0.5f,-0.5f, 0.5f,
    // Prava
     0.5f,-0.5f,-0.5f,  0.5f, 0.5f,-0.5f,  0.5f, 0.5f, 0.5f,  0.5f,-0.5f, 0.5f,
     // Lava
     -0.5f,-0.5f,-0.5f, -0.5f,-0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f,-0.5f
};
const GLfloat cubeNormals[] = {
     0, 0, 1,   0, 0, 1,   0, 0, 1,   0, 0, 1,
     0, 0,-1,   0, 0,-1,   0, 0,-1,   0, 0,-1,
     0, 1, 0,   0, 1, 0,   0, 1, 0,   0, 1, 0,
     0,-1, 0,   0,-1, 0,   0,-1, 0,   0,-1, 0,
     1, 0, 0,   1, 0, 0,   1, 0, 0,   1, 0, 0,
    -1, 0, 0,  -1, 0, 0,  -1, 0, 0,  -1, 0, 0
};

// Pridaj toto pole pod tvoje cubeNormals
const GLfloat cubeTexCoords[] = {
    // Predna
    0,0, 1,0, 1,1, 0,1,
    // Zadna
    1,0, 0,0, 0,1, 1,1,
    // Horna
    0,1, 0,0, 1,0, 1,1,
    // Dolna
    0,0, 1,0, 1,1, 0,1,
    // Prava
    0,0, 1,0, 1,1, 0,1,
    // Lava
    1,0, 0,0, 0,1, 1,1
};

// IHLAN (4 trojuholniky + 1 stvorec = 16 vrcholov)
const GLfloat pyrVertices[] = {
    // Predny
     0.0f, 0.5f, 0.0f, -0.5f,-0.5f, 0.5f,  0.5f,-0.5f, 0.5f,
     // Pravy
     0.0f, 0.5f, 0.0f,  0.5f,-0.5f, 0.5f,  0.5f,-0.5f,-0.5f,
     // Zadny
     0.0f, 0.5f, 0.0f,  0.5f,-0.5f,-0.5f, -0.5f,-0.5f,-0.5f,
     // Lavy
     0.0f, 0.5f, 0.0f, -0.5f,-0.5f,-0.5f, -0.5f,-0.5f, 0.5f,
     // Podstava
     -0.5f,-0.5f, 0.5f,  0.5f,-0.5f, 0.5f,  0.5f,-0.5f,-0.5f, -0.5f,-0.5f,-0.5f
};
const GLfloat pyrNormals[] = {
     0.0f, 0.45f, 0.89f,  0.0f, 0.45f, 0.89f,  0.0f, 0.45f, 0.89f,
     0.89f, 0.45f, 0.0f,  0.89f, 0.45f, 0.0f,  0.89f, 0.45f, 0.0f,
     0.0f, 0.45f,-0.89f,  0.0f, 0.45f,-0.89f,  0.0f, 0.45f,-0.89f,
    -0.89f, 0.45f, 0.0f, -0.89f, 0.45f, 0.0f, -0.89f, 0.45f, 0.0f,
     0.0f,-1.0f,  0.0f,   0.0f,-1.0f,  0.0f,   0.0f,-1.0f,  0.0f,  0.0f,-1.0f,  0.0f
};


void DrawMyCube() {
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY); 

    glVertexPointer(3, GL_FLOAT, 0, cubeVertices);
    glNormalPointer(GL_FLOAT, 0, cubeNormals);
    glTexCoordPointer(2, GL_FLOAT, 0, cubeTexCoords); 

    glDrawArrays(GL_QUADS, 0, 24);

    glDisableClientState(GL_TEXTURE_COORD_ARRAY); 
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

void DrawMyPyramid() {
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, pyrVertices);
    glNormalPointer(GL_FLOAT, 0, pyrNormals);
    glDrawArrays(GL_TRIANGLES, 0, 12); 
    glDrawArrays(GL_QUADS, 12, 4);    
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

void updateDirection() {
    dirX = cos(lookYaw) * cos(lookPitch);
    dirY = sin(lookPitch);
    dirZ = sin(lookYaw) * cos(lookPitch);
}

// Vypis 2D textu
void RenderText(std::string text) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 640, 0, 480);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Vypnutie svetiel a textur pre text podla zadania
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);

    glColor3f(0.8f, 0.0f, 0.0f);
    int textWidth = text.length() * 9;
    glRasterPos2i(640 - textWidth - 20, 10);
    for (char c : text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// Mesiac
void DrawMoon() {
    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);

    glPushMatrix();
    glTranslatef(0.0f, 30.0f, -70.0f);
    glColor3f(0.9f, 0.9f, 0.8f);

    glutSolidSphere(4.0, 20, 20);

    glPopMatrix();

    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
}


// Hrob
void DrawTombstoneClassic(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    // Zakladna
    glPushMatrix();
    glTranslatef(0.0f, 0.5f, 0.0f);
    glScalef(3.0f, 1.0f, 1.0f);
    glColor3f(0.4f, 0.4f, 0.4f);
    DrawMyCube();
    glPopMatrix();
    // Kamen
    glPushMatrix();
    glTranslatef(0.0f, 3.0f, 0.0f);
    glScalef(2.0f, 4.0f, 0.5f);
    DrawMyCube();
    glPopMatrix();
    glPopMatrix();
}

// Kriz
void DrawTombstoneCross(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glColor3f(0.3f, 0.3f, 0.35f);
    // Zakladna
    glPushMatrix();
    glTranslatef(0.0f, 0.5f, 0.0f);
    glScalef(2.0f, 1.0f, 2.0f);
    DrawMyCube();
    glPopMatrix();
    // Zvisly tram
    glPushMatrix();
    glTranslatef(0.0f, 3.5f, 0.0f);
    glScalef(0.6f, 5.0f, 0.6f);
    DrawMyCube();
    glPopMatrix();
    // Vodorovny tram
    glPushMatrix();
    glTranslatef(0.0f, 4.5f, 0.0f);
    glScalef(3.5f, 0.6f, 0.6f);
    DrawMyCube();
    glPopMatrix();
    glPopMatrix();
}

// Obelisk
void DrawObelisk(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glColor3f(0.2f, 0.2f, 0.2f);
    // Stlp
    glPushMatrix();
    glTranslatef(0.0f, 3.0f, 0.0f);
    glScalef(1.5f, 6.0f, 1.5f);
    DrawMyCube();
    glPopMatrix();
    // Spicka
    glPushMatrix();
    glTranslatef(0.0f, 6.5f, 0.0f);
    glScalef(1.5f, 1.0f, 1.5f);
    DrawMyPyramid();
    glPopMatrix();
    glPopMatrix();
}

// Oltar
void DrawAltar(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.5f, 0.4f, 0.4f);
    // Podstavec
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, 0.0f);
    glScalef(4.0f, 2.0f, 2.0f);
    DrawMyCube();
    glPopMatrix();
    // Vrchna doska
    glPushMatrix();
    glTranslatef(0.0f, 2.1f, 0.0f);
    glScalef(4.5f, 0.2f, 2.5f);
    DrawMyCube();
    glPopMatrix();
    glPopMatrix();
}

// Rakva
void DrawCoffin(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glColor3f(0.3f, 0.15f, 0.05f);
    // Telo rakvy
    glPushMatrix();
    glTranslatef(0.0f, 0.5f, 0.0f);
    glScalef(2.0f, 1.0f, 4.0f);
    DrawMyCube();
    glPopMatrix();
    // Veko rakvy
    glPushMatrix();
    glTranslatef(0.0f, 1.25f, 0.0f);
    glScalef(2.0f, 0.5f, 4.0f);
    DrawMyPyramid();
    glPopMatrix();
    glPopMatrix();
}

// Strom
void DrawTree(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);

    glPushMatrix();
    glTranslatef(0.0f, 1.5f, 0.0f);
    glScalef(0.6f, 3.0f, 0.6f);
    glColor3f(0.15f, 0.1f, 0.05f);
    DrawMyCube();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 4.0f, 0.0f);
    glScalef(4.0f, 6.0f, 4.0f);
    glColor3f(0.05f, 0.15f, 0.05f);
    DrawMyPyramid();
    glPopMatrix();

    glPopMatrix();
}

//Duch
void RenderGhostModel() {
    for (int i = 0; i < ghostLoader.LoadedMeshes.size(); i++) {

        objl::Mesh& curMesh = ghostLoader.LoadedMeshes[i];

        if (curMesh.MeshMaterial.Kd.X < 0.01f &&
            curMesh.MeshMaterial.Kd.Y < 0.01f &&
            curMesh.MeshMaterial.Kd.Z < 0.01f) {
            continue;
        }

        GLfloat diff[] = {
            curMesh.MeshMaterial.Kd.X,
            curMesh.MeshMaterial.Kd.Y,
            curMesh.MeshMaterial.Kd.Z,
            0.75f
        };

        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diff);
        glColor4f(diff[0], diff[1], diff[2], 0.75f);

        glBegin(GL_TRIANGLES);

        for (int j = 0; j < curMesh.Indices.size(); j++) {

            int index = curMesh.Indices[j];
            objl::Vertex v = curMesh.Vertices[index];

            glNormal3f(v.Normal.X, v.Normal.Y, v.Normal.Z);
            glTexCoord2f(v.TextureCoordinate.X, v.TextureCoordinate.Y);
            glVertex3f(v.Position.X, v.Position.Y, v.Position.Z);
        }

        glEnd();
    }
}

void DrawGhost(float x, float y, float z) {
    if (!showGhost) return;

    glPushMatrix();
    glTranslatef(x, y + sin(ghostAnim) * 1.5f, z);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texGhost);

    GLfloat mat_ghost[] = { 1.0f, 1.0f, 1.0f, 0.75f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_ghost);
    glColor4f(1.0f, 1.0f, 1.0f, 0.75f);

    glCullFace(GL_FRONT);
    RenderGhostModel();

    glCullFace(GL_BACK);
    RenderGhostModel();

    glDepthMask(GL_TRUE);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    glPopMatrix();
}

void OnDisplay(void) {

    //jas
    GLfloat ambient[] = { lightIntensity * 0.3f, lightIntensity * 0.3f, lightIntensity * 0.4f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    GLfloat light0Dif[] = { lightIntensity, lightIntensity, lightIntensity, 1.0f };
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Dif);

    glClearColor(0.005f, 0.005f, 0.01f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float actualCamY = playerBaseY + jumpY + cameraOffset;

    // Headbob
    actualCamY += sin(walkTime) * 0.3f;

    glLoadIdentity();

    // Baterka
    if (flashlightOn) {
        glEnable(GL_LIGHT1);
        GLfloat lightPos[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        GLfloat lightDir[] = { 0.0f, 0.0f, -1.0f };

        glLightfv(GL_LIGHT1, GL_POSITION, lightPos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, lightDir);
        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 50.0f);
        glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 10.0f); 

        GLfloat lightColor[] = { 0.9f, 0.9f, 0.8f, 1.0f };
        glLightfv(GL_LIGHT1, GL_DIFFUSE, lightColor);
    }
    else {
        glDisable(GL_LIGHT1);
    }

    gluLookAt(camX, actualCamY, camZ,
        camX + dirX, actualCamY + dirY, camZ + dirZ,
        0.0f, 1.0f, 0.0f);

    DrawMoon();

    // Vykreslenie podlahy externou texturou
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texGrass);
    glColor3f(1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (int x = -50; x < 50; x += 5) {
        for (int z = -50; z < 50; z += 5) {
            glTexCoord2f(0.0f, 0.0f); glVertex3f(x, 0.0f, z);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(x, 0.0f, z + 5);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(x + 5, 0.0f, z + 5);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(x + 5, 0.0f, z);
        }
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);

    // Vykreslenie prachu
    glDisable(GL_LIGHTING);
    glPointSize(2.5f);

    glBegin(GL_POINTS);
    glColor3f(0.5f, 0.7f, 0.5f);

    for (int i = 0; i < PARTICLE_COUNT; i++) {
        glVertex3f(particles[i].x, particles[i].y, particles[i].z);

        particles[i].y += particles[i].speed;

        if (particles[i].y > 20.0f) {
            particles[i].y = 0.0f;
            particles[i].x = (rand() % 100) - 50.0f;
            particles[i].z = (rand() % 100) - 50.0f;
        }
    }
    glEnd();
    glEnable(GL_LIGHTING);

    // Vykreslenie a svietenie svetlice
    if (isFlareActive) {
        glPushMatrix();
        glTranslatef(flareX, flareY, flareZ);

        GLfloat emit[] = { 1.0f, 0.2f, 0.0f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, emit);
        glColor3f(1.0f, 0.2f, 0.0f);
        glutSolidSphere(0.2f, 10, 10);

        GLfloat no_emit[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, no_emit);
        glPopMatrix();

        // Nastavenie dynamickeho svetla
        glEnable(GL_LIGHT2);
        GLfloat flareLightPos[] = { flareX, flareY + 0.5f, flareZ, 1.0f };
        GLfloat flareColor[] = { 1.0f, 0.4f, 0.0f, 1.0f };
        GLfloat flareAmbient[] = { 0.01f, 0.01f, 0.02f, 1.0f };

        glLightfv(GL_LIGHT2, GL_POSITION, flareLightPos);
        glLightfv(GL_LIGHT2, GL_DIFFUSE, flareColor);
        glLightfv(GL_LIGHT2, GL_AMBIENT, flareAmbient);

        // Znizeny utlm
        glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 0.17f);
        glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.07f);
    }
    else {
        glDisable(GL_LIGHT2);
    }

    // Hrob
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texNoise);
    glColor3f(1.0f, 1.0f, 1.0f);

    DrawTombstoneCross(0.0f, -18.0f);
    DrawAltar(0.0f, -14.0f);
    DrawTombstoneClassic(-7.0f, -12.0f);
    DrawObelisk(8.0f, -15.0f);

    glDisable(GL_TEXTURE_2D);

    // Les
    for (int i = -45; i <= 45; i += 8) {
        DrawTree((float)i, -45.0f);
        DrawTree((float)i, 45.0f);
        DrawTree(-45.0f, (float)i);
        DrawTree(45.0f, (float)i);
    }

    glPushMatrix();
    glTranslatef(0.0f, 2.2f, 0.0f);
    DrawCoffin(0.0f, -14.0f);
    glPopMatrix();

    DrawGhost(0.0f, 8.5f, -14.0f);

    RenderText(lastAction);

    glutSwapBuffers();
}

bool CheckCollision(float x, float z, float minX, float maxX, float minZ, float maxZ) {
    return (x > minX && x < maxX && z > minZ && z < maxZ);
}

void OnIdle() {

    // Rychlost animacii
    static int lastTime = glutGet(GLUT_ELAPSED_TIME);
    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    float deltaTime = (currentTime - lastTime) / 1000.0f;
    lastTime = currentTime;

    if (deltaTime > 0.1f) deltaTime = 0.1f;

    float fpsScale = deltaTime * 60.0f;

    // Animacia
    if (animationRunning) {
        ghostAnim += 2.0f * deltaTime;
    }

    // Rychlost hraca
    float speed = 6.0f * deltaTime;

    float nextX = camX;
    float nextZ = camZ;
    isWalking = false;

    if (keyW) { nextX += dirX * speed; nextZ += dirZ * speed; isWalking = true; }
    if (keyS) { nextX -= dirX * speed; nextZ -= dirZ * speed; isWalking = true; }
    if (keyA) { nextX += dirZ * speed; nextZ -= dirX * speed; isWalking = true; }
    if (keyD) { nextX -= dirZ * speed; nextZ += dirX * speed; isWalking = true; }

    // Headbob
    if (isWalking) {
        walkTime += 9.0f * deltaTime;
    }
    else {
        if (sin(walkTime) > 0.1f || sin(walkTime) < -0.1f) {
            walkTime += 12.0f * deltaTime;
        }
        else {
            walkTime = 0.0f;
        }
    }

    bool collision = false;

	//Kolizie s oltarom a rakvou
    float altarMinX = -2.2f, altarMaxX = 2.2f;
    float altarMinZ = -16.0f, altarMaxZ = -12.0f;
    float altarHeight = 2.3f;

    float coffinMinX = -1.0f, coffinMaxX = 1.0f;
    float coffinMinZ = -16.0f, coffinMaxZ = -12.0f;
    float coffinHeight = 3.2f;

    bool insideAltar = CheckCollision(nextX, nextZ, altarMinX, altarMaxX, altarMinZ, altarMaxZ);
    bool insideCoffin = CheckCollision(nextX, nextZ, coffinMinX, coffinMaxX, coffinMinZ, coffinMaxZ);

    if (insideAltar && jumpY < altarHeight && !insideCoffin) {
        collision = true;
    }

    if (insideCoffin && jumpY < coffinHeight) {
        collision = true;
    }

    if (!collision) {
        camX = nextX;
        camZ = nextZ;
    }
    else {
        lastAction = "Musis vyskocit vyssie!";
    }

    bool isOverCoffin = (camX > coffinMinX && camX < coffinMaxX && camZ > coffinMinZ && camZ < coffinMaxZ);
    bool isOverAltar = (camX > altarMinX && camX < altarMaxX && camZ > altarMinZ && camZ < altarMaxZ);

    float floorHeight = 0.0f;
    if (isOverCoffin) floorHeight = coffinHeight;
    else if (isOverAltar) floorHeight = altarHeight;

    // Fyzika svetlice
    if (isFlareActive) {
        flareX += flareVX * fpsScale;
        flareY += flareVY * fpsScale;
        flareZ += flareVZ * fpsScale;

        flareVY -= 0.005f * fpsScale;

        // Naraz do zeme alebo oltara
        float currentFlareFloor = (flareX > -1.5f && flareX < 1.5f && flareZ > -16.5f && flareZ < -11.5f) ? 2.3f : 0.2f;

        if (flareY <= currentFlareFloor) {
            flareY = currentFlareFloor;
            flareVX *= 0.95f;
            flareVZ *= 0.95f;
            if (flareVY < -0.05f) {
                flareVY *= -0.4f;
            }
            else {
                flareVY = 0.0f;
            }
        }

        if (glutGet(GLUT_ELAPSED_TIME) - flareSpawnTime > 10000) {
            isFlareActive = false;
        }
    }


    if (isJumping) {
        jumpY += velocityY * fpsScale;
        velocityY -= 0.007f * fpsScale;

        // Dopad
        if (jumpY <= floorHeight && velocityY < 0.0f) {
            jumpY = floorHeight;
            isJumping = false;
            lastJumpTime = glutGet(GLUT_ELAPSED_TIME);
            lastAction = isOverAltar ? "Pristal si na oltari!" : "Dopad na zem";
        }
    }
    else {
        // Padanie
        if (jumpY > floorHeight) {
            isJumping = true;
            velocityY = 0.0f;
            lastAction = "Padas dole!";
        }
    }

    // Plynuly prechod do drepu a zo skrcenia
    if (playerBaseY > targetBaseY) {
        playerBaseY -= 0.15f * fpsScale;
        if (playerBaseY < targetBaseY) playerBaseY = targetBaseY;
    }
    else if (playerBaseY < targetBaseY) {
        playerBaseY += 0.15f * fpsScale;
        if (playerBaseY > targetBaseY) playerBaseY = targetBaseY;
    }

    glutPostRedisplay();
}

void OnKeyboard(unsigned char key, int x, int y) {
    if (key == 'w' || key == 'W') keyW = true;
    if (key == 's' || key == 'S') keyS = true;
    if (key == 'a' || key == 'A') keyA = true;
    if (key == 'd' || key == 'D') keyD = true;
    if (key == 'r' || key == 'R') {
        flashlightOn = !flashlightOn;
        lastAction = flashlightOn ? "Baterka ZAPNUTA [R]" : "Baterka VYPNUTA [R]";
    }

    if (key == 'f' || key == 'F') { 
        if (!isFlareActive) {
            isFlareActive = true;
            flareX = camX;
            flareY = playerBaseY + jumpY + cameraOffset;
            flareZ = camZ;

            flareVX = dirX * 0.4f;
            flareVY = dirY * 0.4f + 0.15f;
            flareVZ = dirZ * 0.4f;

            flareSpawnTime = glutGet(GLUT_ELAPSED_TIME);
            lastAction = "Svetlica hodena [F]!";
        }
    }

    if (key == ' ') {
        int currentTime = glutGet(GLUT_ELAPSED_TIME);
        if (!isJumping && (currentTime - lastJumpTime > jumpCooldown)) {
            isJumping = true;
            velocityY = 0.2f;
            lastAction = "Skok [Space]!";
        }
    }

    if (key == 'c' || key == 'C') {
        targetBaseY = 2.5f;
        lastAction = "Skrcenie [C]";
    }

    if (key == '+' || key == '=') {
        lightIntensity += 0.1f;
        if (lightIntensity > 3.0f) lightIntensity = 3.0f;
        lastAction = "Jas zvyseny [+]";
    }

    if (key == '-') {
        lightIntensity -= 0.1f;
        if (lightIntensity < 0.1f) lightIntensity = 0.1f;
        lastAction = "Jas znizeny [-]";
    }

}

void OnKeyboardUp(unsigned char key, int x, int y) {
    if (key == 'w' || key == 'W') keyW = false;
    if (key == 's' || key == 'S') keyS = false;
    if (key == 'a' || key == 'A') keyA = false;
    if (key == 'd' || key == 'D') keyD = false;

    if (key == 'c' || key == 'C') {
        targetBaseY = 5.0f;
    }
}

void OnSpecial(int key, int x, int y) {
    if (key == GLUT_KEY_PAGE_UP && cameraOffset < 10.0f) {
        cameraOffset += 0.5f;
        lastAction = "Kamera nahor [Page up]";
    }
    if (key == GLUT_KEY_PAGE_DOWN && cameraOffset > -3.0f) {
        cameraOffset -= 0.5f;
        lastAction = "Kamera nadol [Page up]";
    }
}

int lastMouseX = -1, lastMouseY = -1;
void OnMouseMotion(int x, int y) {
    if (lastMouseX == -1) { lastMouseX = x; lastMouseY = y; }

    float sensitivity = 0.005f;
    lookYaw += (x - lastMouseX) * sensitivity;
    lookPitch -= (y - lastMouseY) * sensitivity;

    if (lookPitch > PI / 2.2f) lookPitch = PI / 2.2f;
    if (lookPitch < -PI / 2.2f) lookPitch = -PI / 2.2f;

    updateDirection();
    lastMouseX = x;
    lastMouseY = y;
}

void OnMouseClick(int button, int state, int x, int y) {
    if (state == GLUT_DOWN) {
        lastMouseX = x;
        lastMouseY = y;
    }
    else {
        lastMouseX = -1;
    }
}

void MainMenu(int option) {
    int currentTime = glutGet(GLUT_ELAPSED_TIME);

    switch (option) {
    case 1:
        camX = 0; camY = 5; camZ = 20;
        lastAction = "Reset pozicie";
        break;
    case 2:
        showGhost = !showGhost;
        lastAction = "Prepinam ducha";
        break;
    case 3:
        flashlightOn = !flashlightOn;
        lastAction = flashlightOn ? "Baterka ZAPNUTA" : "Baterka VYPNUTA";
        break;
    case 4:
        if (!isFlareActive) {
            isFlareActive = true;
            flareX = camX; flareY = playerBaseY + jumpY + cameraOffset; flareZ = camZ;
            flareVX = dirX * 0.4f; flareVY = dirY * 0.4f + 0.15f; flareVZ = dirZ * 0.4f;
            flareSpawnTime = currentTime;
            lastAction = "Svetlica hodena!";
        }
        break;
    case 5:
        if (!isJumping && (currentTime - lastJumpTime > jumpCooldown)) {
            isJumping = true;
            velocityY = 0.15f;
            lastAction = "Skok!";
        }
        break;
    case 6:
        if (targetBaseY == 5.0f) {
            targetBaseY = 2.5f;
            lastAction = "Skrcenie";
        }
        else {
            targetBaseY = 5.0f;
            lastAction = "Postavenie";
        }
        break;
    case 7:
        animationRunning = !animationRunning;
        lastAction = animationRunning ? "Animacia SPUSTENA" : "Animacia ZASTAVENA";
        break;
    case 8:
        lightIntensity += 0.05f;
        if (lightIntensity > 2.0f) lightIntensity = 2.0f;
        lastAction = "Zvyseny jas";
        break;

    case 9:
        lightIntensity -= 0.05f;
        if (lightIntensity < 0.05f) lightIntensity = 0.05f;
        lastAction = "Znizeny jas";
        break;
    case 10:
        exit(0);
        break;
    }
}

// Generovana textura
void CreateNoiseTexture() {
    const int texSize = 64;
    unsigned char texData[texSize][texSize][3];

    for (int i = 0; i < texSize; i++) {
        for (int j = 0; j < texSize; j++) {
            unsigned char color = 100 + rand() % 50;
            texData[i][j][0] = color;
            texData[i][j][1] = color;
            texData[i][j][2] = color;
        }
    }

    glGenTextures(1, &texNoise);
    glBindTexture(GL_TEXTURE_2D, texNoise);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, texSize, texSize, 0, GL_RGB, GL_UNSIGNED_BYTE, texData);
}

void OnInit() {
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);

    glEnable(GL_NORMALIZE);

    GLfloat light0Pos[] = { 0.0f, 20.0f, 0.0f, 0.0f };
    GLfloat light0Dif[] = { lightIntensity, lightIntensity, lightIntensity, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Dif);

    GLfloat ambient[] = { 0.05f, 0.05f, 0.1f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);

    glutCreateMenu(MainMenu);
    glutAddMenuEntry("Reset hraca", 1);
    glutAddMenuEntry("Zobraz/Skry ducha", 2);
    glutAddMenuEntry("Zap/Vyp baterku [R]", 3);
    glutAddMenuEntry("Hod svetlicu [F]", 4);
    glutAddMenuEntry("Skocit [Space]", 5);
    glutAddMenuEntry("Drep / Postavit sa [C]", 6);
    glutAddMenuEntry("Start/Stop animacie", 7);
    glutAddMenuEntry("Zvysit jas [+]", 8);
    glutAddMenuEntry("Znizit jas [-]", 9);
    glutAddMenuEntry("Ukoncit hru", 10);
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    // Inicializacia textur
    if (!setTexture("grass.bmp", &texGrass, true)) {
        std::cout << "Chyba: Nepodarilo sa nacitat trava.bmp!" << std::endl;
    }

    CreateNoiseTexture();

    // Načítanie 3D modelu ducha
    if (!ghostLoader.LoadFile("Ghost.obj")) {
        std::cout << "Chyba: Nepodarilo sa nacitat Ghost.obj!" << std::endl;
    }
    else {
        lastAction = "Model ducha uspesne nacity";
    }

    if (!setTexture("ghost_texture.bmp", &texGhost, true)) {
        std::cout << "Chyba: Nepodarilo sa nacitat ghost_texture.bmp!" << std::endl;
    }

    // Prach
    for (int i = 0; i < PARTICLE_COUNT; i++) {
        particles[i].x = (rand() % 100) - 50.0f;
        particles[i].y = (rand() % 20);
        particles[i].z = (rand() % 100) - 50.0f;
        particles[i].speed = (rand() % 10) / 8000.0f + 0.001f;
    }

    // HMLA
    glEnable(GL_FOG);
    GLfloat fogColor[] = { 0.005f, 0.005f, 0.01f, 1.0f };
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 15.0f);
    glFogf(GL_FOG_END, 45.0f);

    updateDirection();
}



void OnReshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)w / h, 0.1, 150.0);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Graveyard - Projekt 2026");

    glutDisplayFunc(OnDisplay);
    glutReshapeFunc(OnReshape);
    glutKeyboardFunc(OnKeyboard);
    glutKeyboardUpFunc(OnKeyboardUp);
    glutSpecialFunc(OnSpecial);
    glutMotionFunc(OnMouseMotion);
    glutMouseFunc(OnMouseClick);
    glutIdleFunc(OnIdle);

    OnInit();
    glutMainLoop();
    return 0;
}
