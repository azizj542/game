CC      = gcc
CFLAGS  = -Wall -O2
LIBS    = -lSDL2 -lSDL2_image -lm
TARGET  = minimap_demo
SRC     = minimap_demo.c enemy.c

$(TARGET): $(SRC) enemy.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)

clean:
	rm -f $(TARGET)
