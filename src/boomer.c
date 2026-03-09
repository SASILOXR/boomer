#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pwd.h>
#include <unistd.h>

#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <X11/keysym.h>

#include <GL/glew.h>
#include <GL/glx.h>

#include "screenshot.h"
#include "config.h"
#include "navigation.h"
#include "la.h"

extern Config default_config;
const float INITIAL_FL_DELTA_RADIUS = 250.0f;
const float FL_DELTA_RADIUS_DECELERATION = 10.0f;

char *append_strings(char *first, char *second) {
  char *result = (char *)malloc(strlen(first) + strlen(second) + 1);
  if (result == NULL) {
    return NULL;
  }
  strcpy(result, first);
  strcat(result, second);
  return result;
}

typedef struct {
  int is_enabled;
  float shadow;
  float radius;
  float delta_radius;
} Flashlight;

typedef struct {
  char *path;
  char *content;
} Shader;

void draw(XImage *screenshot,
          Camera camera,
          GLuint shader,
          GLuint vao,
          GLuint texture,
          Vec2f window_size,
          Mouse mouse,
          Flashlight flashlight) {
  glClearColor(1, 1, 1, 1.0);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glUseProgram(shader);

  glUniform2f(glGetUniformLocation(shader, "cameraPos"),
              camera.position.f,
              camera.position.s);
  glUniform1f(glGetUniformLocation(shader, "cameraScale"),
              camera.scale);
  glUniform2f(glGetUniformLocation(shader, "screenshotSize"),
              screenshot->width,
              screenshot->height);
  glUniform2f(glGetUniformLocation(shader, "windowSize"),
              window_size.f,
              window_size.s);
  glUniform2f(glGetUniformLocation(shader, "cursorPos"),
              mouse.curr.f,
              mouse.curr.s);
  glUniform1f(glGetUniformLocation(shader, "flShadow"), flashlight.shadow);
  glUniform1f(glGetUniformLocation(shader, "flRadius"), flashlight.radius);

  glBindVertexArray(vao);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, NULL);
}

void flashlight_update(Flashlight *flashlight, float dt) {
  if (abs(flashlight->delta_radius) > 1) {
    flashlight->radius =
      fmax(0.0, flashlight->radius + flashlight->delta_radius * dt);
    flashlight->delta_radius -=
      flashlight->delta_radius * FL_DELTA_RADIUS_DECELERATION * dt;
    if (flashlight->is_enabled) {
      flashlight->shadow = fmin(flashlight->shadow + 6.0 * dt, 0.8);
    } else {
      flashlight->shadow = fmax(flashlight->shadow - 6.0 * dt, 0.0);
    }
  }
}

void scroll_up(XEvent *ev, Flashlight *flashlight, Config config, Mouse mouse, Camera *camera) { 
  if ((ev->xkey.state & ControlMask) > 0 && flashlight->is_enabled) {
    flashlight->delta_radius += INITIAL_FL_DELTA_RADIUS;
  } else {
    camera->delta_scale += config.scroll_speed;
    camera->scale_pivot = mouse.curr;
  }
}

void scroll_down(XEvent *ev, Flashlight *flashlight, Config config, Mouse mouse, Camera *camera) { 
  if ((ev->xkey.state & ControlMask) > 0 && flashlight->is_enabled) {
    flashlight->delta_radius -= INITIAL_FL_DELTA_RADIUS;
  } else {
    camera->delta_scale -= config.scroll_speed;
    camera->scale_pivot = mouse.curr;
  }
}

Vec2f getCurrentPosition(Display *display) {
  Vec2f result;
  Window root, child; 
  int root_x, root_y, win_x, win_y;
  int mask;
  XQueryPointer(
    display, DefaultRootWindow(display),
    &root, &child,  
    &root_x, &root_y,
    &win_x, &win_y,
    &mask
  );
  result.f = root_x;
  result.s = root_y;
  return result;
}

