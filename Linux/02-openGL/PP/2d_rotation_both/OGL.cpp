// Standard header files
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>     // for memset

// xlib header files
#include <X11/Xlib.h>
#include <X11/Xutil.h>  // For visualinfo related 
#include <X11/XKBlib.h>

// OpenGL related headerfiles
#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include "vmath.h"
using namespace vmath;

// MACROS
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

// global variables
Display* gpDisplay = NULL;
XVisualInfo *visualInfo = NULL; // hardware visual capacities info baddal sangnar struct 
Window window;          // Window handler/ID
Colormap colormap;      // hardware DS ahe and colors , Graphic card chya memory la color cells astat ani tyachya anek cells la colormap 
Bool bFullScreen = False;

 
Bool bActiveWindow = False;

// OpenGl related globalvariable
GLXContext glxContext = NULL;

// Variables related to file I/O
char gszLogFileName[] = "Log.txt";
FILE* gpFile = NULL;


// Shader related global variables
GLuint shaderProgramObject = 0;

enum {
    AMC_ATTRIBUTE_POSITION = 0,
    AMC_ATTRIBUTE_COLOR,
};

GLuint vao_triangle = 0;
GLuint vao_rectangle = 0;

GLuint vbo_position_triangle = 0;
GLuint vbo_position_rectangle = 0;

GLuint vbo_color_triangle = 0;
GLuint vbo_color_rectangle = 0;

GLuint mvpMatrixUniform = 0;

mat4 perspectiveProjectionMatrix;

GLfloat angleTriangle = 0.0f;
GLfloat angleRectangle = 0.0f;


