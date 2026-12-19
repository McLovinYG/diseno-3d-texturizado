#ifdef _WIN32
#include <windows.h>
#endif

#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cstring>

int WIN_W = 900, WIN_H = 700;
float t_anim = 0.0f;
bool paused = false;

float temperatura = 20.0f;
float velocidadBase = 0.03f;

GLuint texSeabed = 0;

GLuint texCoral = 0;
std::vector<std::pair<float,float>> coralPos;

int numBancos = 3;
int pecesPorBanco = 8;

int floorDiv = 60;
float floorSize = 40.0f;

struct Alga3D {
	float x, z;
	float height;
	float phase;
};
std::vector<Alga3D> algas;

GLuint loadTGA(const char* filename) {
	FILE* f = fopen(filename, "rb");
	if (!f) {
		printf("No se pudo cargar la textura: %s\n", filename);
		return 0;
	}
	
	unsigned char header[18];
	fread(header, 1, 18, f);
	
	int width  = header[12] + (header[13] << 8);
	int height = header[14] + (header[15] << 8);
	int bpp    = header[16];
	
	int bytes = bpp / 8;
	int imgSize = width * height * bytes;
	
	unsigned char* data = (unsigned char*)malloc(imgSize);
	fread(data, 1, imgSize, f);
	fclose(f);
	
	for (int i = 0; i < width * height; i++) {
		unsigned char tmp = data[i * bytes];
		data[i * bytes] = data[i * bytes + 2];
		data[i * bytes + 2] = tmp;
	}
	
	GLuint tex;
	glGenTextures(1, &tex);
	
	glBindTexture(GL_TEXTURE_2D, tex);
	GLenum format = (bytes == 3) ? GL_RGB : GL_RGBA;
	glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
	
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	
	free(data);
	return tex;
}

float terrainHeight(float x, float z) {
	float h = 0.5f * sinf(0.12f * x) * cosf(0.09f * z)
		+ 0.35f * sinf(0.07f * z + 0.1f * x);
	return (h * 0.6f) - 2.0f;
}

void drawSeabedTextured() {
	if (texSeabed) {
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, texSeabed);
	} else glDisable(GL_TEXTURE_2D);
	
	glColor3f(1,1,1);
	
	for (int i = 0; i < floorDiv; i++) {
		for (int j = 0; j < floorDiv; j++) {
			
			float x0 = -floorSize + (2 * floorSize * i) / floorDiv;
			float x1 = -floorSize + (2 * floorSize * (i + 1)) / floorDiv;
			float z0 = -floorSize + (2 * floorSize * j) / floorDiv;
			float z1 = -floorSize + (2 * floorSize * (j + 1)) / floorDiv;
			
			float y00 = terrainHeight(x0,z0);
			float y01 = terrainHeight(x0,z1);
			float y10 = terrainHeight(x1,z0);
			float y11 = terrainHeight(x1,z1);
			
			glBegin(GL_QUADS);
			glNormal3f(0,1,0);
			glTexCoord2f(i/(float)floorDiv*8, j/(float)floorDiv*8);     glVertex3f(x0,y00,z0);
			glTexCoord2f(i/(float)floorDiv*8, (j+1)/(float)floorDiv*8); glVertex3f(x0,y01,z1);
			glTexCoord2f((i+1)/(float)floorDiv*8, (j+1)/(float)floorDiv*8); glVertex3f(x1,y11,z1);
			glTexCoord2f((i+1)/(float)floorDiv*8, j/(float)floorDiv*8);     glVertex3f(x1,y10,z0);
			glEnd();
		}
	}
	
	glDisable(GL_TEXTURE_2D);
}

void initCoralPositions() {
	int total = 45;
	float area = floorSize * 2.0f;
	srand(123);
	//Se agregó un random aqui para la pocisión del coral en todo el suelo (arena) pero creo q salió muy raro xd
	for (int i = 0; i < total; i++) {
		float x = -floorSize + (rand()/(float)RAND_MAX)*area;
		float z = -floorSize + (rand()/(float)RAND_MAX)*area;
		coralPos.push_back({x,z});
	}
}

