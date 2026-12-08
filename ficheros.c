#include "ficheros.h"

/* ----------------------------------------
                  NIVEL 5
---------------------------------------- */
/* 
    * Esta función escribe datos en un fichero representado por un inodo.
    * 
    * Pasos principales:
    * 1. Leer el inodo para obtener sus metadatos.
    * 2. Comprobar permisos de escritura.
    * 3. Calcular el primer y último bloque lógico a escribir.
    * 4. Escribir los bloques lógicos, preservando los datos no escritos.
    * 5. Actualizar el campo 'mtime' del inodo y el tamaño lógico si es necesario.
    * 
    * @param ninodo Número del inodo a escribir.
    * @param buf_original Puntero al buffer que contiene los datos a escribir.
    * @param offset Desplazamiento desde el inicio del fichero para comenzar la escritura.
    * @param nbytes Número de bytes a escribir.
    * @return Número de bytes escritos o FALLO (-1) en caso de error.
*/
int mi_write_f(unsigned int ninodo, const void *buf_original, unsigned int offset, unsigned int nbytes){
    mi_waitSem(); // --- ENTREGA3 SEMAFOROS ---
    struct inodo inodo;
    int primerBL, ultimoBL, desp1, desp2;
    int bytesEscritos = 0;
  
 
    if (leer_inodo(ninodo, &inodo) == FALLO){ // Leer el inodo
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "Error al leer el inodo\n" RESET);
        return FALLO;
    }

    if ((inodo.permisos & 2) != 2){ // Comprobar permisos de escritura
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "No hay permisos de escritura\n" RESET);
        return bytesEscritos; // Si es por algo de permisos, no deberíamos devolver FALLO (-1), sino 0 (bytes escritos)
        //return FALLO;
    }

    // Calcular primer y último bloque lógico
    primerBL = offset / BLOCKSIZE;
    ultimoBL = (offset + nbytes - 1) / BLOCKSIZE;

    // Calcular desplazamientos dentro de bloques
    desp1 = offset % BLOCKSIZE;
    desp2 = (offset + nbytes - 1) % BLOCKSIZE;

    int nbfisico;
    char buf_bloque[BLOCKSIZE];

    // Obtener el número de bloque físico correspondiente a primerBL
    nbfisico = traducir_bloque_inodo(ninodo, primerBL, 1);
    if (nbfisico == FALLO){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "ERROR! traducir_bloque_inodo() en mi_write_f()\n" RESET);
        return FALLO;
    }

    // Leer el bloque físico para preservar datos no escritos
    if (bread(nbfisico, buf_bloque) == FALLO){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        //printf("SOY EL BLOQUE FISICO:%d", nbfisico);  //DEBUG
        fprintf(stderr, RED "ERROR! bread() en mi_write_f()\n" RESET);
        return FALLO;
    }

    // Caso 1: un solo bloque
    if (primerBL == ultimoBL){
        memcpy(buf_bloque + desp1, buf_original, nbytes); // Escribir los bytes en el bloque

        
        if (bwrite(nbfisico, buf_bloque) == FALLO){ // Escribir el bloque físico modificado
            mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

            fprintf(stderr, RED "ERROR! bwrite() en mi_write_f()\n" RESET);
            return FALLO;
        }

        bytesEscritos += nbytes; // Actualizar la cantidad de bytes escritos
    }
    else if (primerBL < ultimoBL) {
        // Fase 1: Primer bloque lógico (BL8)
        memcpy(buf_bloque + desp1, buf_original, BLOCKSIZE - desp1);
        if (bwrite(nbfisico, buf_bloque) == FALLO){
            mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

            fprintf(stderr, RED "ERROR! bwrite() en mi_write_f()\n" RESET);
            return FALLO;
        }

        bytesEscritos += BLOCKSIZE - desp1;

        // Fase 2: Bloques lógicos intermedios (bloques 9, 10, 11)
        for (int bl = primerBL + 1; bl < ultimoBL; bl++){
            nbfisico = traducir_bloque_inodo(ninodo, bl, 1);
            if (nbfisico < 0){
                mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

                fprintf(stderr, RED "Error al traducir bloque lógico\n" RESET);
                return FALLO;
            }

            if (bwrite(nbfisico, buf_original + (BLOCKSIZE - desp1) + (bl - primerBL - 1) * BLOCKSIZE) == FALLO){
                mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

                fprintf(stderr, RED "Error al escribir bloque físico\n" RESET);
                return FALLO;
            }

            bytesEscritos += BLOCKSIZE;
        }

        // Fase 3: Último bloque lógico (bloque 12)
        /* --- leer nbloque otra vez, pero con ultimoBL --- */
        // Obtener el número de bloque físico correspondiente a ultimoBL

        nbfisico = traducir_bloque_inodo(ninodo, ultimoBL, 1);
        if (nbfisico < 0){
            mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

            fprintf(stderr, RED "ERROR! traducir_bloque_inodo() en mi_write_f()\n" RESET);
            return FALLO;
        }

        // Leer el bloque físico para preservar datos no escritos
        if (bread(nbfisico, buf_bloque) == FALLO){
            mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

            fprintf(stderr, RED "ERROR! bread() en mi_write_f()\n" RESET);
            return FALLO;
        }
        /* -------------------- */

        // memcpy(buf_bloque, buf_original + (nbytes - (desp2 + 1)), desp2 + 1); // así está en el documento de nivel 5 y creo que no es correcto (de hecho, se contradice con el ejemplo)
        memcpy(buf_bloque, buf_original + (nbytes - desp2 - 1), desp2 + 1); // creo que este es el correcto
        if (bwrite(nbfisico, buf_bloque) == FALLO){
            fprintf(stderr, RED "Error al escribir bloque físico\n" RESET);

            mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

            return FALLO;
        }

        bytesEscritos += desp2 + 1;
    } else{
        fprintf(stderr, RED "caso no posible en mi_write_f (?)\n" RESET);
    }

    // METAINFORMACIÓN INODO
    // Actualizar el tamaño en bytes lógico (tamEnBytesLog) si hemos escrito más allá del final del fichero
    // Leer el inodo actualizado.

    if (leer_inodo(ninodo, &inodo) == FALLO){
        fprintf(stderr, "Error leer_inodo() \n");

        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        return FALLO;
    }

    if ((offset + nbytes) > inodo.tamEnBytesLog){
        inodo.tamEnBytesLog = offset + nbytes;
        inodo.ctime = time(NULL); // Actualizar ctime (porque hemos actualizado campos del inodo)
    }

    inodo.mtime = time(NULL); // Actualizar mtime (porque hemos escrito en la zona de datos)

    if (escribir_inodo(ninodo, &inodo) == FALLO) { // Escribir el inodo actualizado en el dispositivo
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "Error al escribir el inodo\n" RESET);
        return FALLO;
    }

    mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

    return bytesEscritos;
}
/* 
    * Esta función lee datos de un fichero representado por un inodo.
    * 
    * Pasos principales:
    * 1. Leer el inodo para obtener sus metadatos.
    * 2. Comprobar permisos de lectura.
    * 3. Calcular el primer y último bloque lógico a leer.
    * 4. Leer los bloques lógicos y copiar los datos al buffer proporcionado.
    * 5. Actualizar el campo 'atime' del inodo.
    * 
    * @param ninodo Número del inodo a leer.
    * @param buf_original Puntero al buffer donde se almacenarán los datos leídos.
    * @param offset Desplazamiento desde el inicio del fichero para comenzar la lectura.
    * @param nbytes Número de bytes a leer.
    * @return Número de bytes leídos o FALLO (-1) en caso de error.
    */
