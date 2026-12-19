#include <GL/glut.h>
#include <fstream>
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GL_BGR
#define GL_BGR 0x80E0
#endif

#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif

const int fps = 60;
float angulo = 0.0f;
bool mostrarTodas = false;
bool mostrarCreditos = false;
float angulos[9] = {0};

struct TGAImage {
	GLubyte* data;
	GLuint width, height;
	GLuint bpp;
	GLuint ID;
};

TGAImage imagenes[9];
int currentImageIndex = 0;
const char* archivos[] = {
	"1.tga", "2.tga", "3.tga",
		"4.tga", "5.tga", "6.tga",
		"7.tga", "8.tga", "9.tga"
};
const char* textos[] = {
	"Seis Semanas", "Ocho Semanas", "Diez Semanas",
		"Doce Semanas", "Catorce Semanas",
		"Veinte Semanas", "Veintidos Semanas", "Veintisiete Semanas",
		"Treinta Semanas"
};
const char* descripciones[] = {
	"Comienza a latir el corazón y se forman los brotes de brazos y piernas.",
		"Ya se distinguen los dedos y se desarrolla la estructura del rostro.",
		"Se forman órganos clave como riñones e intestinos.",
		"Empiezan a desarrollarse las cuerdas vocales y uñas.",
		"El feto puede mover la cabeza y hacer expresiones faciales.",
		"Ya responde a sonidos; crecimiento acelerado del cerebro.",
		"Desarrolla sentido del gusto y mejora su coordinación.",
		"Los pulmones y el sistema nervioso se preparan para funcionar.",
		"El feto adopta posición para el nacimiento y aumenta de peso."
};

TGAImage ovulo, esperma;
float espermaX, espermaY;
float velocidad = 2.0f;
bool fecundado = false;
bool absorbiendo = false;
bool animar = false;
float zoom = 1.0f;
float escalaEsperma = 1.0f;
int ancho = 800, alto = 600;
int botonX = 20, botonY = 20, botonW = 250, botonH = 50;
bool modoFecundacion = true;

bool cargarTGA(const char* filename, TGAImage &img) {
	GLubyte header[18];
	std::ifstream file(filename, std::ios::binary);
	if (!file) return false;
	file.read((char*)header, 18);
	img.width  = header[12] + (header[13] << 8);
	img.height = header[14] + (header[15] << 8);
	img.bpp    = header[16];
	GLuint imageSize = img.width * img.height * (img.bpp / 8);
	img.data = new GLubyte[imageSize];
	file.read((char*)img.data, imageSize);
	file.close();
	glGenTextures(1, &img.ID);
	glBindTexture(GL_TEXTURE_2D, img.ID);
	GLenum format = (img.bpp == 32) ? GL_BGRA : GL_BGR;
	glTexImage2D(GL_TEXTURE_2D, 0, format, img.width, img.height, 0, format, GL_UNSIGNED_BYTE, img.data);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	return true;
}

void dibujarRect(float x, float y, float w, float h, float r, float g, float b) {
	glColor3f(r, g, b);
	glBegin(GL_QUADS);
	glVertex2f(x, y); glVertex2f(x + w, y);
	glVertex2f(x + w, y + h); glVertex2f(x, y + h);
	glEnd();
}

void dibujarImagen(GLuint id, float x, float y, float w, float h, float escala = 1.0f, bool invertir = false) {
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, id);
	glColor3f(1, 1, 1);
	glPushMatrix();
	glTranslatef(x + w / 2, y + h / 2, 0);
	glScalef(escala, invertir ? -escala : escala, 1);
	glTranslatef(-w / 2, -h / 2, 0);
	glBegin(GL_QUADS);
	glTexCoord2f(0, 0); glVertex2f(0, 0);
	glTexCoord2f(1, 0); glVertex2f(w, 0);
	glTexCoord2f(1, 1); glVertex2f(w, h);
	glTexCoord2f(0, 1); glVertex2f(0, h);
	glEnd();
	glPopMatrix();
	glDisable(GL_TEXTURE_2D);
}