void drawCorals() {
	if (!texCoral) return;
	
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, texCoral);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	
	for (auto &p : coralPos) {
		
		float x = p.first;
		float z = p.second;
		float y = terrainHeight(x,z) + 0.02f;
		float s = 0.8f;
		
		glColor4f(1,1,1,1);
		
		glBegin(GL_QUADS);
		glTexCoord2f(0,0); glVertex3f(x - s, y, z - s);
		glTexCoord2f(1,0); glVertex3f(x + s, y, z - s);
		glTexCoord2f(1,1); glVertex3f(x + s, y + 1.2f, z + s);
		glTexCoord2f(0,1); glVertex3f(x - s, y + 1.2f, z + s);
		glEnd();
	}
	
	glDisable(GL_BLEND);
	glDisable(GL_TEXTURE_2D);
}

void initAlgaePositions() {
	for (int i = 0; i < 35; i++) {
		Alga3D a;
		a.x = -15 + (rand()%300)/10.0f - 15;
		a.z = -15 + (rand()%300)/10.0f - 15;
		a.height = 1.2f + (rand()%100)/100.0f * 1.8f;
		a.phase = (rand()%628) / 100.0f;
		algas.push_back(a);
	}
}

void drawAlga(const Alga3D& a) {
	float baseY = terrainHeight(a.x,a.z);
	float sway = 10 * sinf(t_anim * 1.2f + a.phase);
	
	glPushMatrix();
	glTranslatef(a.x, baseY, a.z);
	glRotatef(sway,0,1,0);
	
	glBegin(GL_QUAD_STRIP);
	for (int i = 0; i <= 12; i++) {
		float v = i / 12.0f;
		float y = v * a.height;
		float w = 0.3f*(1-v);
		
		glColor3f(0.0f + 0.6f*(1-v), 0.7f, 0.2f + 0.4f*v);
		glVertex3f(-w,y,0);
		glVertex3f( w,y,0);
	}
	glEnd();
	
	glPopMatrix();
}

void pezModel() {
	glPushMatrix();
	glColor3f(1.0f,0.6f,0.1f);
	glScalef(1.4f,0.8f,0.8f);
	glutSolidSphere(0.9, 20, 20);
	glPopMatrix();
	
	glPushMatrix();
	glTranslatef(-1.2f,0,0);
	glRotatef(20 * sin(t_anim*6), 0,1,0);
	glColor3f(0.9f,0.4f,0.1f);
	glScalef(0.8f,1,0.2f);
	glutSolidCone(0.6f,1.2f,20,20);
	glPopMatrix();
	
	glPushMatrix();
	glColor3f(0,0,0);
	glTranslatef(0.7f,0.2f,0.35f);
	glutSolidSphere(0.12, 10, 10);
	glPopMatrix();
}


struct Banco {
	float centerX, centerZ;
	float radius;
	float speedFactor;
	float phaseOffset;
};
std::vector<Banco> bancos;

void initBancos() {
	for (int i = 0; i < numBancos; i++) {
		Banco b;
		float ang = i * (6.283f/numBancos);
		
		b.centerX = 6*cos(ang);
		b.centerZ = 6*sin(ang) - 10;
		b.radius = 7 + i*2.5f;
		b.speedFactor = 1 + 0.3f*i;
		b.phaseOffset = i*1.4f;
		
		bancos.push_back(b);
	}
}

void drawBanco(const Banco& b) {
	float vel = velocidadBase*(0.5f + temperatura*0.05f);
	float ang = t_anim*vel*b.speedFactor + b.phaseOffset;
	
	float cx = b.centerX + b.radius*cos(ang);
	float cz = b.centerZ + b.radius*sin(ang);
	float cy = 0.5f + 0.6f*sin(t_anim*0.5f);
	
	glPushMatrix();
	glTranslatef(cx,cy,cz);
	glRotatef(ang*57.3f,0,1,0);
	
	for (int i = 0; i < pecesPorBanco; i++) {
		glPushMatrix();
		
		float angLocal = (6.283f*i)/pecesPorBanco;
		
		float localR = 2.4f + 1.0f*(i % 3);
		
		float speedL = 1.5f + 0.2f*i;
		float ampY = 0.6f + 0.02f*temperatura;
		
		float lx = localR * cos(t_anim*vel*speedL + angLocal);
		float lz = localR * sin(t_anim*vel*speedL + angLocal);
		float ly = 0.25f*sin(t_anim*vel*speedL*1.3f + angLocal)*ampY;
		
		glTranslatef(lx*1.5f, ly, lz*1.4f);
		
		glRotatef(-(t_anim*speedL*vel + angLocal)*57.3f + 90, 0,1,0);
		
		glScalef(0.8f,0.8f,0.8f);
		pezModel();
		glPopMatrix();
	}
	
	glPopMatrix();
}