int main(void)
{
    // Function declarations
    void toggleFullScreen(void);
    void MessageBox(const char* );
    int initialize(void);
    void resize(int, int);
    void display(void);
    void update(void);
    void uninitialize(void);

    // Variable declarations
    int defaultScreen;
    int defaultDepth;
    XSetWindowAttributes windowAttributes;
    Atom windowManagerDeleteAtom;
    XEvent event;
    Screen* screen = NULL;
    int screenWidth, screenHeight;
    KeySym keySym;
    char keys[26];  // This is convension because of no of alphabates, We need only 0th index
    /* pfd equivallent */
    int framebufferAttributes[] = 
                                    {
                                        GLX_DOUBLEBUFFER,
                                        GLX_RGBA,
                                        GLX_RED_SIZE, 8,
                                        GLX_GREEN_SIZE, 8,
                                        GLX_BLUE_SIZE, 8,
                                        GLX_ALPHA_SIZE, 8,
                                        GLX_DEPTH_SIZE, 24,
                                        None
                                    };
    Bool bDone = False;


    // code
    // Create log file
	gpFile = fopen(gszLogFileName, "w");
	if (gpFile == NULL) {
		MessageBox("Log file creation failed");
		exit(0);  // -1 nahi kel karan hi system madhun aleli error ahe , apli nahi
	}
	else {
		fprintf(gpFile, "Program started successfully\n");
	}

    // Open connection with x server
    gpDisplay = XOpenDisplay(NULL);     // client is opening connection with xserver, NULL for jo asel number display la to ghe
    if (gpDisplay == NULL) {
        fprintf(gpFile,"XopenDisplay() failed\n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Create the default screen
    defaultScreen = XDefaultScreen(gpDisplay); // Opened display la vicharta , TU jo client server mdhla interface ahe default screen cha number return kr

    // Get default depth 
    defaultDepth = XDefaultDepth(gpDisplay, defaultScreen);

    // Get visual info
    visualInfo = glXChooseVisual(gpDisplay, defaultScreen, framebufferAttributes);
    if (visualInfo == NULL) {
        fprintf(gpFile,"XMatchVisualInfo() failed\n");
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Set window attributes (window chya properties set kara)
    memset((void*)&windowAttributes, 0, sizeof(XSetWindowAttributes));
    windowAttributes.border_pixel = 0;  // not know , use default
    windowAttributes.background_pixmap = 0;    // Background la image dyaychiye ka , ppm (portable pixmap), we want color not image
    windowAttributes.background_pixel = XBlackPixel(gpDisplay, visualInfo->screen); // We have 2 different screen by data structs , both are same but  we use visual info wali
    windowAttributes.colormap = XCreateColormap(gpDisplay, 
                                                XRootWindow(gpDisplay, visualInfo->screen),
                                                visualInfo->visual,
                                                AllocNone
                                                );
    colormap = windowAttributes.colormap;
    windowAttributes.event_mask = KeyPressMask | ButtonPressMask | FocusChangeMask | StructureNotifyMask | ExposureMask;

    // Create the window
    window = XCreateWindow(
                    gpDisplay,
                    XRootWindow(gpDisplay, visualInfo->screen),
                    0,
                    0,
                    WIN_WIDTH,
                    WIN_HEIGHT,
                    0,
                    visualInfo->depth,
                    InputOutput,
                    visualInfo->visual,
                    CWBorderPixel | CWBackPixel | CWEventMask | CWColormap,
                    &windowAttributes
    );

    if (!window) {
        fprintf(gpFile,"XCreateWindow() failed\n");
        uninitialize();
        exit(EXIT_FAILURE);

    }

    // Create atom for window manager to destroy the window
    windowManagerDeleteAtom = XInternAtom(gpDisplay, "WM_DELETE_WINDOW", True);     // Window manage la command dene
    XSetWMProtocols(gpDisplay, window, &windowManagerDeleteAtom, 1);

    // Set window title
    XStoreName(gpDisplay, window, "SRL Xwindow");

    // Map the window to show it
    XMapWindow(gpDisplay, window);

    // Centering of window
    screen = XScreenOfDisplay(gpDisplay, visualInfo->screen);
    screenWidth = XWidthOfScreen(screen);
    screenHeight = XHeightOfScreen(screen);
    XMoveWindow(gpDisplay, window, screenWidth / 2 - WIN_WIDTH / 2, screenHeight/2 - WIN_HEIGHT / 2);
    
    // Initialize
    int iResult = initialize();
    if (iResult == -1) {
        uninitialize();
        exit(EXIT_FAILURE);
    }

    // Game loop
    while (bDone == False)
    {
        while (XPending(gpDisplay))
        {
            XNextEvent(gpDisplay, &event);
            switch (event.type)
            {
            case MapNotify:
                break;
            case FocusIn:
                bActiveWindow = True;
                break;
            case FocusOut:
                break;
            case ConfigureNotify:
                resize(event.xconfigure.width, event.xconfigure.height);
                break;
            case KeyPress:
                // For escape key
                keySym = XkbKeycodeToKeysym(gpDisplay, event.xkey.keycode, 0, 0);
                switch (keySym)
                {
                case XK_Escape:
                    bDone = True;
                    break;
                default:
                    break;
                }

                // For alphabtic keypress
                XLookupString(&event.xkey, keys, sizeof(keys), NULL, NULL);
                switch (keys[0])
                {
                case 'f':
                case 'F':
                    if (bFullScreen == False)
                    {
                        toggleFullScreen();
                        bFullScreen = True;
                    }
                    else
                    {
                        toggleFullScreen();
                        bFullScreen = False;
                    }
                    break;
                default:
                    break;
                }
                break;
            case ButtonPress:
                break;
            case Expose:
                break;
            case 33:
                bDone = True;
                break;
            default:
                break;
            }
        }

        // Rendering
        if (bActiveWindow == True) {
            display();

            update();
        }
    }

    uninitialize();
    return 0;
}

void toggleFullScreen(void)
{
    // Code
    Atom windowManagerNormalStateAtom = XInternAtom(gpDisplay, "_NET_WM_STATE", False); // _NET is we are using xprotol's atom 
    Atom windowManagerFullScreenStateAtom = XInternAtom(gpDisplay, "_NET_WM_STATE_FULLSCREEN", False);
    XEvent event;

    memset((void*)&event, 0, sizeof(XEvent));

    event.type = ClientMessage;
    event.xclient.window =  window; // kontya window sathi janar ahe ha event
    event.xclient.message_type = windowManagerNormalStateAtom;
    event.xclient.format = 32;
    event.xclient.data.l[0] = bFullScreen ? 0 : 1; // l for long 
    event.xclient.data.l[1] = windowManagerFullScreenStateAtom;
    
    // send above event to XServer
    XSendEvent(
        gpDisplay, 
        XRootWindow(gpDisplay, visualInfo->screen),
        False,
        SubstructureNotifyMask,
        &event
        );        
}

int initialize(void)
{
    // Function Declarations
    void printGLInfo(void);
    void uninitialize();
    void resize(int width, int height);

    // Variable declarations
    GLenum glewresult;

    // Code

    // Create GLX rendering context
    glxContext = glXCreateContext(gpDisplay, visualInfo, NULL, GL_TRUE);
    if (glxContext == NULL) {
        fprintf(gpFile, "glXCreateContext() failed\n");
        return -1;
    }

    // Make this rendering context as current context
    if (glXMakeCurrent(gpDisplay, window, glxContext) == False) {
        fprintf(gpFile, "glXMakeCurrent() failed\n");
        return -2;
    }

    // Initialize glew
    glewresult = glewInit();
    if (glewresult != GLEW_OK) {
        fprintf(gpFile, "glewInit() failed\n");
        return -3;
    }

    // Vertex shader
	const GLchar *vertexShaderSourceCode = 
		"#version 460 core\n" \
		"in vec4 aPosition;\n" \
		"uniform mat4 uMVPMatrix;\n" \
		"in vec4 aColor;\n" \
		"out vec4 out_color;\n" \
		"void main(void)\n" \
		"{\n" \
		"gl_Position = uMVPMatrix *  aPosition;\n" \
		"out_color = aColor;\n" \
		"}\n";
	
	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL);
	glCompileShader(vertexShaderObject);
	
	GLint status = 0;
	GLint infoLogLength = 0;
	GLchar* szInfoLog = NULL;

	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status);
	if (status == GL_FALSE) {
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		if (infoLogLength > 0) {
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			if (szInfoLog != NULL) {
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog);
				fprintf(gpFile, "VERTEX SHADER COMPILATION LOG = %s\n", szInfoLog);
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		uninitialize();
	}

	// FRAGMENT SHADER
	const GLchar* fragmentShaderSourceCode =
		"#version 460 core\n" \
		"in vec4 out_color;\n" \
		"out vec4 FragColor;\n" \
		"void main(void)\n" \
		"{\n" \
		"FragColor = out_color;\n" \
		"}\n";

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL);
	glCompileShader(fragmentShaderObject);

	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status);
	if (status == GL_FALSE) {
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		if (infoLogLength > 0) {
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			if (szInfoLog != NULL) {
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog);
				fprintf(gpFile, "FRAGMENT SHADER COMPILATION LOG = %s\n", szInfoLog);
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		uninitialize();
	}

	// Create, attach, link shader 
	shaderProgramObject = glCreateProgram();
	glAttachShader(shaderProgramObject, vertexShaderObject);
	glAttachShader(shaderProgramObject, fragmentShaderObject);
	// bind Shader Attribute at cerrtain index in shader to same index in host program
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor");
	glLinkProgram(shaderProgramObject);

	status = 0;
	infoLogLength = 0;
	szInfoLog = NULL;

	glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &status);
	if (status == GL_FALSE) {
		glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength);
		if (infoLogLength > 0) {
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
			if (szInfoLog != NULL) {
				glGetProgramInfoLog(shaderProgramObject, infoLogLength, NULL, szInfoLog);
				fprintf(gpFile, "SHADER LINK LOG = %s\n", szInfoLog);
				free(szInfoLog);
				szInfoLog = NULL;
			}
		}
		uninitialize();
	}
	
	// Get the required uniform location from the shader
	mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");

	// Provide vertex position, color, normal , coord etc
	const GLfloat triangle_position[] = {
		0.0f, 1.0f, 0.0f,
		-1.0f, -1.0f, 0.0f,
		1.0f, -1.0f, 0.0f
	};

	const GLfloat triangle_color[] = {
	    1.0f, 0.0f, 0.0f,	// RED
		0.0f, 1.0f, 0.0f,	// Green
		0.0f, 0.0f, 1.0f	// Blue

	};

	const GLfloat rectangle_position[] = {
		1.0f, 1.0f, 0.0f,
		-1.0f, 1.0f, 0.0f,
		-1.0f, -1.0f, 0.0f,
		1.0f, -1.0f, 0.0f
	};

	const GLfloat rectangle_color[] = {
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f
	};

	// TRIANGLE 

	// Vertex array object for arrays of vertex attributes
	glGenVertexArrays(1, &vao_triangle);
	glBindVertexArray(vao_triangle);
	
	// Position
	glGenBuffers(1, &vbo_position_triangle);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_triangle);
	glBufferData(GL_ARRAY_BUFFER, sizeof(triangle_position), triangle_position, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	glBindBuffer(GL_ARRAY_BUFFER, 0);


	// color
	glGenBuffers(1, &vbo_color_triangle);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_color_triangle);
	glBufferData(GL_ARRAY_BUFFER, sizeof(triangle_color), triangle_color, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	glBindVertexArray(0);

	// RECTANGLE 

	// Vertex array object for arrays of vertex attributes
	glGenVertexArrays(1, &vao_rectangle);
	glBindVertexArray(vao_rectangle);

	// Position
	glGenBuffers(1, &vbo_position_rectangle);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_rectangle);
	glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_position), rectangle_position, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
	glBindBuffer(GL_ARRAY_BUFFER, 0);


	// color
	glGenBuffers(1, &vbo_color_rectangle);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_color_rectangle);
	glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_color), rectangle_color, GL_STATIC_DRAW);
	glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	glBindVertexArray(0);

	// From here onwards openGL code starts
	glClearDepth(1.0f);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);

	// Tell opengl to chose the color to clear the screen
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

	perspectiveProjectionMatrix = mat4::identity(); // Analogous to glLOadidentity

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	return (0);
}

