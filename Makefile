CFLAGS ?= -O2 -g

CFLAGS += -std=gnu99

CFLAGS += -Wall -Werror -Wformat-security -Wignored-qualifiers -Winit-self \
	-Wswitch-default -Wpointer-arith -Wtype-limits -Wempty-body \
	-Wstrict-prototypes -Wold-style-declaration -Wold-style-definition \
	-Wmissing-parameter-type -Wmissing-field-initializers -Wnested-externs \
	-Wstack-usage=4096 -Wmissing-prototypes -Wfloat-equal -Wabsolute-value

CFLAGS += -fsanitize=undefined -fsanitize-undefined-trap-on-error

CC += -m32 -no-pie -fno-pie
HOSTCC ?= cc
HOSTCFLAGS ?= -O2 -g -std=gnu99 -Wall -Werror

LDLIBS = -lm

NASM = nasm
ASMFLAGS = -f elf32

TARGET = integral
OBJS = integral.o functions.o
ALL_TARGETS = $(TARGET) integral_bisection integral_chord

ifneq ($(SPEC_FILE),)
ALL_TARGETS += integral_generated
endif

.PHONY: all clean test generated

all: $(ALL_TARGETS)

generated: integral_generated

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

integral_bisection: integral_bisection.o functions.o
	$(CC) $(CFLAGS) -o $@ integral_bisection.o functions.o $(LDLIBS)

integral_chord: integral_chord.o functions.o
	$(CC) $(CFLAGS) -o $@ integral_chord.o functions.o $(LDLIBS)

integral_generated: integral_generated.o generated_functions.o
	$(CC) $(CFLAGS) -o $@ integral_generated.o generated_functions.o $(LDLIBS)

integral.o: integral.c
	$(CC) $(CFLAGS) -DROOT_BISECTION -c -o $@ $<

integral_bisection.o: integral.c
	$(CC) $(CFLAGS) -DROOT_BISECTION -c -o $@ $<

integral_chord.o: integral.c
	$(CC) $(CFLAGS) -DROOT_CHORD -c -o $@ $<

integral_generated.o: integral.c
	$(CC) $(CFLAGS) -DROOT_BISECTION -DGENERATED_FUNCTIONS -c -o $@ $<

functions.o: functions.asm
	$(NASM) $(ASMFLAGS) -o $@ $<

generated_functions.o: generated_functions.asm
	$(NASM) $(ASMFLAGS) -o $@ $<

generated_functions.asm: generator $(SPEC_FILE)
	test -n "$(SPEC_FILE)"
	./generator "$(SPEC_FILE)" $@

generator: generator.c
	$(HOSTCC) $(HOSTCFLAGS) -o $@ $<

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
	rm -f $(TARGET) integral_bisection integral_chord integral_generated \
		$(OBJS) integral_bisection.o integral_chord.o \
		integral_generated.o generated_functions.o generated_functions.asm \
		generator
