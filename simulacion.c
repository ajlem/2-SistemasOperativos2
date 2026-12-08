/* ----------------- DESCRIPCIÓN ------------------
El programa simulacion.c se encarga de lanzar diversos procesos
que accederán de manera recurrente a nuestro sistema de ficheros.

Se basa en la creación de un directorio por ejecución llamado
simul_aaaammddhhmmss (donde aaaa es el año, mm el mes y así sucesivamente), para
posteriormente crear dentro de este directorio tantos directorios proceso_n(donde n es el PID)
como simulacion.h indique, posteriormente, dentro de este proceso_n cada proceso creará un
fichero prueba.dat donde se escribirá un registro en una posición aleatoria.


*/
#include "simulacion.h"

int acabados = 0; // Tendremos una variable global, acabados, inicializada a 0 para llevar la cuenta del nº de procesos finalizados, y que el enterrador irá incrementado.

//Cada vez que acaba un hijo genera una señal SIGCHLD, este será nuestro manejador de dicha señal
void reaper(){
    pid_t ended;
    signal(SIGCHLD, reaper);
    while ((ended = waitpid(FALLO, NULL, WNOHANG)) > 0){
        acabados++;
    }
}

int main(int argc, char **argv) {
    // asignamos el manejador
    signal(SIGCHLD, reaper);
    if (argc != 2) {
        return FALLO;
    }

    if (bmount(argv[1]) == FALLO) {
        return FALLO;
    }

    // Creamos el directorio de simulacion
    char camino[21] = "/simul_";
    time_t tiemp;
    // obtención del tiempo desde el 1970
    time(&tiemp);
    struct tm *tm = localtime(&tiemp);
    // formación mediante sprintf del camino simul_aaaammddhhmmss
    sprintf(camino + strlen(camino), "%d%02d%02d%02d%02d%02d/",
            tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);

    // creación del directorio
    int error_miCreat = mi_creat(camino, 7);
    if (error_miCreat < 0) {
        mostrar_error_buscar_entrada(error_miCreat);
        return FALLO;
    }
    pid_t pid;

    // bucle para cada proceso
    for (int procesos = 1; procesos <= NUMPROCESOS; procesos++) { // creación de los hijos
        pid = fork();

        if (pid == 0) { // proceso hijo
            if (bmount(argv[1]) == FALLO) {
                return FALLO;
            }

            // caminoaux1 será el camino simul_aaaammddhhmmss/proceso_n/
            char caminoaux1[38];
            // caminoaux2 será el camino simul_aaaammddhhmmss/proceso_n/prueba.dat
            char caminoaux2[48];

            // obtenemos el camino para el directorio proceso_n
            sprintf(caminoaux1, "%sproceso_%d/", camino, getpid());

            int error_miCreat2 = mi_creat(caminoaux1, 6);
            if (error_miCreat2 < 0) {
                mostrar_error_buscar_entrada(error_miCreat2);
                return FALLO;
            }

            // obtenemos el camino para el prueba.dat
            sprintf(caminoaux2, "%sprueba.dat", caminoaux1);

            int error_miCreat3 = mi_creat(caminoaux2, 7);
            if (error_miCreat3 < 0) {
                mostrar_error_buscar_entrada(error_miCreat3);
                return FALLO;
            }

            // inicializar semilla
            srand(time(NULL) + getpid());
#if SIMULACION
            int offset2 = 0;
#endif
            int nescritura = 1;

            // bucle de escrituras
            for (; nescritura <= NUMESCRITURAS; nescritura++) {
                struct REGISTRO registro;

                registro.fecha = time(NULL);
                registro.pid = getpid();
                registro.nEscritura = nescritura;
                registro.nRegistro = rand() % REGMAX;
                // escribiremos el registro en la poisicón indicada
                if (mi_write(caminoaux2, &registro, (registro.nRegistro * sizeof(struct REGISTRO)), sizeof(struct REGISTRO)) == FALLO)
                {
                    fprintf(stderr, RED"error en mi_write() \n"RESET);
                    return FALLO;
                }
#if SIMULACION
                // comprobación de si hemos escrito bien el contenido del registro
                // esto lo haremos leyendo de su posición.
                struct REGISTRO aux;
                fprintf(stderr, "-----------------SOY REGISTRO------------------\n");
                fprintf(stderr, "FECHA: %s\n PID:%d \n nEscritura:%d \n nRegistro: %d \n", asctime(localtime(&registro.fecha)), registro.pid, registro.nEscritura, registro.nRegistro);

                if (mi_read(caminoaux2, &aux, registro.nRegistro * sizeof(struct REGISTRO), sizeof(struct REGISTRO)) == FALLO)
                {
                    return FALLO;
                }
                fprintf(stderr, "-----------------SOY AUXILIAR------------------\n");
                fprintf(stderr, "FECHA: %s\n PID:%d \n nEscritura:%d \n nRegistro: %d \n", asctime(localtime(&aux.fecha)), aux.pid, aux.nEscritura, aux.nRegistro);
                offset2 += registro.nRegistro * sizeof(struct REGISTRO);
#endif

                usleep(50000);
            }

            // mostrará las escrituras completadas de un proceso
            fprintf(stderr, "PROCESO %d COMPLETADAS LAS %d en %s \n ", procesos, nescritura - 1, caminoaux2);
            if (bumount() == FALLO) {
                return FALLO;
            }
            exit(0); // para que el hijo emita sigchld
        }

        usleep(150000);
    }
    // para que el padre espere por todos los hijos
    while (acabados < NUMPROCESOS) {
        pause();
    }

    if (bumount() == FALLO) {
        return FALLO;
    }

    return EXITO;
}
