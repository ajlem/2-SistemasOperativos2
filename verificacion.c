/* ----------------- DESCRIPCIÓN ------------------
Programa que se encargará de recorrer cada uno de los prueba.dat
creados por simulación para verificar si las escrituras fueron correctas, para hacer
esto crearemos un informe con la informacion del struct INFORMACION declarado en
verificacion.h.
*/

#include "verificacion.h"

int main(int argc, char **argv)
{
    char informe[100];
    if (argc != 3){
        fprintf(stderr, RED"Uso: %s <nombre_dispositivo> <directorio_simulacion>\n"RESET, argv[0]);
        exit(EXIT_FAILURE);
    }
    char *nombre_dispositivo = argv[1];

    // montar el dispositivo
    if (bmount(nombre_dispositivo) == FALLO){
        fprintf(stderr, RED"Error al montar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }

    struct STAT dato;
    // obtener el stat del inodo del directorio simulacion dado por parámetro
    if (mi_stat(argv[2], &dato) == FALLO){
        fprintf(stderr, RED"Error al usar mi_stat()\n"RESET);
        exit(EXIT_FAILURE);
    }

    // obtención de las entradas del directorio simulación.
    int nentradas = (dato.tamEnBytesLog / sizeof(struct entrada));
    fprintf(stderr, "numentradas: %d\n", nentradas);
    fprintf(stderr, "NUMPROCESOS: %d\n", nentradas);
    if (nentradas != NUMPROCESOS){
        // significa que no se han creado bien los proceso_n
        fprintf(stderr, RED"nentradas es diferente a NUMPROCESOS\n"RESET);
        exit(EXIT_FAILURE);
    }
    // el camino del informe sería estar dentro de simulación, por tanto usamos
    // el camino del directorio simulacion y quedaría así: simul_aaaammddhhmmss/informe.txt
    sprintf(informe, "%s%s", argv[2], "informe.txt");

    // creación del informe
    if (mi_creat(informe, 7) < 0){
        bumount(nombre_dispositivo);
        fprintf(stderr, RED"Error al intentar crear informe.txt\n"RESET);
        exit(EXIT_FAILURE);
    }
    struct entrada entradas[nentradas];

    // leemos las entradas del directorio simulación
    if (mi_read(argv[2], entradas, 0, sizeof(entradas)) < 0){
        fprintf(stderr, RED"ERROR AL LEER EL ARRAY DE ENTRADAS\n"RESET);
        return FALLO;
    }
    int offset2 = 0;
    // para cada una de las entradas deberemos analizar el prueba.dat
    for (int n = 0; n < nentradas; n++){
        struct INFORMACION info;
        // obtención del pid
        pid_t pid = atoi(strchr(entradas[n].nombre, '_') + 1);

        info.pid = pid;
        info.nEscrituras = 0;

        char prueba[128]; // camino a prueba.dat
        // hacemos el camino desde el directorio simulacion hasta el prueba.dat
        // de la entrada en la que nos encontramos
        sprintf(prueba, "%s%s/%s", argv[2], entradas[n].nombre, "prueba.dat");

        int cant_registros_buffer_escrituras = 256;
        struct REGISTRO buffer_escrituras[cant_registros_buffer_escrituras];
        memset(buffer_escrituras, 0, sizeof(buffer_escrituras));
        int offset = 0;
        while (mi_read(prueba, buffer_escrituras, offset, sizeof(buffer_escrituras)) > 0){
            int i = 0;
            // mienstras haya lecturas por hacer
            while (i < cant_registros_buffer_escrituras){ // si esa lectura es válida
                if (buffer_escrituras[i].pid == info.pid) { // si es la primera valida
                    if (!info.nEscrituras) {
                        info.PrimeraEscritura = buffer_escrituras[i];
                        info.UltimaEscritura = buffer_escrituras[i];
                        info.MenorPosicion = buffer_escrituras[i];
                        info.MayorPosicion = buffer_escrituras[i];
                        info.nEscrituras++;
                    } else {
                        // si la primeraEscritura es mayor a la que estamos deberemos
                        // poner que la primera escitura es sobre la que estamos iterando
                        if (info.PrimeraEscritura.nEscritura > buffer_escrituras[i].nEscritura) {
                            info.PrimeraEscritura = buffer_escrituras[i];
                        }
                        // si la ultimaEscritura es menor a la que estamos deberemos
                        // poner que la ultima escitura es sobre la que estamos iterando
                        if (info.UltimaEscritura.nEscritura < buffer_escrituras[i].nEscritura) {
                            info.UltimaEscritura = buffer_escrituras[i];
                        }
                        // si la MenorPosicion es mayor a la que estamos deberemos
                        // poner que la MenorPosicion es sobre la que estamos iterando
                        if (info.MenorPosicion.nRegistro > buffer_escrituras[i].nRegistro) {
                            info.MenorPosicion = buffer_escrituras[i];
                        }
                        // si la MayorPosicion es menor a la que estamos deberemos
                        // poner que la MayorPosicion es sobre la que estamos iterando
                        if (info.MayorPosicion.nRegistro < buffer_escrituras[i].nRegistro) {
                            info.MayorPosicion = buffer_escrituras[i];
                        }
                        info.nEscrituras++;
                    }
                }
                i++;
            }
            memset(&buffer_escrituras, 0, sizeof(buffer_escrituras));
            offset += sizeof(buffer_escrituras);
        }
        fprintf(stderr, "[%i) %i escrituras validadas en %s]\n", n + 1, info.nEscrituras, prueba);

        char tiempoPrimero[100];
        char tiempoUltimo[100];
        char tiempoMenor[100];
        char tiempoMayor[100];
        struct tm *tm;
        // OBTENCIÓN DE TODAS LAS FECHAS
        tm = localtime(&info.PrimeraEscritura.fecha);
        strftime(tiempoPrimero, sizeof(tiempoPrimero), "%a %Y-%m-%d %H:%M:%S", tm);
        tm = localtime(&info.UltimaEscritura.fecha);
        strftime(tiempoUltimo, sizeof(tiempoUltimo), "%a %Y-%m-%d %H:%M:%S", tm);
        tm = localtime(&info.MenorPosicion.fecha);
        strftime(tiempoMenor, sizeof(tiempoMenor), "%a %Y-%m-%d %H:%M:%S", tm);
        tm = localtime(&info.MayorPosicion.fecha);
        strftime(tiempoMayor, sizeof(tiempoMayor), "%a %Y-%m-%d %H:%M:%S", tm);

        char buffer[BLOCKSIZE];
        memset(buffer, 0, BLOCKSIZE);

        sprintf(buffer, "PID: %i\nNumero de escrituras: %i\n", pid, info.nEscrituras);
        // CREACIÓN DEL BUFFER
        sprintf(buffer + strlen(buffer), "%s %i %i %s",
                "Primera escritura",
                info.PrimeraEscritura.nEscritura,
                info.PrimeraEscritura.nRegistro,
                asctime(localtime(&info.PrimeraEscritura.fecha)));

        sprintf(buffer + strlen(buffer), "%s %i %i %s",
                "Ultima escritura",
                info.UltimaEscritura.nEscritura,
                info.UltimaEscritura.nRegistro,
                asctime(localtime(&info.UltimaEscritura.fecha)));

        sprintf(buffer + strlen(buffer), "%s %i %i %s",
                "Menor posicion",
                info.MenorPosicion.nEscritura,
                info.MenorPosicion.nRegistro,
                asctime(localtime(&info.MenorPosicion.fecha)));

        sprintf(buffer + strlen(buffer), "%s %i %i %s",
                "Mayor posicion",
                info.MayorPosicion.nEscritura,
                info.MayorPosicion.nRegistro,
                asctime(localtime(&info.MayorPosicion.fecha)));

        sprintf(buffer,
                "PID: %d\nNumero de escrituras:\t%d\n"
                "Primera escritura:\t%d\t%d\t%s\n"
                "Ultima escritura:\t%d\t%d\t%s\n"
                "Menor posición:\t\t%d\t%d\t%s\n"
                "Mayor posición:\t\t%d\t%d\t%s\n\n",
                info.pid, info.nEscrituras,
                info.PrimeraEscritura.nEscritura,
                info.PrimeraEscritura.nRegistro,
                tiempoPrimero,
                info.UltimaEscritura.nEscritura,
                info.UltimaEscritura.nRegistro,
                tiempoUltimo,
                info.MenorPosicion.nEscritura,
                info.MenorPosicion.nRegistro,
                tiempoMenor,
                info.MayorPosicion.nEscritura,
                info.MayorPosicion.nRegistro,
                tiempoMayor);
        // Escribimos en el informe
        if ((offset2 += mi_write(informe, &buffer, offset2, strlen(buffer))) < 0) {
            fprintf(stderr, RED"Error al escribir el fichero: '%s'\n"RESET, informe);
            bumount();
            return FALLO;
        }
    }

    if (bumount() == FALLO) {
        fprintf(stderr, RED"Error al desmontar el dispositivo virtual\n"RESET);
        exit(EXIT_FAILURE);
    }

    return EXITO;
}