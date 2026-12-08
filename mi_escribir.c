/* ----------------- DESCRIPCIÓN ------------------
Programa que permite escribir texto de un offset de un fichero. Simplemente
llamaremos a mi_write de la capa de directorios

*/
#include <stdlib.h>
#include "directorios.h"

int main(int argc, char *argv[])
{
    if (argc != 5) {
        fprintf(stderr, RED"Sintaxis: %s <disco> </ruta_fichero> <texto> <offset>\n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }

    char *nombre_dispositivo = argv[1];
    char *ruta = argv[2];
    char *texto = argv[3];
    unsigned int offset = atoi(argv[4]);

    // montar el dispositivo
    if (bmount(nombre_dispositivo) == FALLO) {
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    printf("longitud texto: %ld\n", strlen(texto)); 

    // llamada a mi_write()
    int bytesescritos = mi_write(ruta, texto, offset, strlen(texto));

    printf("Bytes escritos: %d\n", bytesescritos);


    // Desmontar el dispositivo
    if (bumount() == FALLO) {
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }

    return EXITO;
}
