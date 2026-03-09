CC = gcc
FLAGS = -lX11 -lXrandr -lGL -lGLEW -lm -MMD
SRCS = src/boomer.c src/screenshot.c src/la.c src/config.c src/navigation.c
DEPS = $(SRC:.c=.d)

boomer: $(SRCS)
	cc $(SRCS) $(FLAGS) -o boomer

-include $(DEPS)

clean:
	rm -f boomer
