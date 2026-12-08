/* ----------------- DESCRIPCIÓN ------------------
Programa que crea un fichero o directorio llamando a
la función mi creat de la capa de directorios, como nosotros
hemos implementado el touch, este programa solo creará directorios.

*/
#include "directorios.h"

int main(int argc, char **argv) {
  if (argc != 4) {
    fprintf(stderr, RED"Sintaxis: %s <nombre_dispositivo> <permisos> </ruta_directorio/>\n"RESET, argv[0]);
    exit(EXIT_FAILURE);
  }

  char *nombre_dispositivo = argv[1];
  char *ruta = argv[3];

  // verificamos si es un directorio
  int longitud = strlen(ruta);
  if (ruta[longitud - 1] != '/')
  {
    fprintf(stderr, "No es un directorio\n");
    exit(EXIT_FAILURE);
  }

  if (bmount(nombre_dispositivo) == FALLO){
    fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
    exit(EXIT_FAILURE);
  }

  // verificiación permisos
  if (atoi(argv[2]) < 0 || atoi(argv[2]) > 7) {
    fprintf(stderr, RED"Error: modo inválido: <<%s>>\n"RESET, argv[2]);
    exit(EXIT_FAILURE);
  }

  unsigned char permisos = atoi(argv[2]);
  if (mi_creat(ruta, permisos) == FALLO) {
    exit(EXIT_FAILURE);
  }

  if (bumount() == FALLO) {
    fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
    exit(EXIT_FAILURE);
  }
}