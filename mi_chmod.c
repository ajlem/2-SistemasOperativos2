/* --------------- DESCRIPCIÓN -----------------------
Programa que cambia los permisos de un fichero
o directorio llamando a la función mi_chmod de la capa
de directorios

*/
#include "directorios.h"

int main(int argc, char **argv)
{
    if (argc != 4) {
        fprintf(stderr, RED"Sintaxis: %s <nombre_dispositivo> <permisos> </ruta>\n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }
    char *nombre_dispositivo = argv[1];
    char *ruta = argv[3];

    if (bmount(nombre_dispositivo) == FALLO) {
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    if (atoi(argv[2]) < 0 || atoi(argv[2]) > 7) {
        fprintf(stderr, "Permisos no validos\n");
        exit(EXIT_FAILURE);
    }

    // obtención de los permisos y llamada a chmod
    unsigned char permisos = (unsigned char)atoi(argv[2]);
    int michmod_resultado = mi_chmod(ruta, permisos);
    if (michmod_resultado <= FALLO) {
        mostrar_error_buscar_entrada(michmod_resultado);
        fprintf(stderr, "Error al usar mi_chmod()\n");
        exit(EXIT_FAILURE);
    }

    if (bumount() == FALLO) {
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }

    return EXITO;
}
