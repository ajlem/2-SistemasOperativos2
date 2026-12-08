/* ----------------- DESCRIPCIÓN ------------------
Programa que muestra la información acerca de un inodo
de un fichero o directorio llamando a mi_stat de la
capa de directorios.

*/
#include "directorios.h"

int main(int argc, char **argv){
    if (argc != 3) {
        fprintf(stderr, RED"Sintaxis: %s <disco> </ruta>\n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }

    char *nombre_dispositivo = argv[1];
    struct STAT p_stat;

    if ((bmount(nombre_dispositivo)) == FALLO) {    
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        return FALLO;
    }

    const char *camino = argv[2];
    
    int ninodo = mi_stat(camino, &p_stat); 
    if (ninodo < 0) {
        fprintf(stderr, "ninodo negativo \n");
    }

    else { // mostramos la información del inodo
        printf("Nº de inodo: %d \n", ninodo);
        printf("Tipo: %c\n", p_stat.tipo);
        printf("Permisos: %d\n", p_stat.permisos);
        printf("atime: %s", ctime(&p_stat.atime));
        printf("mtime: %s", ctime(&p_stat.mtime));
        printf("ctime: %s", ctime(&p_stat.ctime));
        printf("btime: %s", ctime(&p_stat.btime));
        printf("nlinks: %d \n", p_stat.nlinks);
        printf("tamEnBytesLog: %u\n", p_stat.tamEnBytesLog);
        printf("numBloquesOcupados: %u\n", p_stat.numBloquesOcupados);
    }

    if ((bumount()) == FALLO) { 
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }
    
    return EXITO;
}
