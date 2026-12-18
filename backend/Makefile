CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -O2
SRCS = main.c validator.c json_util.c http_server.c

ifeq ($(OS),Windows_NT)
  TARGET = validator_server.exe
  LDFLAGS = -lws2_32
else
  TARGET = validator_server
  LDFLAGS =
endif

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

test: $(TARGET)
	./$(TARGET) --test

clean:
	rm -f $(TARGET)