int mi_read_f(unsigned int ninodo, void *buf_original, unsigned int offset, unsigned int nbytes) {
    mi_waitSem(); // --- ENTREGA3 SEMAFOROS ---

    struct inodo inodo;
    unsigned int primerBL, ultimoBL, desp1, desp2;
    int bytesEscritos = 0;

    if (leer_inodo(ninodo, &inodo) == FALLO) { // Leer el inodo
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "Error al leer el inodo\n" RESET);
        return FALLO;
    }

    if ((inodo.permisos & 4) != 4){ // Comprobar permisos de lectura
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "No hay permisos de lectura\n" RESET);
        return FALLO;
    }

    if (offset >= inodo.tamEnBytesLog){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        bytesEscritos = 0;
        return 0; // No podemos leer nada
    }

    if ((offset + nbytes) >= inodo.tamEnBytesLog){ // Ajustar nbytes si se intenta leer más allá de EOF
        nbytes = inodo.tamEnBytesLog - offset;
    }

    // Calcular primer y último bloque lógico
    primerBL = offset / BLOCKSIZE;
    ultimoBL = (offset + nbytes - 1) / BLOCKSIZE;

    // Calcular desplazamientos dentro de bloques
    desp1 = offset % BLOCKSIZE;
    desp2 = (offset + nbytes - 1) % BLOCKSIZE;

    unsigned int nbfisico;
    unsigned char buf_bloque[BLOCKSIZE];

    // Obtener el número de bloque físico correspondiente a primerBL
    nbfisico = traducir_bloque_inodo(ninodo, primerBL, 0);

    // Caso 1: un solo bloque
    if (primerBL == ultimoBL) {
        if (nbfisico == FALLO) { // solo nos interesa si traducir_bloque_inodo nis ha devuelto un nbfisico
            // Escribir el bloque físico modificado
            // Actualizar la cantidad de bytes escritos
            bytesEscritos += nbytes;
        }
        else{
            if (bread(nbfisico, buf_bloque) == FALLO){
                mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

                return FALLO;
            }
            memcpy(buf_original, buf_bloque + desp1, nbytes);
            bytesEscritos = nbytes;
        }
    }
    else if (primerBL < ultimoBL){
        // Fase 1: Primer bloque lógico (BL8)
        if (nbfisico == FALLO){
            bytesEscritos += BLOCKSIZE - desp1;
        }
        else{
            if (bread(nbfisico, buf_bloque) == FALLO){
                mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

                fprintf(stderr, RED "ERROR! bread() en mi_read_f()\n" RESET);
                return FALLO;
            }
            memcpy(buf_original, buf_bloque + desp1, BLOCKSIZE - desp1);
            bytesEscritos += (BLOCKSIZE - desp1);
        }
        // Fase 2: Bloques lógicos intermedios (bloques 9, 10, 11)
        for (int bl = primerBL + 1; bl < ultimoBL; bl++){
            nbfisico = traducir_bloque_inodo(ninodo, bl, 0);
            if (nbfisico != -1){
                if (bread(nbfisico, buf_bloque) == FALLO){
                    mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

                    fprintf(stderr, RED "Error al escribir bloque físico\n" RESET);
                    return FALLO;
                }
                memcpy(buf_original + (BLOCKSIZE - desp1) + (bl - primerBL - 1) * BLOCKSIZE, buf_bloque, BLOCKSIZE);
                bytesEscritos += BLOCKSIZE;
            }
            else{
                bytesEscritos += BLOCKSIZE;
            }
        }

        // Fase 3: Último bloque lógico (bloque 12)
        // Obtener el número de bloque físico correspondiente a ultimoBL
        nbfisico = traducir_bloque_inodo(ninodo, ultimoBL, 0);

        if (nbfisico != -1){
            if (bread(nbfisico, buf_bloque) == FALLO){
                mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

                fprintf(stderr, RED "Error al leer bloque físico\n" RESET);
                return FALLO;
            }
            memcpy(buf_original + (BLOCKSIZE - desp1) + (ultimoBL - primerBL - 1) * BLOCKSIZE, buf_bloque, desp2 + 1);
            bytesEscritos += desp2 + 1;
        }
        else{
            bytesEscritos += desp2 + 1;
        }
    }

    else{
        fprintf(stderr, "caso no posible (?) en mi_read_f\n");
    }
    
    if (leer_inodo(ninodo, &inodo) == FALLO){ // Leer el inodo actualizado.
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, "Error leer_inodo()\n");
        return FALLO;
    }

    // METADATOS INODO: Actualizar atime del inodo
    inodo.atime = time(NULL);

    // Escribir el inodo actualizado en el dispositivo
    if (escribir_inodo(ninodo, &inodo) == FALLO){
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "Error al escribir el inodo\n" RESET);
        return FALLO;
    }

    mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

    return bytesEscritos;
}
/* 
    * mi_stat_f: Obtiene el estado de un inodo y lo almacena en una estructura STAT.
    * 
    * ninodo: Número del inodo del que se quiere obtener el estado.
    * p_stat: Puntero a una estructura STAT donde se almacenará la información del inodo.
    * 
    * Retorna EXITO si se ha obtenido el estado correctamente, o FALLO en caso de error.
*/
int mi_stat_f(unsigned int ninodo, struct STAT *p_stat) {
    struct inodo inodo;
    if (leer_inodo(ninodo, &inodo) == FALLO){ 
        fprintf(stderr, RED "Error al leer el inodo\n" RESET);
        return FALLO;
    }
    p_stat->tipo = inodo.tipo;
    p_stat->permisos = inodo.permisos;
    p_stat->nlinks = inodo.nlinks;
    p_stat->tamEnBytesLog = inodo.tamEnBytesLog;
    p_stat->atime = inodo.atime;
    p_stat->mtime = inodo.mtime;
    p_stat->ctime = inodo.ctime;
    p_stat->btime = inodo.btime;
    p_stat->numBloquesOcupados = inodo.numBloquesOcupados;

    return EXITO;
}