char *read_full_file(char *path) {
  FILE *fp = fopen(path, "rb");
  if (!fp) return NULL;

  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  rewind(fp);
  
  char *content = (char *)malloc(size + 1);
  if (content) {
    fread(content, 1, size, fp);
    content[size] = '\0';
    return content;
  }
}

Shader readShader(char *file) {
  char *path = append_strings("./src/", file);
  char *content = read_full_file(path);
  Shader shader = {
    .path = path, 
    .content = content
  };
  return shader;
}


GLuint newShader(Shader shader, GLenum kind) {
  GLuint result = glCreateShader(kind);
  glShaderSource(result, 1, (const GLchar * const *)&shader.content, NULL);
  glCompileShader(result);
  GLint success;
  glGetShaderiv(result, GL_COMPILE_STATUS, &success);
  if (!success) {
    char infoLog[512];
    glGetShaderInfoLog(result, 512, NULL, infoLog);
    printf("\
---------------------------\n\
Error during shader compilation: %s. Log: \n\
%s\n\
---------------------------\n", shader.path, infoLog);
  }
  return result;
}

GLuint newShaderProgram(Shader vertex, Shader fragment) {
  GLuint result = glCreateProgram();
  GLuint vertexShader = newShader(vertex, GL_VERTEX_SHADER);
  GLuint fragmentShader = newShader(fragment, GL_FRAGMENT_SHADER);

  glAttachShader(result, vertexShader);
  glAttachShader(result, fragmentShader);

  glLinkProgram(result);

  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);

  GLuint success;
  glGetProgramiv(result, GL_LINK_STATUS, &success);
  if (!success) {
    char infoLog[512];
    glGetProgramInfoLog(result, 512, NULL, infoLog);
    printf("%s\n", infoLog);
  }
  glUseProgram(result);
  return result;
}

int xElevenErrorHandler(Display *display, XErrorEvent *event) {
  int capacity = 256;
  char error_message[capacity];
  XGetErrorText(display, event->error_code, error_message, capacity);
  printf("X ELEVEN ERROR: %s", error_message);
  return 0;
}

int is_file_exists(char *path) {
  return access(path, F_OK) == 0;
}


char *get_config_dir() {
  char *xdg_config = getenv("XDG_CONFIG_HOME");
  if (xdg_config && xdg_config[0] != '\0') {
    return append_strings(xdg_config, "/boomer");
  }

  char *home = getenv("HOME");
  if (!home) {
    struct passwd *pw = getpwuid(getuid());
    home = pw->pw_dir;
  }
  char *config = "/.config/boomer";
  return append_strings(home, config);
}

