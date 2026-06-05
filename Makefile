CFLAGS ?= -O2 -g

CFLAGS += -std=gnu99

CFLAGS += -Wall -Werror -Wformat-security -Wignored-qualifiers -Winit-self \
	-Wswitch-default -Wpointer-arith -Wtype-limits -Wempty-body \
	-Wstrict-prototypes -Wold-style-declaration -Wold-style-definition \
	-Wmissing-parameter-type -Wmissing-field-initializers -Wnested-externs \
	-Wstack-usage=4096 -Wmissing-prototypes -Wfloat-equal -Wabsolute-value

CFLAGS += -fsanitize=undefined -fsanitize-undefined-trap-on-error

CC += -m32 -no-pie -fno-pie

LDLIBS = -lm

NASM = nasm
ASMFLAGS = -f elf32

TARGET = integral
OBJS = integral.o functions.o

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

integral.o: integral.c
	$(CC) $(CFLAGS) -c -o $@ $<

functions.o: functions.asm
	$(NASM) $(ASMFLAGS) -o $@ $<

test: $(TARGET)
	./$(TARGET) --test-root 1:2:5.0:6.0:0.000001:5.0983866770
	./$(TARGET) --test-root 1:3:1.0:2.0:0.000001:1.3770145580
	./$(TARGET) --test-root 2:3:4.0:5.0:0.000001:4.2685438565
	./$(TARGET) --test-integral 1:1.0:2.0:0.000001:3.6081976622
	./$(TARGET) --test-integral 2:4.0:5.0:0.000001:1.7500000000
	./$(TARGET) --test-integral 3:1.0:2.0:0.000001:3.4657359028

clean:
	rm -f $(TARGET) $(OBJS)