void printGLInfo(void)
{
	// code
    FILE* fp = NULL;
    char buf[128] = {0};
    char output[1024] = {0};

	// Print openGL info
	fprintf(gpFile, "OPENGL INFORMATION\n");
	fprintf(gpFile, "******************\n");

    fp = popen("glxinfo | grep OpenGL", "r");
    if (fp == NULL) {
        fprintf(gpFile, "glxinfo command failed\n");
        pclose(fp);
        return;
    }
    

    while (fgets(buf, sizeof(buf), fp) != NULL) {
        strcat(output, buf);
    }

    fprintf(gpFile, "%s", output);

	// fprintf(gpFile, "openGL vendor : %s \n", glGetString(GL_VENDOR));
	// fprintf(gpFile, "openGL renderer : %s \n", glGetString(GL_RENDERER));
	// fprintf(gpFile, "openGL version : %s \n", glGetString(GL_VERSION));
	fprintf(gpFile, "******************\n");
    pclose(fp);
}

void MessageBox(const char *message) {
    char command[512];
    snprintf(command, sizeof(command), "xmessage -center \"%s\"", message);
    system(command);
}

void resize(int width, int height)
{
    // Code

    if (height <= 0) height = 1;

    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    perspectiveProjectionMatrix = vmath::perspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 100.0f);
}