/* 
    * mi_chmod_f: Cambia los permisos de un inodo.
    * 
    * ninodo: Número del inodo al que se le quieren cambiar los permisos.
    * permisos: Nuevos permisos a asignar al inodo.
    * 
    * Retorna EXITO si se han cambiado los permisos correctamente, o FALLO en caso de error.
*/
int mi_chmod_f(unsigned int ninodo, unsigned char permisos)
{
    mi_waitSem(); // --- ENTREGA3 SEMAFOROS ---

    struct inodo inodo;
    if (leer_inodo(ninodo, &inodo) == FALLO) { // Leer el inodo correspondiente
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "Error al leer el inodo\n" RESET);
        return FALLO;
    }

    inodo.permisos = permisos; // Actualizar los permisos
    inodo.ctime = time(NULL); // Actualizar ctime

    if (escribir_inodo(ninodo, &inodo) == FALLO) { // Guardar el inodo actualizado
        mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

        fprintf(stderr, RED "Error al guardar el inodo\n" RESET);
        return FALLO;
    }

    mi_signalSem(); // --- ENTREGA3 SEMAFOROS ---

    return EXITO;
}

/* ****** FIN NIVEL 5 ****** */

/* ----------------------------------------
                  NIVEL 6
---------------------------------------- */
/* 
    * mi_truncar_f: Trunca un fichero representado por un inodo a un tamaño específico.
    * 
    * ninodo: Número del inodo del fichero a truncar.
    * nbytes: Nuevo tamaño en bytes lógicos al que se quiere truncar el fichero.
    * 
    * Retorna el número de bloques liberados o FALLO (-1) en caso de error.
*/
int mi_truncar_f(unsigned int ninodo, unsigned int nbytes)
{
    struct inodo inodo;
    int liberados = 0;
    // Leer el inodo correspondiente
    if (leer_inodo(ninodo, &inodo) == FALLO)
    {
        fprintf(stderr, RED "Error al leer el inodo\n" RESET);
        return FALLO;
    }

    // comparación para averiguar permisos de escritura
    if ((inodo.permisos & 2) != 2)
    {
        fprintf(stderr, RED "No hay permisos de escritura\n" RESET);
        return FALLO;
    }

    if (inodo.tamEnBytesLog < nbytes)
    {
        fprintf(stderr, RED "El tamaño en bytes logicos es mas pequeño que el numero de bytes\n" RESET);
        return FALLO;
    }
    unsigned int primerBL;
    if ((nbytes % BLOCKSIZE) == 0)
    {
        primerBL = nbytes / BLOCKSIZE;
    }
    else
    {
        primerBL = nbytes / BLOCKSIZE + 1;
    }

    liberados = liberar_bloques_inodo(primerBL, &inodo);
    inodo.mtime = time(NULL);
    inodo.ctime = time(NULL);

    inodo.tamEnBytesLog = nbytes;
    inodo.numBloquesOcupados = inodo.numBloquesOcupados - liberados;

    if (escribir_inodo(ninodo, &inodo) == FALLO)
    {
        fprintf(stderr, RED "No se pudo escribir el inodo\n" RESET);
        return FALLO;
    }

    return liberados;
}