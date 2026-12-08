/* ----------------- DESCRIPCIÓN ------------------
Programa que crea ficheros llamando a mi_creat
de la capa de directorios.

*/
#include "directorios.h"

int main(int argc, char **argv)
{
  if (argc != 4){
    fprintf(stderr, RED"Sintaxis: %s <disco> <permisos (0-7)> </ruta>\n"RESET, argv[0]);
    exit(EXIT_FAILURE);
  }

  char *nombre_dispositivo = argv[1];
  char *ruta = argv[3];

  // comprobar si es un fichero
  int longitud = strlen(ruta);
  if (longitud == 0 ){
    fprintf(stderr, RED"La ruta está vacía\n"RESET);
    exit(EXIT_FAILURE);
  }

  if (ruta[longitud - 1] == '/') {
    fprintf(stderr, RED"No es un fichero\n"RESET);
    exit(EXIT_FAILURE);
  }

  // montar dispositivo
  if (bmount(nombre_dispositivo) == FALLO) {
    fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
    exit(EXIT_FAILURE);
  }

  // verificar permisos
  int permisos_int = atoi(argv[2]);
  if (permisos_int < 0 || permisos_int > 7) {
    fprintf(stderr, RED"Permisos no válidos\n"RESET);
    exit(EXIT_FAILURE);
  }

  unsigned char permisos = permisos_int;
  if (mi_creat(ruta, permisos) == FALLO) {
    exit(EXIT_FAILURE);
  }
  
  // desmontar dispositivo
  if (bumount() == FALLO) {
    fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
    exit(EXIT_FAILURE);
  }
}