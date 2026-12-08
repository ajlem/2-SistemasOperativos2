// bloques.h

#include <stdio.h>  //printf(), fprintf(), stderr, stdout, stdin
#include <fcntl.h> //O_WRONLY, O_CREAT, O_TRUNC
#include <sys/stat.h> //S_IRUSR, S_IWUSR
#include <stdlib.h>  //exit(), EXIT_SUCCESS, EXIT_FAILURE, atoi()
#include <unistd.h> // SEEK_SET, read(), write(), open(), close(), lseek()
#include <errno.h>  //errno
#include <string.h> // strerror()

#define BLOCKSIZE 1024 // bytes

#define EXITO 0 //para gestión errores
#define FALLO -1 //para gestión errores

/* --- DEBUGS VARIOS NIVELES --- */
// #define DEBUGLVL1 0 //nada a debuggear, sólo imprime errores si suceden
// #define DEBUGLVL2 0 //creo que no hay nada a debuggear
#define DEBUGLVL3 0 // Nivel 3: ficheros_basico.c esencialmente escribir_bit() y leer_bit() + leer_sf RECORRIDO LISTA ENLAZADA DE INODOS LIBRES
#define DEBUGLVL4 0 // Nivel 4: traducir_bloque_inodo()
#define DEBUGLVL5 0 // Nivel 5: ficheros.c {mi_write_f(), mi_read_f(), mi_chmod_f(), mi_stat_f()} y escribir.c, leer.c, permitir.c
#define DEBUGLVL6 0 // Nivel 6: liberar_bloques_inodo()
#define DEBUGLVL6N 0 // Nivel 6: liberar_bloques_inodo(), dos otros debugs. Rarete
#define DEBUGLVL7 0 // BUSCAR_ENTRADA
#define DEBUGLVL7CACHE 0 //DEBUGS ESPECÍFICOS DE CACHÉ DE DIRECOTRIOS mi_read() y mi_write()

/* COLORES */
#define BLACK      "\x1B[30m"
#define RED           "\x1b[31m"
#define GREEN      "\x1b[32m"
#define YELLOW    "\x1b[33m"
#define BLUE          "\x1b[34m"
#define MAGENTA "\x1b[35m"
#define CYAN          "\x1b[36m"
#define WHITE        "\x1B[37m"
#define ORANGE     "\x1B[38;2;255;128;0m"
#define ROSE          "\x1B[38;2;255;151;203m"
#define LBLUE        "\x1B[38;2;53;149;240m"
#define LGREEN     "\x1B[38;2;17;245;120m"
#define GRAY          "\x1B[38;2;176;174;174m"
#define RESET        "\x1b[0m"

#define NEGRITA "\x1b[1m"

/* NIVEL 1 */
int bmount(const char *camino);
int bumount();
int bwrite(unsigned int nbloque, const void *buf);
int bread(unsigned int nbloque, void *buf);


// --- ENTREGA3 SEMAFOROS ---
void mi_signalSem();
void mi_waitSem();
// --- --- ---