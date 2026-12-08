/* ----------------- DESCRIPCIÓN ------------------
Programa que creará un enlace a un fichero llamando a la
función link de la capa de directorios
*/
#include "directorios.h"

int main(int argc, char **argv) {
    if (argc != 4){
        fprintf(stderr, RED"Sintaxis: %s <disco> </ruta_fichero_original> </ruta_enlace>\n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }

    char *nombre_dispositivo = argv[1];
    char *rutaficheroor = argv[2];
    char *final;
    char *rutaenlace = argv[3];

    final = strchr(rutaficheroor, 47);
    if (strcmp(final, "/") == 0){
        fprintf(stderr, "ruta fichero original no es un fichero");
    }

    if (bmount(nombre_dispositivo) == FALLO){
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    if (mi_link(rutaficheroor, rutaenlace) == FALLO){
        return FALLO;
    }

    if (bumount() == FALLO) {
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }
}
