CC=gcc
CFLAGS=-c -g -Wall -std=gnu99
LDFLAGS=-pthread

SOURCES=mi_mkfs.c bloques.c ficheros_basico.c leer_sf.c ficheros.c leer.c escribir.c permitir.c truncar.c directorios.c mi_mkdir.c mi_touch.c mi_ls.c mi_chmod.c mi_stat.c mi_escribir.c mi_escribir_varios.c prueba_cache_tabla.c mi_cat.c mi_link.c mi_rm.c mi_rmdir.c mi_rn.c mi_rm_r.c mi_mv.c mi_cp.c semaforo_mutex_posix.c simulacion.c verificacion.c 
LIBRARIES=bloques.o ficheros_basico.o ficheros.o directorios.o semaforo_mutex_posix.o
INCLUDES=bloques.h ficheros_basico.h ficheros.h directorios.h semaforo_mutex_posix.h simulacion.h verificacion.h
PROGRAMS=mi_mkfs leer_sf leer escribir permitir truncar mi_mkdir mi_touch mi_ls mi_chmod mi_stat mi_escribir mi_escribir_varios prueba_cache_tabla mi_cat mi_link mi_rm mi_rmdir mi_rn mi_rm_r mi_mv mi_cp simulacion verificacion 
OBJS=$(SOURCES:.c=.o)

all: $(OBJS) $(PROGRAMS)

$(PROGRAMS): $(LIBRARIES) $(INCLUDES)
	$(CC) $(LDFLAGS) $(LIBRARIES) $@.o -o $@

%.o: %.c $(INCLUDES)
	$(CC) $(CFLAGS) -o $@ -c $<

.PHONY: clean
clean:
	rm -rf *.o *~ $(PROGRAMS) disco* ext*
