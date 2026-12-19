# Diseño 3D y Texturizado

Proyectos de computación gráfica y visual: escenas 3D en C++ y OpenGL con texturas aplicadas mediante coordenadas UV, modelado y luces.

## Proyectos

### Fondo marino 3D con texturas — EF Grupo 10
Escena 3D de fondo marino en OpenGL: suelo de arena, corales y algas con texturas TGA (`arena.tga`, `coral1.tga`, `coral2.tga`, `ALGAAS.tga`) aplicadas con coordenadas UV. Código en `ef-grupo10-fondo-marino/main.cpp`, proyecto Code::Blocks e informes del grupo.

### Espermatozoide y óvulo 3D texturizado — Versión final
Escena 3D texturizada en OpenGL con texturas TGA. Código en `version-final-espermatozoide/main.cpp`. Nota: algunas texturas originales pesan 50 MB y no están en el repo por tamaño.

### Figuras Semana 03
Modelo 3D `FIGURAS.stl` con su render `FIGURAS.png` y archivo de GeoGebra.

### Luces y transparencias
Captura de la actividad de luces y transparencias en computación gráfica.

## Compilar
Los proyectos OpenGL se compilan con un compilador C++ enlazando OpenGL/GLUT, por ejemplo: `g++ main.cpp -o escena -lGL -lGLU -lglut`, ejecutando desde la carpeta del proyecto para que cargue las texturas.
