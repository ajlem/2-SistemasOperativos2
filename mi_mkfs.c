#include "ficheros_basico.h"

/* ------ NIVELES 1+2+3 ------ */
int main(int argc, char **argv)
{
    /* ------ NIVEL 1 ------ */
    if (argc != 3){ // Comprobar número de argumentos
        fprintf(stderr, RED "Sintaxis: %s <nombre_dispositivo> <nbloques>\n" RESET, argv[0]);
        exit(EXIT_FAILURE);
    }

    char *nombre_dispositivo = argv[1];
    unsigned int nbloques = atoi(argv[2]);
    unsigned int ninodos = nbloques / 4;

    if (bmount(nombre_dispositivo) == FALLO){ 
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    //  Crear un buffer para escribir bloques inicializados a 0
    unsigned char *buffer = (unsigned char *)malloc(BLOCKSIZE);
    if (buffer == NULL) {
        fprintf(stderr, RED "Error al asignar memoria para el buffer en mi_mkfs.c\n" RESET);
        exit(EXIT_FAILURE);
    }
    memset(buffer, 0, BLOCKSIZE);

    // Escribir bloques inicializados a 0 en el dispositivo virtual
    for (unsigned int i = 0; i < nbloques; i++){
        if (bwrite(i, buffer) == FALLO){ 
            fprintf(stderr, RED "Error al escribir en el dispositivo virtual\n" RESET);
            exit(EXIT_FAILURE);
        }
    }

    // Liberar el buffer
    free(buffer);

    /* ------ FIN NIVEL 1 ------ */

    /* ------ NIVEL 2 ------ */
    if (initSB(nbloques, ninodos) == FALLO){ 
        fprintf(stderr, RED "Error al inicializar el SuperBloque\n" RESET);
        exit(EXIT_FAILURE);
    }

    if (initMB() == FALLO){ 
        fprintf(stderr, RED "Error al inicializar el Mapa de Bits\n" RESET);
        exit(EXIT_FAILURE);
    }

    if (initAI() == FALLO){ 
        fprintf(stderr, RED "Error al inicializar el Array de Inodos\n" RESET);
        exit(EXIT_FAILURE);
    }

    /* ------ FIN NIVEL 2 ------ */

    /* ------ NIVEL 3 ------ */
    if (reservar_inodo('d', 7) == FALLO){ 
        fprintf(stderr, RED "Error al crear el directorio raíz\n" RESET);
        exit(EXIT_FAILURE);
    }
    /* ------ FIN NIVEL 3 ------ */

    /* ------ NIVEL 1 ------ */

    if (bumount() == FALLO){
        fprintf(stderr, RED "Error al desmontar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    return EXITO;
    /* ------ FIN NIVEL 1 ------ */
}
/* ------ FIN NIVEL 1+2+3 ------ */