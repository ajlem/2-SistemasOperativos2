/* ----------------- DESCRIPCIÓN ------------------
Programa para mover ficheros o directorios
a otro directorio dentro del disco virtual

*/

#include "directorios.h"
int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, RED"Sintaxis: %s <disco> </origen/nombre> </destino/>\n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }

    char *nombre_dispositivo = argv[1];
    char *ruta_anterior = argv[2];
    char *ruta_destino = argv[3];

    int longitud2 = strlen(ruta_destino);
    if (ruta_destino[longitud2 - 1] != '/'){
        fprintf(stderr, RED"Error: El destino tiene que ser un directorio.\n"RESET);
        exit(EXIT_FAILURE);
    }

    if (bmount(nombre_dispositivo) == FALLO) {
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    if (mi_mover(ruta_anterior,ruta_destino) == FALLO){
        fprintf(stderr, RED "Error al mover el el archivo o directorio\n" RESET);
        exit(EXIT_FAILURE);
    }

    if (bumount() == FALLO){
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }

    return EXITO;
}