void mostrarTexto(const char* txt, float x, float y) {
	glColor3f(0, 0, 0);
	glRasterPos2f(x, y);
	for (; *txt; txt++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *txt);
}

void mostrarTextoMultilinea(const char* txt, float x, float y, int maxPorLinea = 40, int espaciadoY = 25) {
	glColor3f(0, 0, 0);
	std::string texto(txt);
	std::string linea;
	int contador = 0;
	for (size_t i = 0; i < texto.length(); ++i) {
		linea += texto[i];
		contador++;
		if (contador >= maxPorLinea && texto[i] == ' ') {
			glRasterPos2f(x, y);
			for (char c : linea) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
			y -= espaciadoY;
			linea.clear();
			contador = 0;
		}
	}
	if (!linea.empty()) {
		glRasterPos2f(x, y);
		for (char c : linea) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
	}
}

void mostrarCreditosPantalla() {
	mostrarTextoMultilinea(
						   "Proyecto: Simulacion de Fecundacion y Etapas del Embarazo",
						   -500, 420, 60);
	
	mostrarTextoMultilinea(
						   "Autores: ALDHAIR LUJAN, ALEX LAHUANAMPA, BRYAM ARANGURI, "
						   "GIANFRANCO DONAYRE, KAREN ROZAS, MIGUEL RETUERTO, WILLIAMS VILCHEZ",
						   -500, 370, 50,35);
	
	mostrarTexto("Curso: Computacion Grafica y Visual", -500, 260);
	
}


void display() {
	glClear(GL_COLOR_BUFFER_BIT);
	glLoadIdentity();
	if (modoFecundacion) {
		glClearColor(fecundado ? 0.9f : 1.0f, 1.0f, fecundado ? 0.9f : 1.0f, 1.0f);
		glScalef(zoom, zoom, 1);
		dibujarImagen(ovulo.ID, ancho - 400, alto/2 - 150, 300, 300);
		dibujarImagen(esperma.ID, espermaX / zoom, espermaY / zoom, 200, 200, escalaEsperma);
		if (fecundado && escalaEsperma <= 0.05f)
			mostrarTexto("Fecundacion completada!", (ancho/2 - 100)/zoom, (alto - 40)/zoom);
		glLoadIdentity();
		dibujarRect(botonX, botonY, botonW, botonH, 0.7f, 0.9f, 1.0f);
		mostrarTexto("Ver Etapas del Embarazo", botonX + 15, botonY + 20);
	} else {
		glClearColor(1.0f, 0.75f, 0.8f, 1.0f);
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		glOrtho(-600, 600, -600, 600, -600, 600);
		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		if (mostrarTodas) {
			int idx = 0;
			for (int r = 0; r < 3; r++) {
				for (int c = 0; c < 3; c++) {
					glPushMatrix();
					float x = (c - 1) * 400;
					float y = (1 - r) * 400;
					glTranslatef(x, y, 0);
					glRotatef(angulos[idx], 0, 1, 0);
					dibujarImagen(imagenes[idx].ID, -150, -150, 300, 300, 1.0f, true);
					glPopMatrix();
					mostrarTexto(textos[idx], x - 100, y - 180);
					idx++;
				}
			}
		} else {
			glPushMatrix();
			glRotatef(angulo, 0, 1, 0);
			dibujarImagen(imagenes[currentImageIndex].ID, -150, -150, 300, 300, 1.0f, true);
			glPopMatrix();
			mostrarTexto(textos[currentImageIndex], -150, -380);
			mostrarTextoMultilinea(descripciones[currentImageIndex], -250, -420, 35,35);
			dibujarRect(-500, -30, 80, 60, 1, 1, 1);
			dibujarRect(420, -30, 80, 60, 1, 1, 1);
			dibujarRect(-80, -580, 160, 60, 1, 1, 1);
			mostrarTexto("<", -480, 0);
			mostrarTexto(">", 450, 0);
			mostrarTexto(mostrarTodas ? "Volver" : "Ver Todo", -60, -550);
		}
		if (mostrarCreditos) mostrarCreditosPantalla();
	}
	glutSwapBuffers();
}

