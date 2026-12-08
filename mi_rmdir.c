/* ----------------- DESCRIPCIÓN ------------------
Programa que borra un directorio llamando a mi_unlink
de la capa de directorios.
*/

#include "directorios.h"
int main(int argc, char **argv) {
    if (argc != 3){
        fprintf(stderr, RED"Sintaxis: %s <disco> </ruta_directorio/>\n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }

    char *nombre_dispositivo = argv[1];
    char *ruta = argv[2];

    // Comprobar que la ruta termina en '/' (es un directorio)
    int longitud = strlen(ruta);
    if (ruta[longitud - 1] != '/'){
        fprintf(stderr, "No es un directorio\n");
        exit(EXIT_FAILURE);
    }

    if (bmount(nombre_dispositivo) == FALLO) {
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    // Llamar a mi_unlink para eliminar el directorio
    if (mi_unlink(ruta) == FALLO){
        exit(EXIT_FAILURE);
    }

    if (bumount() == FALLO){
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }

    return EXITO;
}