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

all: $(TARGET) integral_bisection integral_chord

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

integral_bisection: integral_bisection.o functions.o
	$(CC) $(CFLAGS) -o $@ integral_bisection.o functions.o $(LDLIBS)

integral_chord: integral_chord.o functions.o
	$(CC) $(CFLAGS) -o $@ integral_chord.o functions.o $(LDLIBS)

integral.o: integral.c
	$(CC) $(CFLAGS) -DROOT_BISECTION -c -o $@ $<

integral_bisection.o: integral.c
	$(CC) $(CFLAGS) -DROOT_BISECTION -c -o $@ $<

integral_chord.o: integral.c
	$(CC) $(CFLAGS) -DROOT_CHORD -c -o $@ $<

functions.o: functions.asm
	$(NASM) $(ASMFLAGS) -o $@ $<

test: integral_bisection integral_chord
	./integral_bisection --test-root 4:5:1.0:3.0:0.000001:2.0000000000
	./integral_bisection --test-root 6:5:1.0:2.0:0.000001:1.4142135624
	./integral_bisection --test-root 4:7:-1.0:1.0:0.000001:0.0000000000
	./integral_chord --test-root 4:5:1.0:3.0:0.000001:2.0000000000
	./integral_chord --test-root 6:5:1.0:2.0:0.000001:1.4142135624
	./integral_chord --test-root 4:7:-1.0:1.0:0.000001:0.0000000000
	./integral_bisection --test-integral 4:0.0:2.0:0.000001:2.0000000000
	./integral_bisection --test-integral 5:1.0:4.0:0.000001:6.0000000000
	./integral_bisection --test-integral 6:0.0:3.0:0.000001:9.0000000000

clean:
	rm -f $(TARGET) integral_bisection integral_chord \
		$(OBJS) integral_bisection.o integral_chord.o