void display(void)
{
    // Code

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
// Use shader program object
	glUseProgram(shaderProgramObject);

	// TRIANGLE

	// Transformations
	mat4 modelViewMatrix = mat4::identity();  // Disaplay glloadidentity() for model view matrix
	mat4 translationMatrix = mat4::identity();
	translationMatrix = vmath::translate(-1.5f, 0.0f, -6.0f);
	mat4 rotationMatrix = mat4::identity();
	rotationMatrix = vmath::rotate(angleTriangle, 0.0f, 1.0f, 0.0f);
	modelViewMatrix =  translationMatrix * rotationMatrix;		// order is important here
	mat4 modelViewProjectionMatrix = mat4::identity();
	modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;	// Order is important

	// Send above matrix to vertex shader in uniform
	glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);


	// Bind with vao
	glBindVertexArray(vao_triangle);

	// Draw the vertex arrays
	glDrawArrays(GL_TRIANGLES, 0, 3);   // IThe shader run zala actual
	glBindVertexArray(0);

	// RECTANGLE

	// Transformations
	modelViewMatrix = mat4::identity();  // Disaplay glloadidentity() for model view matrix
	translationMatrix = mat4::identity();
	translationMatrix = vmath::translate(1.5f, 0.0f, -6.0f);
	rotationMatrix = mat4::identity();
	rotationMatrix = vmath::rotate(angleRectangle, 1.0f, 0.0f, 0.0f);
	modelViewMatrix = translationMatrix * rotationMatrix;
	modelViewProjectionMatrix = mat4::identity();
	modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;	// Order is important

	// Send above matrix to vertex shader in uniform
	glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);


	// Bind with vao
	glBindVertexArray(vao_rectangle);

	// Draw the vertex arrays
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);   // IThe shader run zala actual
	glBindVertexArray(0);

	// Unuse shader program object
	glUseProgram(0);
    glXSwapBuffers(gpDisplay, window);
}