int main(int argc, char *argv[]) {
  const Shader vertex = readShader("vert.glsl");
  const Shader fragment = readShader("frag.glsl");
  char *boomer_dir = get_config_dir();
  char *config_file = append_strings(boomer_dir, "/config");
  int windowed = 0;

  Config config = default_config;
  if (is_file_exists(config_file)) {
    // impl load config file 
    printf("load config\n");
  } else {
    printf("config doesn't exists. Using default values.\n");
  }

  Display *display = XOpenDisplay(0);
  if (!display) {
    printf("No display available\n");
    exit(1);
  }

  XSetErrorHandler(xElevenErrorHandler);

  #ifdef SELECT
  printf("Please select window:\n");
  Window tracking_window = select_window(display);
  #else
  Window tracking_window = DefaultRootWindow(display);
  #endif
 
  XRRScreenConfiguration *screen_config = XRRGetScreenInfo(
    display,
    DefaultRootWindow(display)
  );
  int rate = XRRConfigCurrentRate(screen_config);
  printf("Screen Rate: %d\n", rate);

  int screen = XDefaultScreen(display);

  int glx_major, glx_minor;
  if (
    !glXQueryVersion(display, &glx_major, &glx_minor) || 
    (glx_major == 1 && glx_minor < 3) ||
    (glx_major < 1)
  ) {
    printf("Invalid GLX version.Expected >= 1.3\n");
  }
  printf("GLX version %d.%d\n", glx_major, glx_minor);
  printf("GLX extension: %s\n", glXQueryExtensionsString(display, screen));

  int visual_attributes[] = {
    GLX_RGBA,
    GLX_DEPTH_SIZE, 24,
    GLX_DOUBLEBUFFER,
    None
  };

  XVisualInfo *vi = glXChooseVisual(display, 0, visual_attributes);
  if (!vi) {
    printf("No appropriate visual found\n");
  }

  printf("Visual %lu selected\n", vi->visualid);
  XSetWindowAttributes swa;
  swa.colormap = XCreateColormap(display, DefaultRootWindow(display),
                                 vi->visual, AllocNone);
  swa.event_mask = 
    ButtonPressMask | ButtonReleaseMask | KeyPressMask | KeyReleaseMask |
    PointerMotionMask | ExposureMask | ClientMessage;
  
  if (!windowed) {
    swa.override_redirect = 1;
    swa.save_under = 1;
  }
  
  XWindowAttributes attributes;
  XGetWindowAttributes(
    display,
    DefaultRootWindow(display),
    &attributes
  );
  Window win = XCreateWindow(
    display, DefaultRootWindow(display),
    0, 0,
    attributes.width, attributes.height, 0,
    vi->depth, InputOutput, vi->visual,
    CWColormap | CWEventMask | CWOverrideRedirect | CWSaveUnder,
    &swa
  );

  XMapWindow(display, win);

  char *wmName = "boomer";
  char *wmClass = "Boomer";
  XClassHint hints = {
    .res_name = wmName,
    .res_class = wmClass
  };
  XStoreName(display, win, wmName);
  XSetClassHint(display, win, &hints);

  Atom wmDeleteMessage = XInternAtom(
    display, "WM_DELETE_WINDOW", 0
  );
  XSetWMProtocols(display, win, &wmDeleteMessage, 1);

  GLXContext glc = glXCreateContext(display, vi, NULL, GL_TRUE);
  glXMakeCurrent(display, win, glc);
  glewInit();
  GLuint shader_program = newShaderProgram(vertex, fragment);
  Screenshot screenshot = newScreenshot(display, tracking_window);

  int w = screenshot.image->width;
  int h = screenshot.image->height;
  GLuint vao, vbo, ebo;
  GLfloat vertices[] = {
    w, 0, 0.0, 1.0, 1.0,
    w, h, 0.0, 1.0, 0.0,
    0, h, 0.0, 0.0, 0.0,
    0, 0, 0.0, 0.0, 1.0
  };
  GLuint indices[] = {
    0, 1, 3,
    1, 2, 3
  };
  glGenVertexArrays(1, &vao);
  glGenBuffers(1, &vbo);
  glGenBuffers(1, &ebo);

  glBindVertexArray(vao);

  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER,
               (GLsizeiptr)sizeof(vertices),
               vertices,
               GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               (GLsizeiptr)sizeof(indices),
               indices,
               GL_STATIC_DRAW);

  GLsizei stride = 5 * sizeof(GLfloat);

  glVertexAttribPointer(0, 3, GL_FLOAT, 0, stride, (void *)0);
  glEnableVertexAttribArray(0);

  glVertexAttribPointer(1, 2, GL_FLOAT, 0, stride, (void *)(3 * sizeof(GLfloat)));
  glEnableVertexAttribArray(1);

  GLuint texture[1];
  glGenTextures(1, texture);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture[0]);

  glTexImage2D(GL_TEXTURE_2D,
               0,
               GL_RGB,
               screenshot.image->width,
               screenshot.image->height,
               0,
               GL_BGRA,
               GL_UNSIGNED_BYTE,
               screenshot.image->data
               );
  glGenerateMipmap(GL_TEXTURE_2D);

  glUniform1i(glGetUniformLocation(shader_program, "tex"), 0);

  glEnable(GL_TEXTURE_2D);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

  int quitting = 0;
  Camera camera = {
    .scale = 1.0
  };
  Vec2f pos = getCurrentPosition(display);
  Mouse mouse = {
    .curr = pos,
    .prev = pos
  };
  Flashlight flashlight = {
    .is_enabled = 1,
    .radius = 200
  };

  float dt = 1 / (float)rate;
  Window origin_window;
  int revert_to_return;
  XGetInputFocus(display, &origin_window, &revert_to_return);

  while (!quitting) {
    // TODO: is there a better solutions to keep the focus always on the window?
    if (!windowed) {
      XSetInputFocus(display, win, RevertToParent, CurrentTime);
    }
    XWindowAttributes wa;
    XGetWindowAttributes(display, win, &wa);
    glViewport(0, 0, wa.width, wa.height);

    XEvent xev;
    while (XPending(display) > 0) {
      XNextEvent(display, &xev);
      switch (xev.type) {
        case Expose: break;
        case MotionNotify: {
          Vec2f curr = {
            .f = xev.xmotion.x,
            .s = xev.xmotion.y
          };
          mouse.curr = curr;
          if (mouse.drag) {
            Vec2f prev = world(camera, mouse.prev);
            Vec2f curr = world(camera, mouse.curr);
            Vec2f delta = vec2f_sub(prev, curr);
            vec2f_add_to(&camera.position, delta);
            camera.velocity = vec2f_mult_with_float(delta, rate);
          } 
          mouse.prev = mouse.curr;
        } break;
        case ClientMessage: {
          if ((Atom)xev.xclient.data.l[0] == wmDeleteMessage) {
            quitting = 1;
          } 
        } break;
        case KeyPress: {
          XKeyEvent *ev = (XKeyEvent *)&xev;
          KeySym key = XLookupKeysym(ev, 0);
          switch (key) {
            case XK_equal: scroll_up(&xev, &flashlight, config, mouse, &camera); break;
            case XK_minus: scroll_down(&xev, &flashlight, config, mouse, &camera); break;
            case XK_0: {
              camera.scale = 1.0;
              camera.delta_scale = 0.0;
              camera.position = (Vec2f) {
                .f = 0,
                .s = 0
              };
              camera.velocity = (Vec2f) {
                .f = 0,
                .s = 0
              };
            } break;
            case XK_q:
            case XK_Escape: {
              quitting = 1;
            } break;
            case XK_r: {
              if (is_file_exists(config_file)) {
                load_config(config_file);
              }
              // define developer reload shader
            } break;
            case XK_f: {
              flashlight.is_enabled = !flashlight.is_enabled;
            } break;
            default: break;
          }
        }
        case ButtonPress: {
          switch (xev.xbutton.button) {
            case Button1: {
              mouse.prev = mouse.curr;
              mouse.drag = 1;
              camera.velocity = (Vec2f) {
                .f = 0,
                .s = 0
              };
            } break;
            case Button4: scroll_up(&xev, &flashlight, config, mouse, &camera); break;
            case Button5: scroll_down(&xev, &flashlight, config, mouse, &camera); break;
          }
        } break;
        case ButtonRelease: {
          switch (xev.xbutton.button) {
            case Button1: {
              mouse.drag = 0;
            }
          }
        } break;
        default: break;
      }
    } 
    Vec2f window_size = {
      .f = wa.width,
      .s = wa.height
    };
    update(&camera, config, dt, mouse, screenshot.image, window_size);
    flashlight_update(&flashlight, dt);
    draw(screenshot.image, camera, shader_program, vao, *texture, window_size, mouse, flashlight);
    glXSwapBuffers(display, win);
    glFinish();
  }

  XSetInputFocus(display, origin_window, RevertToParent, CurrentTime);
  XSync(display, 0);

  // clean
  glDeleteVertexArrays(1, &vao);
  glDeleteBuffers(1, &vbo);
  glDeleteBuffers(1, &ebo);

  destroyScreenshot(screenshot, display); 

  XCloseDisplay(display);
  return 0;
}
