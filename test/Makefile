# PC üzerinde birim testleri ve simülasyon
# Kullanım:  make test   |   make sim   |   make clean

CC      ?= gcc
CFLAGS  := -std=c99 -Wall -Wextra -Werror -O0 -g -I../Core/Inc
LOGIC   := ../Core/Src/fire_logic.c ../Core/Src/sensor_conv.c ../Core/Src/report.c

all: test sim

test_fire_logic: test_fire_logic.c $(LOGIC)
	$(CC) $(CFLAGS) $^ -o $@

sim_host: sim_host.c $(LOGIC) ../Core/Src/sim_scenario.c
	$(CC) $(CFLAGS) $^ -o $@

test: test_fire_logic
	./test_fire_logic

sim: sim_host
	./sim_host

clean:
	rm -f test_fire_logic sim_host

.PHONY: all test sim clean
