/* ----------------- DESCRIPCIÓN ------------------
Programa para renombrar ficheros o directorios
dentro del disco virtual
*/

#include "directorios.h"
int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, RED"Sintaxis: %s <disco> </origen/nombre> </destino/>\n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }

    char *nombre_dispositivo = argv[1];
    char *camino_origen = argv[2];
    char *camino_destino = argv[3];

    if (bmount(nombre_dispositivo) == FALLO) {
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    if (mi_cp(camino_origen,camino_destino) == FALLO){
        fprintf(stderr, RED "Error al cambiar el nombre del archivo o directorio\n" RESET);
        exit(EXIT_FAILURE);
    }

    if (bumount() == FALLO){
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }

    return EXITO;
}

