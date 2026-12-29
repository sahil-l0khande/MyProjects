g++ -c -o OGL.o OGL.cpp -I/usr/include -I/usr/include/GL
g++ -o OGL OGL.o -lX11 -lGL -lGLEW 