void update(void)
{
    // Code

    // TRINGLE
    angleTriangle = angleTriangle + 1.0f;

    if (angleTriangle >= 360.0f) {
        angleTriangle = angleTriangle - 360.0f;
    }

    // Rectangle
    angleRectangle = angleRectangle - 1.0f;

    if (angleRectangle <= 0.0f) {
        angleRectangle = angleRectangle + 360.0f;
    }
}

void uninitialize(void)
{
    // Function declarations
	void toggleFullScreen(void);

	// Code

	// if user is exiting in full screen then restore it to normal 
	if (bFullScreen == True) {
		toggleFullScreen();
		bFullScreen = False;
	}
	
	// Free vbo of color
	if (vbo_color_triangle) {
		glDeleteBuffers(1, &vbo_color_triangle);
		vbo_color_triangle = 0;
	}

	// Free vbo of position
	if (vbo_position_triangle) {
		glDeleteBuffers(1, &vbo_position_triangle);
		vbo_position_triangle = 0;
	}

	if (vbo_color_rectangle) {
		glDeleteBuffers(1, &vbo_color_rectangle);
		vbo_color_rectangle = 0;
	}

	// Free vbo of position
	if (vbo_position_rectangle) {
		glDeleteBuffers(1, &vbo_position_rectangle);
		vbo_position_rectangle = 0;
	}

	// Free vao
	if (vao_triangle) {
		glDeleteVertexArrays(1, &vao_triangle);
		vao_triangle = 0;
	}

	if (vao_rectangle) {
		glDeleteVertexArrays(1, &vao_rectangle);
		vao_rectangle = 0;
	}

	// Detach, delete shader Objects and delete shaderProgramObject
	if (shaderProgramObject) {
		glUseProgram(shaderProgramObject);
		GLint numShaders;
		glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders);
		if (numShaders > 0) {
			GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
			if (pShaders != NULL) {
				glGetAttachedShaders(shaderProgramObject, numShaders, NULL, pShaders);
				for (GLint i = 0; i < numShaders; i++) {
					glDetachShader(shaderProgramObject, pShaders[i]);
					glDeleteShader(pShaders[i]);
					pShaders[i] = 0;
				}
			}
			free(pShaders);
			pShaders = 0;
		}
		glUseProgram(0);
		glDeleteProgram(shaderProgramObject);
		shaderProgramObject = 0;
	}

    GLXContext currentContext = glXGetCurrentContext();
    if (currentContext && currentContext == glxContext) {
        glXMakeCurrent(gpDisplay, 0, 0);
    }

    if (glxContext) {
        glXDestroyContext(gpDisplay, glxContext);
        glxContext = NULL;
    }

    if (visualInfo) {
        free(visualInfo);
        visualInfo = NULL;
    }
    
    if (window) {
        XDestroyWindow(gpDisplay, window);
    }

    if (colormap) {
        XFreeColormap(gpDisplay, colormap);
    }

    if (gpDisplay) {
        XCloseDisplay(gpDisplay);
        gpDisplay = NULL;
    }
    
    if (gpFile) {
		fprintf(gpFile, "Program terminated successfully\n");
		fclose(gpFile);
		gpFile = NULL;
	}

}