void activarIluminacionAzul() {
	glEnable(GL_LIGHTING);
	glEnable(GL_LIGHT0);
	
	GLfloat amb[]  = {0.02f,0.06f,0.12f,1};
	GLfloat dif[]  = {0.15f,0.35f,0.75f,1};
	GLfloat esp[]  = {0.1f,0.1f,0.15f,1};
	GLfloat pos[]  = {0,25,5,1};
	
	glLightfv(GL_LIGHT0,GL_AMBIENT,amb);
	glLightfv(GL_LIGHT0,GL_DIFFUSE,dif);
	glLightfv(GL_LIGHT0,GL_SPECULAR,esp);
	glLightfv(GL_LIGHT0,GL_POSITION,pos);
}

void drawString(float x, float y, const char* s) {
	glRasterPos2f(x,y);
	while(*s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *s++);
}

void drawHUD() {
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(0, WIN_W, 0, WIN_H, -1, 1);
	
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
	char txt[128];
	sprintf(txt, "Temperatura: %.1f (+/-)  Estado: %s",
			temperatura, paused?"PAUSA":"RUN");
	glColor3f(1,1,1);
	drawString(10, WIN_H-25, txt);
	glPopMatrix();
	glPopMatrix();
	
	glMatrixMode(GL_MODELVIEW);
}

void display() {
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(55,(float)WIN_W/WIN_H,0.1,500);
	
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	gluLookAt(0,8,28, 0,2,0, 0,1,0);
	
	activarIluminacionAzul();
	
	glDisable(GL_LIGHTING);
	glBegin(GL_QUADS);
	glColor3f(0.4f,0.8f,0.95f); glVertex3f(-200,100,-200);
	glColor3f(0.4f,0.8f,0.95f); glVertex3f( 200,100,-200);
	glColor3f(0.02f,0.12f,0.25f); glVertex3f( 200,-50,-200);
	glColor3f(0.02f,0.12f,0.25f); glVertex3f(-200,-50,-200);
	glEnd();
	glEnable(GL_LIGHTING);
	
	drawSeabedTextured();
	
	drawCorals();
	
	for (auto &a : algas) drawAlga(a);
	
	for (auto &b : bancos) drawBanco(b);
	
	glDisable(GL_LIGHTING);
	drawHUD();
	glEnable(GL_LIGHTING);
	
	glutSwapBuffers();
}

void idle() {
	if (!paused) {
		float tempFactor = 0.02f + 0.002f * temperatura;
		t_anim += velocidadBase * tempFactor * 60 * 0.016f;
	}
	glutPostRedisplay();
}

void keyboard(unsigned char key, int x, int y) {
	if (key == 27) exit(0);
	
	if (key == '+') temperatura += 1;
	if (key == '-') temperatura -= 1;
	
	if (key == 'p' || key=='P') paused = !paused;
	
	if (temperatura < 0) temperatura = 0;
	if (temperatura > 100) temperatura = 100;
}

void reshape(int w, int h) {
	WIN_W = (w<1?1:w);
	WIN_H = (h<1?1:h);
	glViewport(0,0,WIN_W,WIN_H);
}

void initGL() {
	glClearColor(0.02f,0.06f,0.12f,1);
	glEnable(GL_DEPTH_TEST);
	glShadeModel(GL_SMOOTH);
	
	texSeabed = loadTGA("arena.tga");
	
	// PROFE ES UN INTENTO DE ALGO :(
	texCoral = loadTGA("coral2.tga");
	initCoralPositions();
	
	initAlgaePositions();
	initBancos();
}

int main(int argc, char** argv) {
	glutInit(&argc,argv);
	glutInitWindowSize(WIN_W,WIN_H);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutCreateWindow("Migración de Peces 3D");
	
	initGL();
	
	glutDisplayFunc(display);
	glutIdleFunc(idle);
	glutKeyboardFunc(keyboard);
	glutReshapeFunc(reshape);
	
	glutMainLoop();
	return 0;
}
