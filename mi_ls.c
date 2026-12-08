/* ----------------- DESCRIPCIÓN ------------------
Programa que lista el contenido de un directorio llamando
a la función mi_dir, en nuestro caso también distinguirá
entre comando largo o corto.

*/
#include "directorios.h"

int main(int argc, char **argv) {
    if ((argc > 4 || argc < 3)) {
        fprintf(stderr, RED"Sintaxis: %s <disco> </ruta>\n"RESET, argv[0]);
        fprintf(stderr, RED"Sintaxis: %s -l <disco> </ruta>\n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }
    char flag;

    char *nombre_dispositivo;
    char *ruta;
    
    if (argc == 4) { // caso largo
        // conseguir solo la L
        flag = *(argv[1] + 1);

        nombre_dispositivo = argv[2];
        ruta = argv[3];
        
    } else { // caso corto
        nombre_dispositivo = argv[1];
        ruta = argv[2];
        flag = 'n';
    }

    if (bmount(nombre_dispositivo) == FALLO){
        fprintf(stderr, RED "Error al montar el dispositivo virtual\n" RESET);
        exit(EXIT_FAILURE);
    }

    char buffer[TAMBUFFER];
    int entradas = mi_dir(ruta, buffer, flag);
    if (entradas == FALLO) {
        exit(EXIT_FAILURE);
    }

    // hacemos el formato indicado para el formato largo en el caso de que lo sea.
    //printf("Total: %d \n", entradas);

    // NUEVO: Como tenemos la mejora de ficheros, comprobar que sea directorio para mostrar total entradas (en modo ficheros es innecesario, obviamente)
    int len = strlen(ruta);
    if (len > 0 && ruta[len - 1] == '/') {
        printf("Total: %d \n", entradas);
    }else{
        //printf("-- Modo ficheros --\n");  // ELIMINAR ESTO POSTERIORMENTE, así queda más acorde a las ejecuciones de Adelaida
    }

    if (argc == 4 && entradas > 0) {
        printf("Tipo\tModo\tmTime\t\t    Tamaño\tNombre\n");
        printf("-----------------------------------------------------------------------------------------------------------------\n");
    }

    printf("%s", buffer);
    if (bumount() == FALLO) {
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }
    
    return EXITO;
}
