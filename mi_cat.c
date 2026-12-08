/* ----------------- DESCRIPCIÓN ------------------
Programa que muestra TODO el contenido de un fichero,
esto lo hacemos mediante una llamada a la funcion mi_read
de la capa de directorios

*/
#include "directorios.h"

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, RED"Sintaxis: %s  <disco> </ruta_fichero> \n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }

    int tambuffer = 1500;
    char *nombre_dispositivo = argv[1];
    char *ruta = argv[2];
    char buffer[tambuffer];
    int offset = 0;
    int bytesleidos = 0;
    memset(buffer, 0, sizeof(buffer)); 

    if (bmount(nombre_dispositivo) == FALLO){
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    int error = mi_read(ruta, buffer, offset, sizeof(buffer));

    while (error > 0) {
        bytesleidos += error;

        write(1, buffer, error);

        // limpiar buffer
        memset(buffer, 0, sizeof(buffer));
        offset += error;

        error = mi_read(ruta, buffer, offset, sizeof(buffer));
    }

    fprintf(stderr, " \n");

    fprintf(stderr, "\nTotal_leidos %d\n", bytesleidos); 

    if (bumount() == FALLO) {
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }
}