void timer(int v) {
	if (!modoFecundacion) {
		if (mostrarTodas) {
			for (int i = 0; i < 9; ++i) {
				angulos[i] += 0.3f;
				if (angulos[i] >= 360.0f) angulos[i] -= 360.0f;
			}
		} else {
			angulo += 0.3f;
			if (angulo >= 360.0f) angulo -= 360.0f;
		}
		glutPostRedisplay();
		glutTimerFunc(1000/fps, timer, 0);
		return;
	}
	if (animar) {
		float destinoX = ancho - 400 + 150 - 100;
		if (!fecundado && espermaX < destinoX) espermaX += velocidad;
		else if (!fecundado) fecundado = absorbiendo = true;
		else if (absorbiendo && escalaEsperma > 0.05f) escalaEsperma -= 0.02f;
		else absorbiendo = false;
	}
	glutPostRedisplay();
	glutTimerFunc(16, timer, 0);
}

void reshape(int w, int h) {
	if (!h) h = 1;
	glViewport(0, 0, w, h);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	modoFecundacion ? gluOrtho2D(0, w, 0, h) : glOrtho(-600, 600, -600, 600, -600, 600);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	ancho = w;
	alto = h;
}

void mouse(int b, int st, int x, int y) {
	if (st != GLUT_DOWN) return;
	if (modoFecundacion) {
		y = alto - y;
		if (x >= botonX && x <= botonX + botonW && y >= botonY && y <= botonY + botonH) modoFecundacion = false;
		else animar = true;
	} else {
		int width = glutGet(GLUT_WINDOW_WIDTH);
		int height = glutGet(GLUT_WINDOW_HEIGHT);
		float fx = (float)x / width * 1200.0f - 600.0f;
		float fy = -((float)y / height * 1200.0f - 600.0f);
		if (mostrarTodas && fx >= -80 && fx <= 80 && fy >= -580 && fy <= -520) mostrarTodas = false;
		else {
			if (fx >= -500 && fx <= -420 && fy >= -30 && fy <= 30) currentImageIndex = (currentImageIndex - 1 + 9) % 9;
			if (fx >= 420 && fx <= 500 && fy >= -30 && fy <= 30) currentImageIndex = (currentImageIndex + 1) % 9;
			if (fx >= -80 && fx <= 80 && fy >= -580 && fy <= -520) mostrarTodas = true;
		}
	}
	glutPostRedisplay();
}

void teclado(unsigned char key, int x, int y) {
	if (key == 'r') {
		modoFecundacion = true;
		fecundado = false;
		escalaEsperma = 1.0f;
		espermaX = 0;
		animar = false;
	}
	if (key == 'm') mostrarTodas = !mostrarTodas;
	if (key == 'c') mostrarCreditos = !mostrarCreditos;
	if (key == 27) exit(0);
	glutPostRedisplay();
}

void init() {
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	if (!cargarTGA("ovutga.tga", ovulo)) std::cerr << "Error al cargar ovutga.tga\n";
	if (!cargarTGA("espertga.tga", esperma)) std::cerr << "Error al cargar espertga.tga\n";
	espermaX = 0;
	espermaY = alto / 2 - 100;
	for (int i = 0; i < 9; ++i) {
		if (!cargarTGA(archivos[i], imagenes[i])) {
			std::cerr << "Error cargando: " << archivos[i] << "\n";
			exit(1);
		}
	}
}

int main(int argc, char** argv) {
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
	glutInitWindowSize(ancho, alto);
	glutCreateWindow("Fecundacion y Etapas del Embarazo");
	init();
	glutDisplayFunc(display);
	glutReshapeFunc(reshape);
	glutMouseFunc(mouse);
	glutKeyboardFunc(teclado);
	glutTimerFunc(0, timer, 0);
	glutMainLoop();
	return 0;
}
