all: adif cabrillo map

adif: adif.c
	gcc -o adif adif.c

cabrillo: cabrillo.c
	gcc -o cabrillo cabrillo.c

map: map.c
	gcc -o map map.c -lm

